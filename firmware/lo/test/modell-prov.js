// Prov på datorn: beteendemodellen i C++ mot skissens JavaScript.
//
// Plockar ut blocket mellan MODELL-START och MODELL-SLUT ur
// docs/beteende-skiss.html, kör samma förlopp genom det och genom C++-porten
// (byggd med double och med float) och jämför alla värden, valt uttryck och
// styrka efter varje steg. Kontrollerar också det som väntas ur skissen.
//
// Körs av Makefile: node modell-prov.js <prov-double> <prov-float> <arbetsmapp>

'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const [binDouble, binFloat, arbete] = process.argv.slice(2);
const skiss = path.join(__dirname, '..', '..', '..', 'docs', 'beteende-skiss.html');

// ---------------------------------------------------------------- skissens modell

function laddaModell() {
  const html = fs.readFileSync(skiss, 'utf8');
  const a = html.indexOf('// MODELL-START'), b = html.indexOf('// MODELL-SLUT');
  if (a < 0 || b < a) throw new Error('Hittar inte MODELL-START och MODELL-SLUT i ' + skiss);
  const block = html.slice(a, b);
  // MOODS behövs bara för namnen i visatNamn.
  const MOODS = { vaken: { namn: 'Vaken' }, nyfiken: { namn: 'Nyfiken' }, glad: { namn: 'Glad' },
    forvanad: { namn: 'Förvånad' }, skeptisk: { namn: 'Skeptisk' }, trott: { namn: 'Trött' },
    grater: { namn: 'Gråter' }, svettas: { namn: 'Svettas' }, sover: { namn: 'Sover' } };
  const fn = new Function('MOODS', block +
    '\nreturn { K: K, HANDELSER: HANDELSER, tiden: tiden, valj: valj, tararNu: tararNu, svettNu: svettNu,' +
    ' visatNamn: visatNamn, borjaOm: function () { S = nytt(); }, S: function () { return S; } };');
  return { modell: fn(MOODS), rader: block.split('\n').length };
}

function g17(x) { return Number(x).toPrecision(17); }

// Kör förloppet genom skissens modell, med samma utskrift som modell-prov.cpp.
function korJs(m, forlopp) {
  const ut = [];
  let mood = 'vaken', styrka = 1;
  function rad(typ, svar) {
    const S = m.S();
    let s = [typ, g17(S.pigg), g17(S.humor), g17(S.oro), g17(S.nyfiken), g17(S.talamod), S.sover ? 1 : 0,
      S.lyft ? 1 : 0, S.valt ? 1 : 0, g17(S.tid), mood, g17(styrka), m.tararNu(mood) ? 1 : 0,
      m.svettNu(mood) ? 1 : 0, S.vantar ? 1 : 0, m.visatNamn(mood)].join(' ');
    if (svar) s += ' |' + svar.reaktion + '|' + svar.text;
    ut.push(s);
  }
  for (const r of forlopp) {
    if (r[0] === '#') { m.borjaOm(); mood = 'vaken'; styrka = 1; ut.push(r); }
    else if (r[0] === 't') {
      m.tiden(Number(r.slice(2)));
      const v = m.valj(mood); mood = v.id; styrka = v.styrka;
      rad('t');
    } else if (r[0] === 'h') {
      const svar = m.HANDELSER[r.slice(2)]();
      m.S().tid = 0;   // som hand() i skissen
      rad('h', svar);
    } else if (r[0] === 'r') { m.borjaOm(); rad('r'); }
    else if (r[0] === 'n') { m.S().natt = Number(r.slice(2)); rad('n'); }     // dygnet, utifrån
    else if (r[0] === 'g') { m.S().trygg = Number(r.slice(2)); rad('g'); }    // minnet, utifrån
  }
  return ut;
}

// ---------------------------------------------------------------- förloppen

const DT = 1 / 30;
const forlopp = [];
const prov = [];   // namn och första raden, för kontrollerna

