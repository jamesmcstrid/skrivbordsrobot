// Prov på datorn: modulerna servo och rorelse i C++ mot skissens JavaScript.
//
// Plockar ut blocket mellan RORELSE-START och RORELSE-SLUT ur
// docs/beteende-skiss.html, kör samma förlopp genom det och genom C++-koden
// (byggd med double och med float) och jämför alla tal efter varje rad. Som
// firmware/lo/test/modell-prov.js gör med beteendemodellen.
//
// Förloppen byggs här. Det vanliga förloppet drivs av skissens beteendemodell
// (blocket MODELL) och en blick som hoppar som i skissen (MOODS), så att
// huvudet rör sig som det skulle göra i skissen. Ur det räknas hur stor del av
// tiden servona har puls (B14).
//
// Körs av Makefile: node rorelse-prov.js <prov-double> <prov-float> <arbetsmapp>

'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const [binDouble, binFloat, arbete] = process.argv.slice(2);
const skiss = path.join(__dirname, '..', '..', '..', 'docs', 'beteende-skiss.html');
const html = fs.readFileSync(skiss, 'utf8');

function block(start, slut) {
  const a = html.indexOf(start), b = html.indexOf(slut);
  if (a < 0 || b < a) throw new Error('Hittar inte ' + start + ' och ' + slut + ' i ' + skiss);
  return html.slice(a, b);
}

// ---------------------------------------------------------------- skissens kod

const rorelseBlock = block('// RORELSE-START', '// RORELSE-SLUT');
function laddaRorelse() {
  return new Function(rorelseBlock + '\nreturn { servo: servo, rorelse: rorelse };')();
}
const modellBlock = block('// MODELL-START', '// MODELL-SLUT');
const moodsText = block('var MOODS = {', '// MODELL-START');
const MOODS = new Function(moodsText + '\nreturn MOODS;')();
function laddaModell() {
  return new Function('MOODS', modellBlock +
    '\nreturn { K: K, HANDELSER: HANDELSER, tiden: tiden, valj: valj, borjaOm: function () { S = nytt(); }, S: function () { return S; } };')(MOODS);
}

const R = laddaRorelse();
const VRID = R.servo.VRID, LUT = R.servo.LUT;
const SK = R.servo.K, RK = R.rorelse.K;
const UTTRYCK = R.rorelse.UTTRYCK, REAKTION = R.rorelse.REAKTION;

// ---------------------------------------------------------------- slump med fast frö

let fro = 20261205;
function slump() {   // mulberry32, som i firmware/lo/test
  fro |= 0; fro = (fro + 0x6D2B79F5) | 0;
  let t = Math.imul(fro ^ (fro >>> 15), 1 | fro);
  t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
  return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
}
function rnd(a, b) { return a + slump() * (b - a); }

// ---------------------------------------------------------------- förloppen

const DT = 0.02;   // 50 gånger per sekund, som pulsen
const forlopp = [];
const prov = [];
function nytt(namn) { prov.push({ namn: namn, rad: forlopp.length }); forlopp.push('# ' + namn); }
function s(dt, bx, by, ut, st, re, ho, be, va) {
  forlopp.push(['s', dt, bx, by, ut, st, re, ho ? 1 : 0, be ? 1 : 0, va ? 1 : 0].join(' '));
}
function vila(sek, ut) { const n = Math.round(sek / DT); for (let i = 0; i < n; i++) s(DT, 0, 0, ut || 0, 1, 0, 0, 0, 0); }

// 1. Blicken leder: från vila tittar Lo 20 bildpunkter åt höger.
nytt('blick');
vila(1);
for (let i = 0; i < 150; i++) s(DT, 20, 0, 0, 1, 0, 0, 0, 0);

// 2. Hoppar till: ögonen åt sidan, Förvånad i 0,7 s.
nytt('hoppar');
vila(1);
for (let i = 0; i < 150; i++) s(DT, -16, 2, 0, 1, i === 0 ? 3 : 0, i < 35, 0, 0);

// 3. Vält mitt i en rörelse, sedan upp igen.
nytt('valt');
vila(1);
for (let i = 0; i < 20; i++) s(DT, 24, -10, 0, 1, i === 0 ? 2 : 0, 0, 0, 0);
for (let i = 0; i < 100; i++) s(DT, 24, -10, 3, 1, 0, 0, 0, 1);
for (let i = 0; i < 200; i++) s(DT, 0, 0, 6, 1, 0, 0, 0, 0);

