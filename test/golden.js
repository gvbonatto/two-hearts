// Runs the reference model on a made-up walk (come closer, touch, pull away) and writes inputs + results for compare.cpp.
const D = '../simulation/', { AJUSTE, Coracao, Canal } = require(D + 'logica.js'), { Fluido } = require(D + 'efeito.js'), { MODOS, Modos, pinta } = require(D + 'modos.js'), { Sacudida } = require(D + 'sacudida.js'), G = require(D + 'geometry.json');
let seed = 7; const rnd = () => { seed = (seed * 48271) % 2147483647; return seed / 2147483647; };
const out = [], put = (...a) => out.push(a.map(v => typeof v === 'number' ? +v.toPrecision(10) : v === true ? 1 : v === false ? 0 : v).join(' '));
for (const heart of [0, 1]) {
  const h = new Coracao(-67), radio = new Canal(12, rnd), side = heart ? -1 : 1, f = new Fluido(G.slotX, side), me = new Modos(heart ? MODOS.azul : MODOS.rosa, 2), you = new Modos(heart ? MODOS.rosa : MODOS.azul, 3);
  put('H', heart); let next = 0;
  for (let k = 1; k < 3000; k++) {
    const t = k * .02, d = t < 15 ? 6 - .39 * t : t < 32 ? .06 : Math.min(9, .06 + .5 * (t - 32));
    if (t >= next) { const r = radio.mede(t, d); if (r !== null) { h.pacote(t, r); put('P', t, r); } next = t + h.intervalo; }
    h.passo(t); if (k === 500) { me.proximo(t); put('N', t); }
    const breath = .5 - .5 * Math.cos(t * 6.283 / 3.2), e = { luz: h.luz, on: h.on, colado: h.colado, estica: h.estica, vitrine: me.vitrine(t) }; f.passo(.02, e, breath);
    put('S', t, h.on, h.colado, h.luz, h.estica, breath);
    if (k % 10 === 0) { const L = pinta(f, me, you, t, G.led); put('L', ...L.flatMap(([b, c]) => [b, ...c])); }
  }
}
for (const heart of [0, 1]) for (let m = 0; m < 6; m++) for (let q = 0; q < 60; q++) { const i = q % 24, t = rnd() * 40, [x, y] = G.led[i], [c, g] = (heart ? MODOS.azul : MODOS.rosa)[m].f(i, t, x, y); put('M', heart, m, i, t, ...c, g); }
const s = new Sacudida(); let c = 0;
for (let k = 0; k < 40000; k++) { const t = k * .005, u = t % 20, shaking = (u > 3 && u < 4.1) || (u > 4.8 && u < 5.9) || (u > 12 && u < 12.2 + rnd()); if (shaking && t > c) { s.contato(t); put('C', t); c = t + .02 + .1 * rnd(); } if (s.passo(t)) put('K', t); else if (k % 100 === 0) put('Q', t); }
console.log(out.join('\n'));