function nytt(namn) { prov.push({ namn: namn, rad: forlopp.length }); forlopp.push('# ' + namn); }
function vanta(s, dt) { dt = dt || DT; const n = Math.round(s / dt); for (let i = 0; i < n; i++) forlopp.push('t ' + dt); }
function h(namn) { forlopp.push('h ' + namn); }

nytt('ifred');
vanta(200);

nytt('petningar');
vanta(1);
for (let i = 0; i < 5; i++) { h('peta'); vanta(0.4); }
vanta(30);

nytt('knuffar');
vanta(1);
for (let i = 0; i < 4; i++) { h('knuff'); vanta(0.5); }
vanta(60);

nytt('skakning');
vanta(1);
h('skaka');
vanta(60);

nytt('lyft');
vanta(1);
h('lyft'); vanta(6); h('ner');
vanta(30);

nytt('valt');
vanta(1);
h('valt'); vanta(5); h('upp');
vanta(60);

// Lo välter mitt i ett lyft. Sinnena skickar ingen Ställ ner då (provat på
// kortet 2026-12-05), så vältet ska avsluta lyftet.
nytt('lyft-valt');
vanta(1);
h('lyft'); vanta(2); h('valt'); vanta(5); h('upp');
vanta(30);

nytt('sover-klapp');
vanta(180, 1);     // som Lämna ifred i skissen: 30 gånger fortare, steg om en sekund
vanta(2);
h('klapp');
vanta(20);

nytt('sover-knuff');
vanta(180, 1);
vanta(2);
h('knuff');
vanta(20);

// Långt förlopp med slumpade händelser och tidssteg. Fast frö, så att det är
// samma förlopp varje gång.
nytt('slump');
let fro = 20261204;
function slump() {   // mulberry32
  fro |= 0; fro = (fro + 0x6D2B79F5) | 0;
  let t = Math.imul(fro ^ (fro >>> 15), 1 | fro);
  t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
  return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
}
let lyft = false, valt = false;
for (let i = 0; i < 40000; i++) {
  const u = slump();
  if (u < 0.025) {
    const v = slump();
    if (v < 0.25) h('peta');
    else if (v < 0.45) h('klapp');
    else if (v < 0.65) h('knuff');
    else if (v < 0.72) h('skaka');
    else if (v < 0.86) { if (!valt) { h(lyft ? 'ner' : 'lyft'); lyft = !lyft; } }
    else { if (!lyft) { h(valt ? 'upp' : 'valt'); valt = !valt; } }
  } else if (u < 0.0255) {
    forlopp.push('r'); lyft = false; valt = false;
  } else {
    const w = slump();
    const dt = w < 0.8 ? DT : w < 0.95 ? slump() * 0.2 : slump() * 0.2 * 30;   // vanligt, ojämnt, Lämna ifred
    forlopp.push('t ' + dt);
  }
}

// Händelser utifrån (B40), dygn och minne (B41).
function natt(x) { forlopp.push('n ' + x); }
function trygg(x) { forlopp.push('g ' + x); }

nytt('vantar');
vanta(1);
h('fraga'); vanta(60); h('svar');
vanta(20);

nytt('vantar-lange');
vanta(1);
h('fraga');
vanta(900, 1);

nytt('vantar-petad');
vanta(1);
h('fraga'); vanta(10); h('peta');
vanta(20);

nytt('sover-fraga');
vanta(180, 1);
vanta(2);
h('fraga');
vanta(60);

nytt('klart-bra');
vanta(1);
h('klart'); vanta(5); h('bra');
vanta(40);

nytt('illa');
vanta(1);
h('illa'); vanta(8); h('illa');
vanta(60);

nytt('natten');
natt(1);
vanta(60);
h('peta');
vanta(30);

nytt('vaknar-till');
vanta(180, 1);
vanta(2);
h('vakna');
vanta(120);

nytt('trygg-lyft');
trygg(1);
vanta(1);
h('lyft'); vanta(6); h('ner');
vanta(30);