// 4. Varje uttryck i tur och ordning: 8 s Vaken, sedan 8 s uttrycket.
nytt('uttryck');
vila(1);
for (let id = 0; id < UTTRYCK.length; id++) {
  vila(8);
  for (let i = 0; i < 400; i++) s(DT, 0, 0, id, 1, 0, 0, 0, 0);
}

// 5. Det vanliga förloppet: skissens modell och blick. Lo står på skrivbordet,
// någon petar, klappar och knuffar ibland i tio minuter, sedan lämnas Lo ifred.
function vanligt(namn, minuter, takt, ifredSek) {
  const M = laddaModell();
  const sac = { x: 0, y: 0, fx: 0, fy: 0, tx: 0, ty: 0, ts: 0, td: 0.09 };
  let t = 0, mood = 'vaken', styrka = 1, nextSac = 1.2, dartSide = 1, hopp0 = -9, finger = -9;
  function look(x, y, td) {
    sac.fx = sac.x; sac.fy = sac.y; sac.tx = Math.max(-24, Math.min(24, x)); sac.ty = Math.max(-15, Math.min(15, y));
    sac.ts = t; sac.td = td || rnd(0.07, 0.11);
  }
  function back(u) { const c = 1.4, v = u - 1; return 1 + (c + 1) * v * v * v + c * v * v; }
  function hand(h) {
    const r = M.HANDELSER[h](); M.S().tid = 0;
    if (r.reaktion === 'hoppar') { hopp0 = t; nextSac = t + 0.9; look((slump() < 0.5 ? -1 : 1) * rnd(12, 20), rnd(-4, 4), 0.07); }
    else if (r.reaktion === 'tittar') { look(rnd(-18, 18), rnd(-8, 10), 0.08); nextSac = t + 1.2; }
    if (h === 'klapp') finger = t + 1.2;   // en klapp är ett finger som stryker över skärmen
    return REAKTION.indexOf(r.reaktion);
  }
  nytt(namn);
  const slut = minuter * 60 + ifredSek;
  while (t < slut) {
    let re = 0;
    if (t < minuter * 60 && slump() < DT / takt) {
      const v = slump();
      re = hand(v < 0.5 ? 'peta' : v < 0.85 ? 'klapp' : 'knuff');
    }
    M.tiden(DT);
    const val = M.valj(mood);
    if (val.id !== mood) nextSac = t + 0.4;
    mood = val.id; styrka = val.styrka;
    const hp = t - hopp0 < M.K.hoppTid;
    const m = hp ? MOODS.forvanad : (styrka >= 0.5 || mood === 'sover') ? MOODS[mood] : MOODS.vaken;
    const be = t < finger;
    if (mood !== 'sover') {
      if (t >= nextSac && !be) {
        if (m.dart) { dartSide = -dartSide; look(dartSide * rnd(10, 21), rnd(-3, 3), 0.06); }
        else {
          const hx = m.hold ? m.hold[0] : 0, hy = (m.hold ? m.hold[1] : 0) + (m.low || 0);
          const big = slump() < 0.3, home = (Math.abs(sac.x - hx) + Math.abs(sac.y - hy) > 9) && slump() < 0.45;
          if (home) look(hx, hy);
          else look(hx + rnd(-1, 1) * (big ? 20 : 8) * m.amp, hy + rnd(-1, 1) * (big ? 11 : 5) * m.amp);
        }
        nextSac = t + rnd(m.sac[0], m.sac[1]);
      }
    } else if (Math.abs(sac.tx) + Math.abs(sac.ty) > 0.5) look(0, 0, 0.3);
    const e = back(Math.min(1, (t - sac.ts) / sac.td));
    sac.x = sac.fx + (sac.tx - sac.fx) * e; sac.y = sac.fy + (sac.ty - sac.fy) * e;
    s(DT, sac.x, sac.y, UTTRYCK.indexOf(mood), styrka, re, hp, be, M.S().valt);
    t += DT;
  }
}
vanligt('vanligt', 10, 40, 240);   // en händelse var 40:e sekund i snitt, sedan fyra minuter ifred
vanligt('livligt', 5, 10, 0);      // en händelse var 10:e sekund
vanligt('ensam', 0, 1, 200);       // ingen rör Lo: vaken, trött, sover

