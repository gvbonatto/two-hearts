// Fluid light effect: the 24 LEDs are a closed channel of liquid light (D1..D24 follow the outline, D24 touches D1).
// h = liquid above / below the mean level, v = flow from LED i to i+1. Same maths fits the ESP32-C3: 24 cells, a few additions each, 50 times a second.
// m = how mixed each LED is: enters at the contact point only while glued, spreads, and drains when they let go.
// c = share of the other heart's colour shown by each LED (0 = own colour): m times two strands that swirl round the outline, own colour -> purple -> other colour.
// Direction is NOT measured: `lado` says on which side the other heart is (+1 right, -1 left, seen from the front).
// Buzzer: `modo` = short chirp of a shake. Call when they glue: pink chirps up, blue answers higher. [start s, from Hz, to Hz, length s]; square wave, as the passive buzzer gets from PWM.
const SOM = { rosa: [[0, 2600, 3300, .07], [.24, 3900, 4100, .11]], azul: [[.11, 3100, 3900, .07], [.24, 3300, 3500, .11]], modo: [[0, 2900, 4000, .05], [.075, 4000, 3500, .06]], silencio: 3 };  // silencio: s glued apart before it may play again
class Fluido {
  constructor(xs, lado) { this.xs = xs; this.n = xs.length; this.h = new Float64Array(this.n); this.v = new Float64Array(this.n); this.luz = new Float64Array(this.n); this.c = new Float64Array(this.n); this.m = new Float64Array(this.n); this.m2 = new Float64Array(this.n); this.t = 0; this.puxa = 0; this.nivel = .16; this.est = 0; this.colado = false; this.lado = lado; }
  set lado(s) { this._l = s; this.a = this.xs.map(x => Math.exp((x * s - 25.6) / 13)); }   // 1 at the contact point, fading over about 13 mm
  get lado() { return this._l; }
  chute(k) { for (let i = 0; i < this.n; i++) this.v[i] += k * (this.a[(i + 1) % this.n] - this.a[i]); }  // k > 0 rushes to the contact side, k < 0 away from it
  // e: { luz 0..1, on, colado, estica 0..1 }, sopro: breathing 0..1
  passo(dt, e, sopro, calmo = false) {
    const n = this.n, { h, v, a } = this; this.t += dt;
    if (!calmo && e.colado !== this.colado) this.chute(e.colado ? 7 : -16);      // splash when they join, recoil when they let go
    this.colado = e.colado; const k = 1 - Math.exp(-dt * 7);
    this.est += ((e.colado ? e.estica : 0) - this.est) * k;
    const puxa = e.colado ? .3 + 1.0 * this.est : e.on ? .42 : 1.2 * e.luz, nivel = Math.max(e.colado ? .92 - .6 * this.est : e.on ? .42 : .15 + .25 * e.luz, .6 * (e.vitrine || 0));   // vitrine: a mode was just changed, show it
    this.puxa += (puxa - this.puxa) * k; this.nivel += (nivel - this.nivel) * k;
    const g = 60, atrito = 1.5, sub = 2, d = dt / sub, w = 2 * Math.PI / n, m = calmo ? 0 : .10 + .10 * e.luz;
    const phi = i => -this.puxa * a[i] + m * (Math.sin(2 * w * i - .9 * this.t) + .7 * Math.sin(3 * w * i + 1.4 * this.t));  // pull of the other heart + slow swirl
    for (let s = 0; s < sub; s++) {
      for (let i = 0; i < n; i++) { const j = (i + 1) % n; v[i] += d * (-g * (h[j] - h[i] + .8 * (phi(j) - phi(i))) - atrito * v[i]); }
      for (let i = 0; i < n; i++) h[i] += d * (v[(i + n - 1) % n] - v[i]);
    }
    const { m: q, m2: q2, c } = this;
    for (let i = 0; i < n; i++) { const viz = q[(i + n - 1) % n] + q[(i + 1) % n] - 2 * q[i];
      q2[i] = Math.min(1, Math.max(0, q[i] + dt * (18 * viz + (e.colado ? 14 * a[i] * a[i] * (1 - q[i]) - (.02 + 1.5 * this.est * (1 - a[i])) * q[i] : -3 * q[i]))));
      c[i] = q2[i] * (.5 + .36 * Math.sin(2 * w * i - this._l * 1.7 * this.t) + .14 * Math.sin(3 * w * i + this._l * 1.1 * this.t)); }
    this.m = q2; this.m2 = q;
    const amp = e.colado ? .12 : e.on ? .35 : .5, b = this.nivel * (1 - amp + amp * sopro);
    for (let i = 0; i < n; i++) { const alvo = Math.min(1, Math.max(.02, b + h[i] * Math.min(1.1, .55 + this.nivel))); this.luz[i] = alvo; }   // 1 = the 30 % cap of the LEDs
    return this.luz;
  }
}
if (typeof module !== "undefined") module.exports = { Fluido, SOM };