nytt('trygg-klapp');
trygg(1);
vanta(1);
h('klapp');
vanta(10);

nytt('vanlig-klapp');
vanta(1);
h('klapp');
vanta(10);

nytt('skygg-petningar');
trygg(-1);
vanta(1);
for (let i = 0; i < 5; i++) { h('peta'); vanta(0.4); }
vanta(30);

// Slumpat, med alla händelser och med natt och trygghet som ändras.
nytt('slump-utifran');
lyft = false; valt = false;
for (let i = 0; i < 30000; i++) {
  const u = slump();
  if (u < 0.03) {
    const v = slump();
    if (v < 0.12) h('peta');
    else if (v < 0.24) h('klapp');
    else if (v < 0.34) h('knuff');
    else if (v < 0.38) h('skaka');
    else if (v < 0.46) { if (!valt) { h(lyft ? 'ner' : 'lyft'); lyft = !lyft; } }
    else if (v < 0.52) { if (!lyft) { h(valt ? 'upp' : 'valt'); valt = !valt; } }
    else if (v < 0.64) h('fraga');
    else if (v < 0.72) h('svar');
    else if (v < 0.80) h('klart');
    else if (v < 0.87) h('bra');
    else if (v < 0.94) h('illa');
    else h('vakna');
  } else if (u < 0.0305) {
    forlopp.push('r'); lyft = false; valt = false;
  } else if (u < 0.032) {
    natt(Math.round(slump() * 20) / 20);
  } else if (u < 0.0335) {
    trygg(Math.round((slump() * 2 - 1) * 20) / 20);
  } else {
    const w = slump();
    const dt = w < 0.8 ? DT : w < 0.95 ? slump() * 0.2 : slump() * 0.2 * 30;
    forlopp.push('t ' + dt);
  }
}

// ---------------------------------------------------------------- kör och jämför

fs.mkdirSync(arbete, { recursive: true });
const filIn = path.join(arbete, 'forlopp.txt');
fs.writeFileSync(filIn, forlopp.join('\n') + '\n');

const { modell, rader } = laddaModell();
const js = korJs(modell, forlopp);

function korCpp(bin) {
  return execFileSync(bin, [], { input: fs.readFileSync(filIn), maxBuffer: 1 << 30 }).toString('utf8').trimEnd().split(/\r?\n/);
}

const TAL = [1, 2, 3, 4, 5, 9, 11];        // pigg humor oro nyfiken talamod tid styrka
const DISKRET = [0, 6, 7, 8, 10, 12, 13, 14];  // typ sover lyft valt uttryck tårar svett väntar
const FALT = ['typ', 'pigg', 'humör', 'oro', 'nyfiken', 'tålamod', 'sover', 'lyft', 'valt', 'tid', 'uttryck',
  'styrka', 'tårar', 'svett', 'väntar'];

function delar(r) {
  const i = r.indexOf(' |');
  const huvud = i < 0 ? r : r.slice(0, i), svar = i < 0 ? '' : r.slice(i);
  const f = huvud.split(' ');
  return { f: f.slice(0, 15), namn: f.slice(15).join(' '), svar: svar };
}

function jamfor(namn, cpp) {
  if (cpp.length !== js.length) throw new Error(namn + ': ' + cpp.length + ' rader, skissen ' + js.length);
  let storst = 0, var_ = '', olika = 0, iRad = 0, iFoljd = 0, langstFoljd = 0;
  const exempel = [];
  for (let i = 0; i < js.length; i++) {
    if (js[i][0] === '#') { if (cpp[i] !== js[i]) throw new Error(namn + ': raderna går isär vid ' + i); continue; }
    const a = delar(js[i]), b = delar(cpp[i]);
    for (const k of TAL) {
      if (k === 11 && a.f[10] !== b.f[10]) continue;   // styrkan jämförs bara när samma uttryck är valt
      const d = Math.abs(Number(a.f[k]) - Number(b.f[k]));
      if (d > storst) { storst = d; var_ = FALT[k] + ' på rad ' + (i + 1); }
    }
    let lika = a.namn === b.namn && a.svar === b.svar;
    for (const k of DISKRET) if (a.f[k] !== b.f[k]) lika = false;
    if (!lika) {
      olika++;
      iFoljd = (iRad === i - 1) ? iFoljd + 1 : 1;
      iRad = i;
      langstFoljd = Math.max(langstFoljd, iFoljd);
      if (exempel.length < 3) exempel.push('  rad ' + (i + 1) + '\n    skissen ' + js[i] + '\n    C++     ' + cpp[i]);
    }
  }
  return { storst: storst, var_: var_, olika: olika, langstFoljd: langstFoljd, exempel: exempel };
}