// 6. Slump: allt blandat, ojämna tidssteg och kommandon direkt till servo.
nytt('slump');
{
  let bx = 0, by = 0, ut = 0, st = 1, be = 0, va = 0, ho = 0;
  for (let i = 0; i < 60000; i++) {
    const u = slump();
    if (u < 0.01) { bx = rnd(-30, 30); by = rnd(-20, 20); }
    else if (u < 0.013) { ut = Math.floor(rnd(-1, 12)); st = slump() < 0.3 ? rnd(0, 1) : 1; }
    else if (u < 0.0135) be = 1 - be;
    else if (u < 0.0137) va = 1 - va;
    else if (u < 0.0145) {
      const v = slump(), a = Math.floor(rnd(0, 2));
      if (v < 0.4) forlopp.push('g ' + a + ' ' + rnd(-60, 60) + ' ' + rnd(-5, 90));
      else if (v < 0.5) forlopp.push('h ' + a + ' ' + (slump() < 0.5 ? 1 : 0));
      else if (v < 0.6) forlopp.push('l ' + a);
      else if (v < 0.7) forlopp.push('m ' + a + ' ' + rnd(-20, 30));
      else if (v < 0.8) forlopp.push('k ' + a + ' ' + rnd(1300, 1800) + ' ' + rnd(5, 16) + ' ' + (slump() < 0.5 ? 1 : -1));
      else if (v < 0.85) forlopp.push('f ' + rnd(0, 50));
      else if (v < 0.9) forlopp.push('a ' + (slump() < 0.8 ? 1 : 0));
      else if (v < 0.95) forlopp.push('n');
      else forlopp.push('o');
    }
    const re = slump() < 0.003 ? Math.floor(rnd(1, 4)) : 0;
    if (re === 3) ho = 35;
    const w = slump(), dt = w < 0.8 ? DT : w < 0.97 ? rnd(0, 0.06) : rnd(0.06, 0.3);
    s(dt, bx, by, ut, st, re, ho > 0, be, va);
    if (ho > 0) ho--;
  }
}

// ---------------------------------------------------------------- kör

function g17(x) { return typeof x === 'boolean' ? (x ? 1 : 0) : Number(x).toPrecision(17); }
function korJs() {
  const { servo, rorelse } = laddaRorelse();
  const ut = [];
  function axlar() {
    const d = [];
    for (let i = 0; i < 2; i++) {
      const l = servo.lage(i);
      d.push(g17(l.vinkel), g17(l.fart), g17(l.mal), l.puls ? 1 : 0, l.ror ? 1 : 0, l.hall ? 1 : 0, l.steg, g17(l.us));
    }
    return d.join(' ');
  }
  for (const r of forlopp) {
    const c = r[0], v = r.slice(2).split(' ').map(Number);
    if (c === '#') { servo.nollstall(); rorelse.nollstall(); ut.push(r); continue; }
    if (c === 's') {
      const u = rorelse.steg(v[0], { blickX: v[1], blickY: v[2], uttryck: v[3], styrka: v[4], reaktion: v[5],
        hoppar: v[6] !== 0, beroring: v[7] !== 0, valt: v[8] !== 0 });
      servo.steg(v[0]);
      ut.push('s ' + axlar() + ' ' + [u.ogaX, u.ogaY, u.flyttX, u.flyttY, u.sned, u.vridVill, u.lutVill, u.vridMal, u.lutMal].map(g17).join(' ') +
        ' ' + (u.nyttMal ? 1 : 0));
      continue;
    }
    let svar = 0;
    if (c === 'x') servo.steg(v[0]);
    else if (c === 'g') svar = servo.gaTill(v[0], v[1], v[2]);
    else if (c === 'h') servo.hall(v[0], v[1] !== 0);
    else if (c === 'l') servo.slapp(v[0]);
    else if (c === 'm') servo.matt(v[0], v[1]);
    else if (c === 'k') svar = servo.kalibrera(v[0], v[1], v[2], v[3]) ? 1 : 0;
    else if (c === 'f') servo.sattMinFart(v[0]);
    else if (c === 'a') servo.sattSlappIVila(v[0] !== 0);
    else if (c === 'n') servo.nodstopp();
    else if (c === 'o') servo.aterstall();
    ut.push(c + ' ' + svar + ' ' + (servo.stoppad() ? 1 : 0) + ' ' + axlar());
  }
  return ut;
}

