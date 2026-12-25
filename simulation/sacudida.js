// Tells a shake on purpose from a bag that is moving. Input: the instant (s) of each contact of the spring switch.
// Rule: be still first (`quieto`), then shake without a pause longer than `folga` for `dura` s, with at least `contatos` contacts.
// `vezes: 2` asks for two shakes with a stop of `pausa` s between them and stillness for `fim` s after the second.
// A bag in motion is never still, and steps come in bursts with a pause between them, so it fails both parts.
const SENSIBILIDADE = {
  alta:  { quieto: 0.8, folga: 0.32, dura: 0.6, contatos: 5 },
  media: { quieto: 1.5, folga: 0.30, dura: 1.0, contatos: 8 },
  baixa: { quieto: 2.0, folga: 0.28, dura: 1.5, contatos: 12 },
  mochila: { quieto: 1.5, folga: 0.30, dura: 0.6, contatos: 6, vezes: 2, pausa: [0.4, 1.4], fim: 0.5 }   // shake, stop, shake, stop
};
class Sacudida {
  constructor(aj = SENSIBILIDADE.mochila) { this.a = { vezes: 1, pausa: [0, 0], fim: 0, ...aj }; this.ult = -99; this.ini = 0; this.n = 0; this.feitas = 0; this.vale = false; }
  get boa() { return this.vale && this.ult - this.ini >= this.a.dura && this.n >= this.a.contatos; }   // the current burst is long and dense enough
  contato(t) {                                   // call on every contact
    const a = this.a, p = t - this.ult; if (p < .004) return;     // bounce of the contact
    if (p > a.quieto) { this.vale = true; this.ini = t; this.n = 1; this.feitas = 0; }
    else if (p > a.folga) {
      if (this.boa && this.feitas + 1 < a.vezes && p >= a.pausa[0] && p <= a.pausa[1]) { this.feitas++; this.ini = t; this.n = 1; }
      else this.vale = false;                    // stopped at the wrong time: be still again first
    } else this.n++;
    this.ult = t;
  }
  passo(t) {                                     // call often; true once = shake recognised
    if (this.boa && this.feitas + 1 >= this.a.vezes && t - this.ult >= this.a.fim) { this.vale = false; return true; }
    return false;
  }
}
if (typeof module !== "undefined") module.exports = { SENSIBILIDADE, Sacudida };