let fel = 0;
const steg = forlopp.filter(function (r) { return r[0] !== '#'; }).length;
console.log('Modellblocket i skissen: ' + rader + ' rader. Förlopp: ' + prov.length + ', steg: ' + steg + '.');

const rd = jamfor('double', korCpp(binDouble));
console.log('C++ med double: största avvikelse ' + rd.storst.toExponential(2) + ' (' + rd.var_ + '), steg med annat val eller annan text: ' + rd.olika + '.');
if (rd.storst > 1e-9 || rd.olika > 0) { fel++; console.log('FEL: porten med double ska ge samma tal som skissen.'); rd.exempel.forEach(function (e) { console.log(e); }); }

const rf = jamfor('float', korCpp(binFloat));
console.log('C++ med float:  största avvikelse ' + rf.storst.toExponential(2) + ' (' + rf.var_ + '), steg med annat val eller annan text: ' + rf.olika + ' (längst ' + rf.langstFoljd + ' i rad).');
if (rf.storst > 1e-3 || rf.langstFoljd > 2) { fel++; console.log('FEL: float avviker mer än avrundning.'); rf.exempel.forEach(function (e) { console.log(e); }); }
else if (rf.olika > 0) console.log('  Det är trösklar som passeras en bild tidigare eller senare. Avrundning, inte fel i porten.');

// ---------------------------------------------------------------- det som väntas ur skissen

function forloppet(namn) {
  const i = prov.findIndex(function (p) { return p.namn === namn; });
  const slut = i + 1 < prov.length ? prov[i + 1].rad : forlopp.length;
  const ut = [];
  let t = 0;
  for (let r = prov[i].rad + 1; r < slut; r++) {
    if (forlopp[r][0] === 't') t += Number(forlopp[r].slice(2));
    const d = delar(js[r]);
    ut.push({ t: t, in: forlopp[r], uttryck: d.f[10], styrka: Number(d.f[11]), visat: d.namn, tarar: d.f[12] === '1',
      oro: Number(d.f[3]), lyft: d.f[7] === '1', vantar: d.f[14] === '1', sover: d.f[6] === '1' });
  }
  return ut;
}
function forst(steg, villkor, fran) { for (let i = fran || 0; i < steg.length; i++) if (villkor(steg[i])) return i; return -1; }
function sek(x) { return x.toFixed(1).replace('.', ',') + ' s'; }
function kolla(text, ok) { console.log((ok ? 'ok   ' : 'FEL  ') + text); if (!ok) fel++; }

console.log('');
console.log('Väntat ur skissen:');
let s = forloppet('ifred');
let i1 = forst(s, function (x) { return x.uttryck === 'trott'; }), i2 = forst(s, function (x) { return x.uttryck === 'sover'; });
kolla('Lämnad ifred: trött efter ' + sek(s[i1].t) + ' (cirka 85 s), sover efter ' + sek(s[i2].t) + ' (168 s).',
  Math.abs(s[i1].t - 85) < 1.5 && Math.abs(s[i2].t - 168) < 0.5);

s = forloppet('petningar');
let efter = [];
s.forEach(function (x, i) { if (x.in === 'h peta') efter.push(s[i + 1].visat); });
kolla('Fem petningar: ' + efter.join(', ') + '. Den fjärde ger Skeptisk.', efter[3] === 'Skeptisk' && efter.slice(0, 3).indexOf('Skeptisk') < 0);