fs.mkdirSync(arbete, { recursive: true });
const filIn = path.join(arbete, 'rorelse-forlopp.txt');
fs.writeFileSync(filIn, forlopp.join('\n') + '\n');
const js = korJs();
function korCpp(bin) {
  return execFileSync(bin, [], { input: fs.readFileSync(filIn), maxBuffer: 1 << 30 }).toString('utf8').trimEnd().split(/\r?\n/);
}

// ---------------------------------------------------------------- jämför

// Fälten på en s-rad: typ, sedan per axel vinkel fart mal puls ror hall steg us, sedan ut.
const AXELFALT = ['vinkel', 'fart', 'mål', 'puls', 'rör', 'håll', 'steg', 'us'];
const FALT_S = ['typ'];
['vrid', 'lut'].forEach(function (a) { AXELFALT.forEach(function (f) { FALT_S.push(a + ' ' + f); }); });
FALT_S.push('ogaX', 'ogaY', 'flyttX', 'flyttY', 'sned', 'vridVill', 'lutVill', 'vridMål', 'lutMål', 'nyttMål');
const DISKRET_S = new Set([4, 5, 6, 7, 12, 13, 14, 15, 26]);
const STEG_S = new Set([7, 15]);
const VINKEL_S = [1, 9];   // vridens och lutens vinkel

function jamfor(namn, cpp, tol) {
  if (cpp.length !== js.length) throw new Error(namn + ': ' + cpp.length + ' rader, skissen ' + js.length);
  let storst = 0, var_ = '', olika = 0, storstVinkel = 0;
  const exempel = [];
  for (let i = 0; i < js.length; i++) {
    if (js[i][0] === '#') { if (cpp[i] !== js[i]) throw new Error(namn + ': raderna går isär vid ' + i); continue; }
    const a = js[i].split(' '), b = cpp[i].split(' ');
    if (a.length !== b.length || a[0] !== b[0]) throw new Error(namn + ': olika rader vid ' + (i + 1) + '\n' + js[i] + '\n' + cpp[i]);
    const arS = a[0] === 's';
    let lika = true;
    for (let k = 1; k < a.length; k++) {
      const x = Number(a[k]), y = Number(b[k]);
      // På kommandorader är fält 1 och 2 svar och stopp, sedan axlarna från fält 3.
      const ak = arS ? k : k - 2, diskret = arS ? DISKRET_S.has(k) : (k <= 2 || DISKRET_S.has(ak));
      // Pulsen i steg får skilja ett steg med float: avrundningen till hela steg.
      const arSteg = arS ? STEG_S.has(k) : STEG_S.has(ak);
      if (diskret) { if (Math.abs(x - y) > (arSteg && tol > 1e-6 ? 1 : 0)) lika = false; continue; }
      if (x !== x && y !== y) continue;
      const d = Math.abs(x - y);
      if (d > storst) { storst = d; var_ = (arS ? FALT_S[k] : (k <= 2 ? 'svar' : FALT_S[ak])) + ' på rad ' + (i + 1); }
      if ((arS && VINKEL_S.indexOf(k) >= 0) || (!arS && VINKEL_S.indexOf(ak) >= 0)) storstVinkel = Math.max(storstVinkel, d);
      if (d > tol) lika = false;
    }
    if (!lika) {
      olika++;
      if (exempel.length < 3) exempel.push('  rad ' + (i + 1) + ' (' + forlopp[i] + ')\n    skissen ' + js[i] + '\n    C++     ' + cpp[i]);
    }
  }
  return { storst: storst, var_: var_, olika: olika, storstVinkel: storstVinkel, exempel: exempel };
}

let fel = 0;
function kolla(text, ok) { console.log((ok ? 'ok   ' : 'FEL  ') + text); if (!ok) fel++; }
const antalRader = forlopp.filter(function (r) { return r[0] !== '#'; }).length;
console.log('Blocket RORELSE i skissen: ' + rorelseBlock.split('\n').length + ' rader. Förlopp: ' + prov.length + ', rader: ' + antalRader + '.');

const rd = jamfor('double', korCpp(binDouble), 1e-9);
kolla('C++ med double mot skissen: största avvikelse ' + rd.storst.toExponential(2) + ' (' + rd.var_ + '), rader med annat utfall: ' + rd.olika + '.',
  rd.storst <= 1e-9 && rd.olika === 0);
