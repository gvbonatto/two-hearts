// Light modes: shake to go to the next one. Six for each heart, inside its own palette (pink: red always leads; blue: red never leads).
// A mode is a pure function of LED index, time and slot position -> [sRGB colour, brightness factor], so the firmware can copy it line by line.
const L3 = (a, b, k) => a.map((v, j) => Math.round((v ** 2.2 + (b[j] ** 2.2 - v ** 2.2) * Math.min(1, Math.max(0, k))) ** (1 / 2.2)));   // colour blend in linear light, as the LEDs do
const acaso = i => ((i * 2654435761) >>> 0) / 4294967296, onda = v => .5 + .5 * Math.sin(v), sino = (v, l) => Math.exp(-((v / l) ** 2)), VOLTA = 2 * Math.PI / 24;
const pisca = (i, t) => { const v = (t / (2.6 + 2.2 * acaso(i + 1)) + acaso(i + 77)) % 1; return v < .4 ? Math.sin(Math.PI * v / .4) ** 2 : 0; };   // each LED on its own slow clock
const MODOS = {
  rosa: [
    { nome: "Rosa", texto: "respira devagar", cores: ["#ff3fae"], respira: true, f: () => [[255, 63, 174], 1] },
    { nome: "Cereja", texto: "bate como um coração", cores: ["#d4143c", "#ff5a96"], f: (i, t) => { const v = (t * 1.05) % 1, p = sino(v - .15, .07) + .7 * sino(v - .4, .08); return [L3([212, 20, 60], [255, 90, 150], p), .45 + 1.05 * p]; } },
    { nome: "Pôr do sol", texto: "laranja, coral e magenta girando", cores: ["#ff7a2e", "#ff3f6e", "#e046c8"], f: (i, t) => { const k = 2 * onda(VOLTA * i - .7 * t); return [k < 1 ? L3([255, 122, 46], [255, 63, 110], k) : L3([255, 63, 110], [224, 70, 200], k - 1), .85 + .3 * onda(2 * VOLTA * i + .9 * t)]; } },
    { nome: "Pétalas", texto: "pontinhos claros abrem e somem", cores: ["#ff3f96", "#ffc4dc"], f: (i, t) => { const p = pisca(i, t); return [L3([255, 63, 150], [255, 196, 220], p), .45 + 1.15 * p]; } },
    { nome: "Algodão-doce", texto: "rosa e lilás trocam de lado", cores: ["#ff5fb8", "#f0a0ea"], f: (i, t, x) => { const k = onda(x * .09 + 1.1 * t); return [L3([255, 95, 184], [240, 160, 234], k), .8 + .35 * k]; } },
    { nome: "Fita", texto: "um rastro corre pelo contorno", cores: ["#c8207e", "#ff6ad2"], f: (i, t) => { const r = Math.exp(-((((7 * t - i) % 24) + 24) % 24) / 4.5); return [L3([200, 32, 126], [255, 106, 210], 1.3 * r), .45 + 1.5 * r]; } }],
  azul: [
    { nome: "Azul", texto: "respira devagar", cores: ["#2c74ff"], respira: true, f: () => [[44, 116, 255], 1] },
    { nome: "Mar", texto: "ondas sobem pelo coração", cores: ["#1546ff", "#19c8e6"], f: (i, t, x, y) => { const k = onda(.17 * y - 1.9 * t); return [L3([21, 70, 255], [25, 200, 230], k), .55 + .75 * k]; } },
    { nome: "Aurora", texto: "verde, azul e violeta deslizam", cores: ["#22e39a", "#2a7bff", "#8a4dff"], f: (i, t) => { const k = onda(VOLTA * i + .5 * t) + onda(2 * VOLTA * i - .8 * t); return [k < 1 ? L3([34, 227, 154], [42, 123, 255], k) : L3([42, 123, 255], [138, 77, 255], k - 1), .75 + .4 * onda(3 * VOLTA * i + t)]; } },
    { nome: "Estrelas", texto: "céu escuro com pontos cintilando", cores: ["#1a2cff", "#cfe4ff"], f: (i, t) => { const p = pisca(i + 40, t); return [L3([26, 44, 255], [207, 228, 255], p), .35 + 1.3 * p]; } },
    { nome: "Chuva", texto: "gotas descem pelos dois lados", cores: ["#0b4dff", "#5fc8ff"], f: (i, t, x, y) => { const g = 56 - 66 * ((t / 1.7 + (x < 0 ? .5 : 0)) % 1), a = y - g, p = a > 0 ? Math.exp(-a / 11) : Math.exp(a / 3); return [L3([11, 77, 255], [95, 200, 255], p), .35 + 1.25 * p]; } },
    { nome: "Gelo", texto: "um reflexo branco-azulado atravessa", cores: ["#3c96ff", "#b4ecff"], f: (i, t, x, y) => { const p = sino((x + .6 * y - 8) - (110 * ((t / 3.2) % 1) - 55), 13); return [L3([60, 150, 255], [180, 236, 255], p), .6 + .95 * p]; } }]
};
const CHACOALHA = { vitrine: 6, grava: 5 };  // the gesture itself is in sacudida.js; s of full show after a change; s before saving the mode to flash
class Modos {
  constructor(lista, n = 0) { this.lista = lista; this.n = this.velho = n; this.quando = -99; }
  escolhe(n, t) { if (n === this.n) return; this.velho = this.n; this.n = n; this.quando = t; }
  proximo(t) { this.escolhe((this.n + 1) % this.lista.length, t); }
  get modo() { return this.lista[this.n]; }
  vitrine(t) { return Math.min(1, Math.max(0, (CHACOALHA.vitrine + 1.5 - (t - this.quando)) / 1.5)); }      // brighter for a few seconds after a change, then back to the calm level
  le(i, t, x, y) {                                                                                      // the new mode pours from the top to the tip in 0.7 s
    const a = this.modo.f(i, t, x, y), k = Math.min(1, Math.max(0, ((t - this.quando) / .7 * 62 - (54 - y)) / 8)); if (k >= 1) return a;
    const b = this.lista[this.velho].f(i, t, x, y); return [L3(b[0], a[0], k), b[1] + (a[1] - b[1]) * k]; }
}
// final light of one heart: fluid level x mode, and the other heart's colours where they are mixed. Returns [brightness 0..1, colour] per LED
function pinta(fl, eu, outro, t, xy) {
  return xy.map(([x, y], i) => { const a = eu.le(i, t, x, y), c = fl.c[i], b = 1 + (a[1] - 1) * (1 - .8 * fl.m[i]);
    return [Math.min(1, fl.luz[i] * b), c > .004 ? L3(a[0], outro.le(i, t, x, y)[0], c) : a[0]]; });
}
if (typeof module !== "undefined") module.exports = { MODOS, Modos, CHACOALHA, pinta };