s = forloppet('knuffar');
efter = [];
s.forEach(function (x, i) { if (x.in === 'h knuff') efter.push(s[i + 1].visat); });
kolla('Fyra knuffar: ' + efter.join(', ') + '. Den fjärde ger Gråter.', efter[3] === 'Gråter' && efter.slice(0, 3).indexOf('Gråter') < 0);

s = forloppet('skakning');
const t0 = s[forst(s, function (x) { return x.in === 'h skaka'; })].t;
const iS = forst(s, function (x) { return x.visat === 'Svettas'; });
const iG = forst(s, function (x) { return x.visat === 'Gråter'; }, iS);
const iL = forst(s, function (x) { return x.visat === 'Ledsen'; }, iG);
const iV = forst(s, function (x) { return x.visat === 'Vaken'; }, iL);
kolla('Skakning: Svettas, Gråter efter ' + sek(s[iG].t - t0) + ' (5,6), Ledsen efter ' + sek(s[iL].t - t0) +
  ' (18), Vaken efter ' + sek(s[iV].t - t0) + ' (43).',
  iS >= 0 && Math.abs(s[iG].t - t0 - 5.6) < 0.3 && Math.abs(s[iL].t - t0 - 18) < 1 && Math.abs(s[iV].t - t0 - 43) < 1.5);

s = forloppet('lyft-valt');
const tU = s[forst(s, function (x) { return x.in === 'h upp'; })].t;
const iGU = forst(s, function (x) { return x.t > tU && x.visat === 'Gråter'; });
const sen = s[forst(s, function (x) { return x.t >= tU + 15; })];
kolla('Vält mitt i ett lyft: lyftet slutar vid vältet, Gråter efter ' + (iGU < 0 ? 'aldrig' : sek(s[iGU].t - tU)) +
  ' från res upp, oron ' + sen.oro.toFixed(2).replace('.', ',') + ' efter 15 s (under 0,3).',
  !s.some(function (x) { return x.t > tU && x.lyft; }) && iGU >= 0 && s[iGU].t - tU < 1 &&
  !s.some(function (x) { return x.t > tU && x.t < s[iGU].t && x.visat === 'Svettas'; }) && sen.oro < 0.3);

// Händelser utifrån, dygn och minne (B40, B41).
console.log('');
console.log('Väntat av händelserna utifrån, dygnet och minnet:');
function efterHandelse(st, namn, nr) { let n = 0; for (let i = 0; i < st.length; i++) if (st[i].in === 'h ' + namn && n++ === (nr || 0)) return i; return -1; }
s = forloppet('vantar');
let a = efterHandelse(s, 'fraga'), b = efterHandelse(s, 'svar');
let helaTiden = true;
for (let i = a + 30; i < b; i++) if (s[i].visat !== 'Nyfiken' || !s[i].vantar || s[i].sover) helaTiden = false;
kolla('Någon väntar: Lo är nyfiken och väntar i hela minuten tills svaret kommer, sedan ' + s[s.length - 1].visat + '.',
  helaTiden && !s[b].vantar && s[s.length - 1].visat === 'Vaken');

s = forloppet('vantar-lange');
a = efterHandelse(s, 'fraga');
let slutar = forst(s, function (x) { return !x.vantar; }, a + 1), somnar = forst(s, function (x) { return x.sover; }, a + 1);
kolla('Ingen svarar: Lo väntar i ' + sek(s[slutar].t - s[a].t) + ' (600) utan att somna, och sover ' + sek(s[somnar].t - s[slutar].t) + ' senare.',
  Math.abs(s[slutar].t - s[a].t - 600) < 1.5 && somnar > slutar && Math.abs(s[somnar].t - s[slutar].t - 168) < 2);

s = forloppet('vantar-petad');
b = efterHandelse(s, 'peta');
kolla('En petning räknas som svar: Lo väntar inte längre.', s[b - 1].vantar && !s[b].vantar);