if (rd.olika > 0) rd.exempel.forEach(function (e) { console.log(e); });

// Med float kan ett beslut vid en tröskel falla åt andra hållet, och då går
// huvudet en annan väg en stund. Det räknas, men bara stora skillnader är fel.
const rf = jamfor('float', korCpp(binFloat), 0.05);
const andelF = rf.olika / antalRader;
kolla('C++ med float mot skissen: rader som skiljer mer än 0,05: ' + rf.olika + ' av ' + antalRader + ' (' + (andelF * 100).toFixed(2).replace('.', ',') +
  ' %). Största skillnad i vinkel ' + rf.storstVinkel.toFixed(3) + ' grader.', andelF < 0.01);

// ---------------------------------------------------------------- det som väntas

function rader(namn) {
  const i = prov.findIndex(function (p) { return p.namn === namn; });
  const slut = i + 1 < prov.length ? prov[i + 1].rad : forlopp.length;
  const ut = [];
  let t = 0;
  for (let r = prov[i].rad + 1; r < slut; r++) {
    const f = js[r].split(' ');
    if (f[0] !== 's') { ut.push(null); continue; }
    const inn = forlopp[r].split(' ').map(Number);
    t += inn[1];
    ut.push({ t: t, inn: inn, vrid: Number(f[1]), vfart: Number(f[2]), vpuls: f[4] === '1', lut: Number(f[9]), lfart: Number(f[10]),
      lpuls: f[12] === '1', vsteg: Number(f[7]), lsteg: Number(f[15]), ogaX: Number(f[17]), ogaY: Number(f[18]), sned: Number(f[21]),
      vridMal: Number(f[24]), lutMal: Number(f[25]), nytt: f[26] === '1' });
  }
  return ut;
}
function sek(x) { return x.toFixed(2).replace('.', ',') + ' s'; }
function tal1(x) { return x.toFixed(1).replace('.', ','); }
function pct(x) { return (x * 100).toFixed(0) + ' %'; }

console.log('');
console.log('Väntat:');
let r = rader('blick');
let t0 = r.find(function (x) { return x.inn[2] === 20; }).t - DT;
let forstRor = r.find(function (x) { return x.vrid !== 0; });
let sista = r[r.length - 1];
kolla('Blicken leder: ögonen på 20 bildpunkter direkt, huvudet syns röra sig efter ' + sek(forstRor.t - t0) + ' (0,15 till 0,25), stannar på ' +
  tal1(sista.vrid) + ' grader (60 % av 12,5) och ögonen på ' + tal1(sista.ogaX) + ' bildpunkter.',
  r.find(function (x) { return x.inn[2] === 20; }).ogaX === 20 && forstRor.t - t0 > 0.15 - 1e-9 && forstRor.t - t0 < 0.25 &&
  Math.abs(sista.vrid - 7.5) < 1e-9 && Math.abs(sista.ogaX - 8) < 1e-6);

r = rader('hoppar');
t0 = r.find(function (x) { return x.inn[6] === 3; }).t - DT;
forstRor = r.find(function (x) { return x.lut !== 10 || x.vrid !== 0; });
kolla('Hoppar till: huvudet syns röra sig efter ' + sek(forstRor.t - t0) + ' (0,15 till 0,25), lutningen upp till ' + tal1(Math.max.apply(null, r.map(function (x) { return x.lut; }))) + ' grader.',
  forstRor.t - t0 > 0.15 - 1e-9 && forstRor.t - t0 < 0.25);

r = rader('valt');
const iValt = r.findIndex(function (x) { return x.inn[9] === 1; });
const iUpp = r.findIndex(function (x, i) { return i > iValt && x.inn[9] === 0; });
let tyst = true, stilla = true;
for (let i = iValt; i < iUpp; i++) {
  if (r[i].vpuls || r[i].lpuls || r[i].vsteg !== 0 || r[i].lsteg !== 0) tyst = false;
  if (r[i].vrid !== r[iValt].vrid || r[i].lut !== r[iValt].lut) stilla = false;
}
const efter = r.slice(iUpp).find(function (x) { return x.vpuls || x.lpuls; });
kolla('Vält mitt i en rörelse vid ' + tal1(r[iValt - 1].vrid) + ' grader: ingen puls från samma steg, huvudet står kvar i ' + sek((iUpp - iValt) * DT) +
  ', och efteråt börjar pulsen där huvudet stod.', iValt > 0 && r[iValt - 1].vpuls && tyst && stilla && efter !== undefined);

