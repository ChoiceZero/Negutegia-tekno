// Negutegia greenhouse controller — ATmega2560 emulation (avr8js) + simulated hardware + web UI
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import {
  CPU, avrInstruction, AVRTimer, AVRIOPort, AVRUSART, AVRTWI, AVRADC, AVREEPROM, EEPROMMemoryBackend,
  timer0Config, timer1Config, adcConfig, eepromConfig, usart0Config, twiConfig,
  portAConfig, portEConfig, portGConfig, portHConfig, ADCMuxInputType,
} from 'avr8js';
import { Ssd1306, Bme280 } from './devices.mjs';

const here = path.dirname(fileURLToPath(import.meta.url));
const HEX = process.argv[2] || process.env.HEX || path.resolve(here, '../.pio/build/megaatmega2560/firmware.hex');
const PORT = Number(process.env.PORT || 8777);
const F_CPU = 16_000_000;

// ---------------------------------------------------------------- firmware
function loadHex(file) {
  const prog = new Uint8Array(0x40000); // 256 KB flash -> forces 22-bit PC (ATmega2560)
  prog.fill(0xff);
  let upper = 0;
  for (const line of fs.readFileSync(file, 'utf8').split(/\r?\n/)) {
    if (line[0] !== ':') continue;
    const n = parseInt(line.substr(1, 2), 16), addr = parseInt(line.substr(3, 4), 16), type = parseInt(line.substr(7, 2), 16);
    if (type === 0) for (let i = 0; i < n; i++) prog[upper + addr + i] = parseInt(line.substr(9 + i * 2, 2), 16);
    else if (type === 2) upper = parseInt(line.substr(9, 4), 16) << 4;
    else if (type === 4) upper = parseInt(line.substr(9, 4), 16) << 16;
  }
  return new Uint16Array(prog.buffer);
}

// ---------------------------------------------------------------- MCU
if (!fs.existsSync(HEX)) { console.error(`Firmware not found: ${HEX}
Build it first with "pio run" (or use run.mjs, which does it for you).`); process.exit(1); }
const cpu = new CPU(loadHex(HEX), 0x2100); // 8 KB SRAM at 0x200..0x21FF

const INT3 = { EICR: 0x69, EIMSK: 0x3d, EIFR: 0x3c, index: 3, iscOffset: 6, interrupt: 0x08 };
const portDConfig = { PIN: 0x29, DDR: 0x2a, PORT: 0x2b, externalInterrupts: [null, null, null, INT3] };

const portA = new AVRIOPort(cpu, portAConfig);
const portD = new AVRIOPort(cpu, portDConfig);
const portE = new AVRIOPort(cpu, portEConfig);
const portG = new AVRIOPort(cpu, portGConfig);
const portH = new AVRIOPort(cpu, portHConfig);

new AVRTimer(cpu, { ...timer0Config, compAInterrupt: 0x2a, compBInterrupt: 0x2c, ovfInterrupt: 0x2e });
new AVRTimer(cpu, { ...timer1Config, captureInterrupt: 0x20, compAInterrupt: 0x22, compBInterrupt: 0x24,
  compCInterrupt: 0x26, ovfInterrupt: 0x28, OCRC: 0x8c });

const serialBytes = [];
const usart = new AVRUSART(cpu, { ...usart0Config, rxCompleteInterrupt: 0x32, dataRegisterEmptyInterrupt: 0x34,
  txCompleteInterrupt: 0x36 }, F_CPU);
usart.onByteTransmit = (b) => serialBytes.push(b);

const muxChannels = {};
for (let i = 0; i < 8; i++) { muxChannels[i] = { type: ADCMuxInputType.SingleEnded, channel: i };
  muxChannels[0x20 + i] = { type: ADCMuxInputType.SingleEnded, channel: 8 + i }; }
const adc = new AVRADC(cpu, { ...adcConfig, adcInterrupt: 0x3a, numChannels: 16, muxInputMask: 0x3f, muxChannels });

new AVREEPROM(cpu, new EEPROMMemoryBackend(4096), { ...eepromConfig, eepromReadyInterrupt: 0x3c });