s = forloppet('sover-fraga');
a = efterHandelse(s, 'fraga');
kolla('Någon väntar medan Lo sover: Lo vaknar och är vaken en minut senare (' + s[s.length - 1].visat + ').',
  s[a - 1].sover && !s[a].sover && !s[s.length - 1].sover && s[s.length - 1].visat === 'Nyfiken');

s = forloppet('klart-bra');
a = efterHandelse(s, 'klart'); b = efterHandelse(s, 'bra');
kolla('Klart ger ' + s[a + 1].visat + ', gick bra ger ' + s[b + 1].visat + ' ' + Math.round(s[b + 1].styrka * 100) + ' %.',
  s[a + 1].visat === 'Vaken' && s[b + 1].visat === 'Glad' && s[b + 1].styrka > 0.4);

s = forloppet('illa');
a = efterHandelse(s, 'illa', 0); b = efterHandelse(s, 'illa', 1);
kolla('Gick fel: ' + s[a + 1].visat + '. En gång till åtta sekunder senare: ' + s[b + 1].visat + '.',
  s[a + 1].visat === 'Ledsen' && s[b + 1].visat === 'Gråter' && s[b + 1].tarar);

s = forloppet('natten');
somnar = forst(s, function (x) { return x.sover; });
b = efterHandelse(s, 'peta');
let somnarOm = forst(s, function (x) { return x.sover; }, b + 1);
kolla('Mitt i natten: sover efter ' + sek(s[somnar].t) + ' (42, mot 168 på dagen), och somnar om ' + sek(s[somnarOm].t - s[b].t) + ' efter en petning (15,6).',
  Math.abs(s[somnar].t - 42) < 0.5 && Math.abs(s[somnarOm].t - s[b].t - 15.6) < 0.5);

s = forloppet('vaknar-till');
a = efterHandelse(s, 'vakna');
somnarOm = forst(s, function (x) { return x.sover; }, a + 1);
kolla('Vaknar till av sig själv: vaken i ' + sek(s[somnarOm].t - s[a].t) + ' (84) och somnar sedan om.',
  s[a - 1].sover && !s[a].sover && Math.abs(s[somnarOm].t - s[a].t - 84) < 1);

function visade(namn) { const u = {}; forloppet(namn).forEach(function (x) { u[x.visat] = true; }); return u; }
kolla('Lyft: en trygg Lo blir orolig men svettas inte. Utan trygghet kommer svetten.',
  visade('trygg-lyft').Orolig === true && !visade('trygg-lyft').Svettas && visade('lyft').Svettas === true);
kolla('En klapp gör en trygg Lo glad. Utan trygghet räcker inte en klapp.',
  visade('trygg-klapp').Glad === true && !visade('vanlig-klapp').Glad);
s = forloppet('skygg-petningar');
efter = [];
s.forEach(function (x, i) { if (x.in === 'h peta') efter.push(s[i + 1].visat); });
kolla('Fem petningar på en skygg Lo: ' + efter.join(', ') + '. Redan den tredje ger Skeptisk.',
  efter[2] === 'Skeptisk' && efter.slice(0, 2).indexOf('Skeptisk') < 0);

function foljd(namn) {
  const st = forloppet(namn), ut = [];
  st.forEach(function (x) { if (x.in[0] === 'h') ut.push(x.in.slice(2)); else if (ut[ut.length - 1] !== x.visat) ut.push(x.visat); });
  return ut.join(' > ');
}
console.log('');
console.log('Förloppen, valt uttryck i ordning (händelser med liten bokstav):');
prov.forEach(function (p) { if (p.namn.indexOf('slump') !== 0) console.log('  ' + p.namn + ': ' + foljd(p.namn)); });

console.log('');
console.log(fel === 0 ? 'Alla prov gick igenom.' : fel + ' prov gick inte igenom.');
process.exit(fel === 0 ? 0 : 1);