// Gränser i alla förlopp som bara går genom rorelse.
let inom = true, snedMax = 0, ogaMax = 0, fartMax = 0;
prov.forEach(function (p) {
  if (p.namn === 'slump') return;
  rader(p.namn).forEach(function (x) {
    if (!x) return;
    if (x.vridMal < SK.omradeMin[VRID] - 1e-9 || x.vridMal > SK.omradeMax[VRID] + 1e-9 || x.lutMal < SK.omradeMin[LUT] - 1e-9 || x.lutMal > SK.omradeMax[LUT] + 1e-9) inom = false;
    snedMax = Math.max(snedMax, Math.abs(x.sned));
    ogaMax = Math.max(ogaMax, Math.abs(x.ogaX) / RK.ogaMaxX, Math.abs(x.ogaY) / RK.ogaMaxY);
    fartMax = Math.max(fartMax, Math.abs(x.vfart) / SK.maxFart[VRID], Math.abs(x.lfart) / SK.maxFart[LUT]);
  });
});
kolla('rorelse ger bara mål inom området vrid ±40 och lut -5 till +18. Snedast ' + tal1(snedMax) + ' grader (högst 12), ögonen högst ' + pct(ogaMax) +
  ' av gränsen, farten högst ' + pct(fartMax) + ' av gränsen.', inom && snedMax <= 12 && ogaMax <= 1 && fartMax <= 1 + 1e-9);

// Hur stor del av tiden servona har puls (B14).
function puls(namn, fran, till) {
  const rr = rader(namn).filter(function (x) { return x && x.t > fran && x.t <= till; });
  let n = 0, v = 0, l = 0, flytt = 0, pa = 0, fore = false;
  rr.forEach(function (x) {
    n++; if (x.vpuls) v++; if (x.lpuls) l++;
    const p = x.vpuls || x.lpuls;
    if (p) pa++;
    if (p && !fore) flytt++;
    fore = p;
  });
  return { andel: pa / n, vrid: v / n, lut: l / n, perMin: flytt / ((till - fran) / 60), medel: pa * DT / Math.max(1, flytt) };
}
console.log('');
console.log('Puls på servona (B14):');
function pulsRad(text, p) {
  console.log('  ' + text + ': ' + pct(p.andel) + ' av tiden (vrid ' + pct(p.vrid) + ', lut ' + pct(p.lut) + '), ' + tal1(p.perMin) +
    ' gånger per minut, ' + tal1(p.medel).replace('.', ',') + ' s per gång.');
}
const pv = puls('vanligt', 0, 600), pi = puls('vanligt', 600, 840), pl = puls('livligt', 0, 300), pe = puls('ensam', 0, 165);
pulsRad('Vanligt förlopp, tio minuter med en händelse var 40:e sekund', pv);
pulsRad('Samma förlopp, fyra minuter ifred efteråt', pi);
pulsRad('Livligt, en händelse var 10:e sekund', pl);
pulsRad('Ensam, vaken tills Lo somnar', pe);
kolla('Servona har puls mindre än en fjärdedel av tiden i det vanliga förloppet (' + pct(pv.andel) + ').', pv.andel < 0.25);
const sover = rader('ensam').filter(function (x) { return x && x.inn[4] === UTTRYCK.indexOf('sover'); });
kolla('När Lo sover har servona ingen puls efter de första sekunderna (' + sover.length + ' steg).',
  sover.length > 1000 && sover.slice(250).every(function (x) { return !x.vpuls && !x.lpuls; }));

// Hållningen per uttryck: var huvudet står efter 8 s med full styrka.
console.log('');
console.log('Hållningen per uttryck, 8 s efter Vaken (vrid, lut, sned på skärmen):');
r = rader('uttryck');
const rad = [];
for (let id = 0; id < UTTRYCK.length; id++) {
  const x = r[Math.round(1 / DT) + id * 800 + 799];
  rad.push(UTTRYCK[id] + ' ' + tal1(x.vrid) + ', ' + tal1(x.lut) + ', ' + tal1(x.sned));
}
console.log('  ' + rad.join('; '));

console.log('');
console.log(fel === 0 ? 'Alla prov gick igenom.' : fel + ' prov gick inte igenom.');
process.exit(fel === 0 ? 0 : 1);
