// I2C device models: SSD1306 OLED (0x3C) and BME280 (0x76)

// ---------------------------------------------------------------------------
// SSD1306 128x64
// ---------------------------------------------------------------------------
const CMD_PARAMS = {
  0x20: 1, 0x21: 2, 0x22: 2, 0x81: 1, 0x8d: 1, 0xa8: 1, 0xd3: 1, 0xd5: 1, 0xd9: 1, 0xda: 1, 0xdb: 1,
};

export class Ssd1306 {
  constructor() {
    this.fb = new Uint8Array(128 * 8); // page-major: fb[page*128 + col], bit n = row page*8+n
    this.on = false;
    this.invert = false;
    this.contrast = 0x7f;
    this.memMode = 0;
    this.colStart = 0; this.colEnd = 127;
    this.pageStart = 0; this.pageEnd = 7;
    this.col = 0; this.page = 0;
    this.frames = 0;
    this._state = 'ctrl'; // ctrl | cmd | data
    this._co = false;
    this._pend = null; // {cmd, left, args}
  }
  select(write) { this._state = 'ctrl'; this._co = false; } // a pending multi-byte command survives across transactions
  stop() { this._state = 'ctrl'; }
  read() { return 0; }
  write(b) {
    if (this._state === 'ctrl') {
      this._co = !!(b & 0x80);
      this._mode = b & 0x40 ? 'data' : 'cmd';
      this._state = this._mode;
      return;
    }
    if (this._state === 'cmd') this._command(b); else this._data(b);
    if (this._co) this._state = 'ctrl';
  }
  _command(b) {
    if (this._pend) {
      this._pend.args.push(b);
      if (--this._pend.left === 0) { this._apply(this._pend.cmd, this._pend.args); this._pend = null; }
      return;
    }
    if (CMD_PARAMS[b]) { this._pend = { cmd: b, left: CMD_PARAMS[b], args: [] }; return; }
    if (b === 0xae) this.on = false;
    else if (b === 0xaf) this.on = true;
    else if (b === 0xa6) this.invert = false;
    else if (b === 0xa7) this.invert = true;
    else if (b >= 0xb0 && b <= 0xb7) this.page = b & 7;
    else if (b <= 0x0f) this.col = (this.col & 0xf0) | (b & 0x0f);
    else if (b >= 0x10 && b <= 0x1f) this.col = (this.col & 0x0f) | ((b & 0x0f) << 4);
  }
  _apply(cmd, a) {
    if (cmd === 0x20) this.memMode = a[0] & 3;
    else if (cmd === 0x21) { this.colStart = a[0] & 127; this.colEnd = a[1] & 127; this.col = this.colStart; }
    else if (cmd === 0x22) { this.pageStart = a[0] & 7; this.pageEnd = a[1] & 7; this.page = this.pageStart; }
    else if (cmd === 0x81) this.contrast = a[0];
  }
  _data(b) {
    this.fb[this.page * 128 + this.col] = b;
    if (this.memMode === 2) { // page addressing
      this.col = (this.col + 1) & 127;
      return;
    }
    if (this.col >= this.colEnd) {
      this.col = this.colStart;
      if (this.memMode === 0) {
        this.page = this.page >= this.pageEnd ? this.pageStart : this.page + 1;
        if (this.page === this.pageStart) this.frames++;
      } else this.frames++;
    } else this.col++;
  }
}

// ---------------------------------------------------------------------------
// BME280 (temperature + humidity; pressure reports "skipped")
// ---------------------------------------------------------------------------
const CAL = { T1: 27504, T2: 26435, T3: -1000, H1: 75, H2: 362, H3: 0, H4: 311, H5: 50, H6: 30 };

function compTemp(adcT) {
  const { T1, T2, T3 } = CAL;
  const v1 = (((adcT >> 3) - (T1 << 1)) * T2) >> 11;
  const d = (adcT >> 4) - T1;
  const v2 = (((d * d) >> 12) * T3) >> 14;
  return v1 + v2; // t_fine
}
const tOf = (tFine) => ((tFine * 5 + 128) >> 8) / 100;

function compHum(adcH, tFine) {
  const { H1, H2, H3, H4, H5, H6 } = CAL;
  const B = BigInt;
  let v = B(tFine) - 76800n;
  v = ((((B(adcH) << 14n) - (B(H4) << 20n) - B(H5) * v) + 16384n) >> 15n) *
      ((((((v * B(H6)) >> 10n) * (((v * B(H3)) >> 11n) + 32768n)) >> 10n) + 2097152n) * B(H2) + 8192n >> 14n);
  v = v - ((((v >> 15n) * (v >> 15n)) >> 7n) * B(H1) >> 4n);
  if (v < 0n) v = 0n;
  if (v > 419430400n) v = 419430400n;
  return Number(v >> 12n) / 1024;
}

function bisect(lo, hi, f, target) {
  while (hi - lo > 1) {
    const mid = (lo + hi) >> 1;
    if (f(mid) < target) lo = mid; else hi = mid;
  }
  return Math.abs(f(lo) - target) <= Math.abs(f(hi) - target) ? lo : hi;
}

export class Bme280 {
  constructor() {
    this.r = new Uint8Array(256);
    this.ptr = 0;
    this.expectReg = true;
    this.r[0xd0] = 0x60;
    this.r[0xf7] = 0x80; // pressure skipped
    const c = CAL, r = this.r;
    const w16 = (a, v) => { r[a] = v & 255; r[a + 1] = (v >> 8) & 255; };
    w16(0x88, c.T1); w16(0x8a, c.T2); w16(0x8c, c.T3);
    w16(0x8e, 36477); w16(0x90, -10685); w16(0x92, 3024); w16(0x94, 2855); w16(0x96, 140);
    w16(0x98, -7); w16(0x9a, 15500); w16(0x9c, -14600); w16(0x9e, 6000);
    r[0xa1] = c.H1;
    w16(0xe1, c.H2); r[0xe3] = c.H3;
    r[0xe4] = c.H4 >> 4; r[0xe5] = (c.H4 & 0xf) | ((c.H5 & 0xf) << 4); r[0xe6] = c.H5 >> 4; r[0xe7] = c.H6;
    this.setEnv(22, 60);
  }
  setEnv(tempC, hum) {
    const adcT = bisect(0, (1 << 20) - 1, (x) => tOf(compTemp(x)), tempC);
    const tFine = compTemp(adcT);
    const adcH = bisect(0, 65535, (x) => compHum(x, tFine), Math.min(100, Math.max(0, hum)));
    const r = this.r;
    r[0xfa] = adcT >> 12; r[0xfb] = (adcT >> 4) & 255; r[0xfc] = (adcT & 15) << 4;
    r[0xfd] = adcH >> 8; r[0xfe] = adcH & 255;
  }
  select(write) { this.expectReg = true; }
  stop() {}
  write(b) {
    if (this.expectReg) { this.ptr = b; this.expectReg = false; return; }
    if (this.ptr === 0xf2 || this.ptr === 0xf4 || this.ptr === 0xf5) this.r[this.ptr] = b; // 0xe0 = soft reset: ignored
    this.expectReg = true; // BME280 writes come in (reg, data) pairs
  }
  read() { const v = this.r[this.ptr & 255]; this.ptr = (this.ptr + 1) & 255; return v; }
}
