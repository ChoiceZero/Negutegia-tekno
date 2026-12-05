#!/usr/bin/env node
// One-command launcher for the Negutegia simulator.
//   node run.mjs [--port N] [--rebuild] [--no-open] [--hex path/to/firmware.hex]
// It installs the npm dependency if needed, (re)builds the firmware with PlatformIO if the
// .hex is missing or older than the sources, starts the emulator and opens the browser.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import net from 'node:net';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const here = path.dirname(fileURLToPath(import.meta.url));
const root = path.resolve(here, '..');
const isWin = process.platform === 'win32';

const args = process.argv.slice(2);
const flag = (n) => args.includes(n);
const opt = (n, d) => { const i = args.indexOf(n); return i >= 0 && args[i + 1] ? args[i + 1] : d; };
if (flag('--help') || flag('-h')) {
  console.log('Usage: node run.mjs [--port N] [--rebuild] [--no-open] [--hex file]');
  process.exit(0);
}

const hex = path.resolve(opt('--hex', path.join(root, '.pio/build/megaatmega2560/firmware.hex')));
const log = (m) => console.log(`\x1b[32m[sim]\x1b[0m ${m}`);
const die = (m) => { console.error(`\x1b[31m[sim]\x1b[0m ${m}`); process.exit(1); };

// 1. Node version
if (Number(process.versions.node.split('.')[0]) < 18) die(`Node.js 18+ is required (found ${process.version}). Install it from https://nodejs.org`);

// 2. npm dependency
if (!fs.existsSync(path.join(here, 'node_modules/avr8js'))) {
  log('Installing npm dependencies (avr8js)...');
  const r = spawnSync('npm install --no-audit --no-fund', { cwd: here, stdio: 'inherit', shell: true });
  if (r.status !== 0) die('npm install failed.');
}

// 3. Firmware
function newestSource() {
  let newest = 0;
  const walk = (d) => {
    for (const e of fs.readdirSync(d, { withFileTypes: true })) {
      const p = path.join(d, e.name);
      if (e.isDirectory()) walk(p);
      else newest = Math.max(newest, fs.statSync(p).mtimeMs);
    }
  };
  for (const d of ['src', 'include']) if (fs.existsSync(path.join(root, d))) walk(path.join(root, d));
  const ini = path.join(root, 'platformio.ini');
  if (fs.existsSync(ini)) newest = Math.max(newest, fs.statSync(ini).mtimeMs);
  return newest;
}
const customHex = args.includes('--hex');
const stale = !fs.existsSync(hex) || (!customHex && fs.statSync(hex).mtimeMs < newestSource());
if (flag('--rebuild') || (stale && !customHex)) {
  const candidates = [['pio', []], ['platformio', []], ['python', ['-m', 'platformio']], ['python3', ['-m', 'platformio']], ['py', ['-m', 'platformio']]];
  const pio = candidates.find(([cmd, pre]) => spawnSync([cmd, ...pre, '--version'].join(' '), { shell: true, stdio: 'ignore' }).status === 0);
  if (!pio) {
    die(`Firmware not built (${hex}) and PlatformIO was not found.\n` +
      '       Install it with:  python -m pip install platformio   (or the VS Code PlatformIO extension)\n' +
      '       then run this script again, or build once yourself with:  pio run');
  }
  log('Building firmware with PlatformIO (the first build downloads the AVR toolchain, this can take several minutes)...');
  const r = spawnSync([...pio, 'run'].flat().join(' '), { cwd: root, stdio: 'inherit', shell: true });
  if (r.status !== 0) die('Firmware build failed.');
}
if (!fs.existsSync(hex)) die(`Firmware not found: ${hex}`);

// 4. Free port
const freePort = (start) => new Promise((resolve) => {
  const s = net.createServer();
  s.once('error', () => resolve(freePort(start + 1)));
  s.once('listening', () => s.close(() => resolve(start)));
  s.listen(start, '127.0.0.1');
});
const port = await freePort(Number(opt('--port', process.env.PORT || 8777)));
const url = `http://127.0.0.1:${port}/`;

// 5. Start the emulator
log(`Starting emulator (firmware: ${path.relative(process.cwd(), hex) || hex})`);
const child = spawn(process.execPath, [path.join(here, 'sim.mjs'), hex], { cwd: here, env: { ...process.env, PORT: String(port) }, stdio: ['ignore', 'pipe', 'inherit'] });
let opened = false;
child.stdout.on('data', (d) => {
  process.stdout.write(d);
  if (!opened && String(d).includes('simulator on')) {
    opened = true;
    log(`Open ${url}  (Ctrl+C to stop)`);
    if (!flag('--no-open')) {
      const [cmd, a] = isWin ? ['cmd', ['/c', 'start', '', url]] : process.platform === 'darwin' ? ['open', [url]] : ['xdg-open', [url]];
      spawn(cmd, a, { stdio: 'ignore', detached: true }).on('error', () => {}).unref();
    }
  }
});
child.on('exit', (code) => process.exit(code ?? 0));
for (const sig of ['SIGINT', 'SIGTERM']) process.on(sig, () => { child.kill(); });