// ---------------------------------------------------------------- I2C bus
const oled = new Ssd1306();
const bme = new Bme280();
const state = { bmeConnected: true, mains: true, physics: true, speed: 1 };
const twi = new AVRTWI(cpu, { ...twiConfig, twiInterrupt: 0x4e }, F_CPU);
let cur = null;
twi.eventHandler = {
  start() { twi.completeStart(); },
  stop() { cur?.stop(); cur = null; twi.completeStop(); },
  connectToSlave(addr, write) {
    cur = addr === 0x3c ? oled : addr === 0x76 && state.bmeConnected ? bme : null;
    if (cur) cur.select(write);
    twi.completeConnect(!!cur);
  },
  writeByte(v) { if (cur) { cur.write(v); twi.completeWrite(true); } else twi.completeWrite(false); },
  readByte() { twi.completeRead(cur ? cur.read() : 0xff); },
};

// ---------------------------------------------------------------- pins
// Mega pin map: D2=PE4 D3=PE5 D4=PG5 D5=PE3 D6=PH3 D7=PH4 D8=PH5 D9=PH6 D18=PD3 D22=PA0 D23=PA1
const BTN = { manual: [portG, 5], back: [portE, 3], ok: [portH, 3], fwd: [portH, 4] };
for (const [p, i] of Object.values(BTN)) p.setPin(i, true); // pull-ups: released = HIGH

const OUT = { fans: [portA, 0], led: [portA, 1], humid: [portE, 4], pump: [portE, 5], gate: [portH, 5] };
const isOn = (k) => OUT[k][0].pinState(OUT[k][1]) === 1;

// Zero-cross detector: 100 Hz pulses (50 Hz mains) on D18 (INT3)
const HALF = F_CPU / 100;
let gateDelay = null; // measured Z-C -> gate firing delay in us
function zcTick(pin, offset) {
  const [port, idx] = pin;
  const loop = () => {
    if (state.mains) {
      zc.t = cpu.cycles;
      port.setPin(idx, true);
      cpu.addClockEvent(() => port.setPin(idx, false), 16000);
    }
    cpu.addClockEvent(loop, HALF);
  };
  cpu.addClockEvent(loop, offset);
}
const zc = { t: 0 };
zcTick([portD, 3], HALF);

// ---------------------------------------------------------------- environment / physics
const env = { T0: 22, H0: 65, L0: 800, T: 22, H: 65, L: 800 };
const LDR = { fixed: 10000, r10: 15000, gamma: 0.7 };

function applyEnv() {
  bme.setEnv(env.T, env.H);
  // LDR divider: 5V - LDR - A1 - 10k - GND  (inverse of the firmware's lux formula)
  const lux = Math.max(1, env.L);
  const rLdr = LDR.r10 * Math.pow(lux / 10, -LDR.gamma);
  adc.channelValues[1] = (5 * LDR.fixed) / (rLdr + LDR.fixed);
}
applyEnv();

// the gate pin is a 100 us pulse, so "on" is judged from the last firing time instead
let heatSeenAt = -1e9;
portH.addListener((value, old) => {
  if ((value & (1 << 5)) && !(old & (1 << 5))) {
    heatSeenAt = cpu.cycles;
    if (zc.t) gateDelay = ((cpu.cycles - zc.t) / F_CPU) * 1e6;
  }
});
const heaterActive = () => cpu.cycles - heatSeenAt < F_CPU * 0.1;
// inverse of the firmware's mapping: 500 us = 100 %, 9000 us = ~1 %
function heaterPct() {
  return heaterActive() && gateDelay != null ? Math.max(0, Math.min(100, 1 + ((9000 - gateDelay) / 8500) * 99)) : 0;
}

let lastPhys = 0;
function physics() {
  const dt = (cpu.cycles - lastPhys) / F_CPU;
  if (dt < 0.1) return;
  lastPhys = cpu.cycles;
  if (state.physics) {
    const fans = isOn('fans'), humid = isOn('humid'), led = isOn('led');
    const heat = heaterPct() / 100;
    const tTarget = env.T0 - (fans ? 4 : 0);
    env.T += ((tTarget - env.T) * (fans ? 0.05 : 0.01) + heat * 0.15) * dt;
    env.H += ((env.H0 - env.H) * (fans ? 0.04 : 0.008) + (humid ? 0.5 : 0)) * dt;
    env.H = Math.max(0, Math.min(100, env.H));
    env.L = env.L0 + (led ? 150 : 0);
  } else {
    env.T = env.T0; env.H = env.H0; env.L = env.L0;
  }
  applyEnv();
}

