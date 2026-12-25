// Proximity logic of the heart keychain. One file for the test (Node) and the page (browser); the firmware will be a port of it.
// Input: RSSI of each packet heard from the other heart. Output: level 0..1 (how much light) and connected yes/no.
const AJUSTE = {
  buscaMs: 500,        // packets while alone (saves battery)
  pertoMs: 100,        // packets once the other one is heard
  juntoMs: 50,         // packets while connected: the glue effect reacts sooner
  mediana: 5,          // throws single spikes away
  suave: 0.35,         // s, time constant of the average
  liga: -4, ligaS: 0.3,       // dB relative to the 1 m calibration: connect above this, held this long
  desliga: -15, desligaS: 3,  // disconnect below this, held this long
  cola: 8, colaS: 0.2, solta: 3, soltaS: 0.3,  // very near / let go, dB above the 1 m calibration
  brilho0: -18, brilho1: -4,   // light starts / full
  sumiuS: 3,           // nothing heard: treat as gone
  luzS: 0.8            // light easing
};
class Coracao {
  constructor(cal, aj = AJUSTE) { this.cal = cal; this.a = aj; this.buf = []; this.f = null; this.tp = -1e9; this.on = false; this.t1 = null; this.t0 = null; this.luz = 0; this.t = 0; this.colado = false; this.tc = null; }
  pacote(t, rssi) {                       // t in s
    const a = this.a, dt = t - this.tp;
    if (dt > a.sumiuS) { this.buf = []; this.f = null; }
    this.buf.push(rssi); if (this.buf.length > a.mediana) this.buf.shift();
    const m = [...this.buf].sort((x, y) => x - y)[this.buf.length >> 1];
    this.f = this.f === null ? m : this.f + (m - this.f) * (1 - Math.exp(-Math.min(dt, 1) / a.suave));
    this.tp = t;
  }
  get ouve() { return this.t - this.tp < this.a.sumiuS && this.f !== null; }
  get rel() { return this.ouve ? this.f - this.cal : -99; }   // dB above / below the 1 m calibration
  passo(t) {
    const a = this.a, dt = t - this.t; this.t = t; const r = this.rel;
    if (!this.on) { if (r > a.liga && this.buf.length >= a.mediana) { this.t1 ??= t; if (t - this.t1 >= a.ligaS) { this.on = true; this.t0 = null; } } else this.t1 = null; }
    else if (r < a.desliga) { this.t0 ??= t; if (t - this.t0 >= a.desligaS) { this.on = false; this.t1 = null; } } else this.t0 = null;
    // glued / let go: a second, closer threshold pair
    const muda = this.colado ? r < a.solta : this.on && r > a.cola;
    if (!muda) this.tc = null; else { this.tc ??= t; if (t - this.tc >= (this.colado ? a.soltaS : a.colaS)) { this.colado = !this.colado; this.tc = null; } }
    if (!this.on) this.colado = false;
    const alvo = this.on ? 1 : 0.6 * Math.min(1, Math.max(0, (r - a.brilho0) / (a.brilho1 - a.brilho0)));
    this.luz += (alvo - this.luz) * (1 - Math.exp(-dt / a.luzS));
    return this;
  }
  get estica() { return this.colado ? Math.min(1, Math.max(0, (this.a.cola - this.rel) / (this.a.cola - this.a.solta))) : 0; }  // 0 = pressed together, 1 = about to let go
  get intervalo() { return (this.on ? this.a.juntoMs : this.ouve ? this.a.pertoMs : this.a.buscaMs) / 1000; }
}
// ---- radio model (assumptions, sources in LEIA-ME.md) ----
const RADIO = {
  a1m: -55,            // dBm at 1 m, ordinary boards: assumed (an ESP-NOW project uses -50, a Wi-Fi one -55 as starting values)
  n: 2.5,              // path loss exponent: assumed (starting value of the same ESP-NOW project)
  pacote: 3, lugar: 4, // dB: packet to packet scatter / fading of the place; together 5 dB (arXiv 2006.06822)
  corpo: 15,           // dB, person in the way (same paper: 10 to 20)
  limite: -95          // dBm, below this packets are lost
};
const ANTENA = { boa: 0, provavel: 12, ruim: 28 };  // dB lost by the PAIR against ordinary boards; not measured
function gauss(r = Math.random) { return Math.sqrt(-2 * Math.log(1 - r())) * Math.cos(2 * Math.PI * r()); }
class Canal {
  constructor(perda, rnd = Math.random) { this.p = perda; this.r = rnd; this.x = gauss(rnd) * RADIO.lugar; this.d = null; this.t = 0; }
  media(d, corpo) { return RADIO.a1m - this.p - 10 * RADIO.n * Math.log10(Math.max(d, 0.05)) - (corpo ? RADIO.corpo : 0); }
  mede(t, d, corpo) {                     // null = lost packet
    const mov = this.d === null ? 0 : Math.abs(d - this.d), k = Math.exp(-mov / 0.06 - (t - this.t) / 8);   // fading changes every ~6 cm and slowly with time
    this.x = this.x * k + gauss(this.r) * RADIO.lugar * Math.sqrt(1 - k * k); this.d = d; this.t = t;
    const v = Math.round(this.media(d, corpo) + this.x + gauss(this.r) * RADIO.pacote);
    return this.r() < 1 / (1 + Math.exp((v - RADIO.limite) / 1.5)) || this.r() < 0.03 ? null : v;
  }
}
if (typeof module !== "undefined") module.exports = { AJUSTE, RADIO, ANTENA, Coracao, Canal };