// ---------------------------------------------------------------- run loop
let simStart = Date.now(), lastWall = Date.now(), effSpeed = 1;
function step() {
  const now = Date.now();
  const wall = Math.min(0.1, (now - lastWall) / 1000);
  lastWall = now;
  const budget = Math.floor(F_CPU * state.speed * wall);
  const end = cpu.cycles + budget;
  const t0 = process.hrtime.bigint();
  while (cpu.cycles < end) {
    avrInstruction(cpu);
    cpu.tick();
    if ((cpu.cycles & 0x3fff) === 0 && process.hrtime.bigint() - t0 > 80_000_000n) break; // never starve the HTTP server
  }
  effSpeed = wall > 0 ? (budget - Math.max(0, end - cpu.cycles)) / F_CPU / wall : effSpeed;
  physics();
}
setInterval(step, 20);

// ---------------------------------------------------------------- serial log
let serialBuf = '';
const log = []; // {n, text}
let logN = 0;
function drainSerial() {
  while (serialBytes.length) {
    const c = String.fromCharCode(serialBytes.shift());
    if (c === '\n') { log.push({ n: logN++, t: cpu.cycles / F_CPU, text: serialBuf }); serialBuf = ''; if (log.length > 400) log.shift(); }
    else if (c !== '\r') serialBuf += c;
  }
}

// ---------------------------------------------------------------- HTTP
const clients = new Set();
function snapshot(since) {
  drainSerial();
  return {
    t: cpu.cycles / F_CPU,
    speed: state.speed, effSpeed: +effSpeed.toFixed(1),
    oled: Buffer.from(oled.fb).toString('base64'), oledOn: oled.on, oledInvert: oled.invert, frames: oled.frames,
    out: { fans: isOn('fans'), led: isOn('led'), humid: isOn('humid'), pump: isOn('pump'),
      heat: heaterActive(), heatPct: Math.round(heaterPct()) },
    gateDelay,
    env: { ...env }, state: { ...state },
    buttons: Object.fromEntries(Object.entries(BTN).map(([k, [p, i]]) => [k, !(p.cpu.data[p.portConfig.PIN] & (1 << i))])),
    log: log.filter((l) => l.n >= since),
    logN,
  };
}

function api(body) {
  const num = (v, lo, hi) => Math.max(lo, Math.min(hi, Number(v)));
  switch (body.type) {
    case 'btn': { const [p, i] = BTN[body.name]; p.setPin(i, !body.down); break; }
    case 'env': for (const k of ['T0', 'H0', 'L0']) if (k in body) env[k] = num(body[k], k === 'L0' ? 1 : 0, k === 'T0' ? 60 : k === 'H0' ? 100 : 65000); break;
    case 'speed': state.speed = num(body.v, 1, 64); break;
    case 'mains': state.mains = !!body.on; break;
    case 'physics': state.physics = !!body.on; break;
    case 'bme': state.bmeConnected = !!body.on; break;
  }
}

http.createServer((req, res) => {
  if (req.url === '/' || req.url === '/index.html') {
    res.writeHead(200, { 'content-type': 'text/html; charset=utf-8', 'cache-control': 'no-store' });
    return res.end(fs.readFileSync(path.join(here, 'index.html')));
  }
  if (req.url.startsWith('/events')) {
    res.writeHead(200, { 'content-type': 'text/event-stream', 'cache-control': 'no-store', connection: 'keep-alive' });
    const c = { res, since: 0 };
    clients.add(c);
    req.on('close', () => clients.delete(c));
    return;
  }
  if (req.url === '/state') { res.writeHead(200, { 'content-type': 'application/json' }); return res.end(JSON.stringify(snapshot(logN - 20))); }
  if (req.url === '/api' && req.method === 'POST') {
    let data = '';
    req.on('data', (d) => (data += d));
    req.on('end', () => { try { api(JSON.parse(data)); } catch (e) { console.error(e); } res.writeHead(204); res.end(); });
    return;
  }
  res.writeHead(404); res.end();
}).listen(PORT, '127.0.0.1', () => console.log(`Negutegia simulator on http://127.0.0.1:${PORT}  (hex: ${HEX})`));

setInterval(() => {
  for (const c of clients) {
    const s = snapshot(c.since);
    c.since = s.logN;
    c.res.write(`data: ${JSON.stringify(s)}\n\n`);
  }
}, 50);
