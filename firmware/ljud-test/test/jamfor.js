// Jämför sidans räknesätt med C++-koden, prov för prov.
//
// Plockar ut MOTOR-blocket ur docs/laten-skiss.html, kör det i node och jämför
// med råfilerna som prov.cpp har skrivit. Kontrollerar också tabellens regler.
//
// Användning: node jamfor.js <laten-skiss.html> <utmapp>

'use strict';
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const [html, ut] = process.argv.slice(2);
if (!html || !ut) {
  console.error('Användning: node jamfor.js <laten-skiss.html> <utmapp>');
  process.exit(2);
}

const text = fs.readFileSync(html, 'utf8');
const m = text.match(/\/\/ MOTOR-START[\s\S]*?\/\/ MOTOR-SLUT/);
if (!m) {
  console.error('FEL: hittar inte MOTOR-START och MOTOR-SLUT i sidan.');
  process.exit(1);
}
if (/createOscillator|OscillatorNode/.test(m[0])) {
  console.error('FEL: motorn använder webbläsarens oscillatorer.');
  process.exit(1);
}
const lada = {};
vm.runInNewContext(m[0] + '\nthis.motor = { FS, MAX_MS, LATEN, KLANGER, langd, rendera };', lada);
const { FS, MAX_MS, LATEN, KLANGER, langd, rendera } = lada.motor;

let fel = 0, kontroller = 0;
function kolla(ok, vad) {
  kontroller++;
  if (!ok) { fel++; console.log('FEL: ' + vad); }
}

// Tabellens regler.
kolla(FS === 44100, 'samplingstakten är inte 44100');
LATEN.forEach((l, i) => {
  const d = l.delar;
  kolla(d.length >= 1 && d.length <= 3, l.id + ': 1 till 3 delar');
  kolla(d[0].in > 0, l.id + ': första delen saknar ansats');
  kolla(d[d.length - 1].ut > 0, l.id + ': sista delen saknar avklingning');
  kolla(langd(i) <= FS * MAX_MS / 1000, l.id + ': längre än ' + MAX_MS + ' ms');
  d.forEach((x, j) => {
    kolla(x.f0 >= 300 && x.f0 <= 2000 && x.f1 >= 300 && x.f1 <= 2000, l.id + ': tonhöjd utanför 300 till 2000 Hz');
    kolla(x.in + x.ut <= x.ms, l.id + ': ansats och avklingning längre än delen');
    kolla(x.styrka > 0 && x.styrka <= 100 && x.brus >= 0 && x.brus <= 100, l.id + ': styrka eller brus utanför 0 till 100');
    kolla(['rak', 'mjuk', 'snabb'].includes(x.kurva), l.id + ': okänd kurva');
    if (j > 0 && x.in === 0) {   // legato: inget hopp i styrka eller tonhöjd
      const f = d[j - 1];
      kolla(f.ut === 0 && f.styrka === x.styrka && f.f1 === x.f0, l.id + ': legato utan jämn övergång');
    }
  });
});
KLANGER.forEach(k => {
  kolla(k.ton.reduce((a, b) => a + b, 0) <= 100, k.id + ': övertonerna summerar till mer än 100');
  kolla(Number.isInteger(k.fmKvot) && k.fmKvot >= 1, k.id + ': fmKvot ska vara ett heltal');
});

// Prov för prov.
const STYRKOR = [100, 40, 15];
let jamforda = 0, storst = 0;
LATEN.forEach((l, i) => {
  KLANGER.forEach((k, j) => {
    STYRKOR.forEach(st => {
      const fil = path.join(ut, 'cpp', l.id + '-' + k.id + '-' + st + '.raw');
      if (!fs.existsSync(fil)) { kolla(false, 'saknar ' + fil + '. Kör prov först'); return; }
      const b = fs.readFileSync(fil);
      const cpp = new Int16Array(b.buffer, b.byteOffset, b.length / 2);
      const js = rendera(i, j, st);
      kolla(cpp.length === js.length, l.id + '-' + k.id + '-' + st + ': olika längd ' + cpp.length + ' mot ' + js.length);
      let skillnad = 0, olika = 0;
      for (let n = 0; n < Math.min(cpp.length, js.length); n++) {
        const s = Math.abs(cpp[n] - js[n]);
        if (s > 0) olika++;
        if (s > skillnad) skillnad = s;
      }
      jamforda += js.length;
      storst = Math.max(storst, skillnad);
      kolla(skillnad === 0, l.id + '-' + k.id + '-' + st + ': ' + olika + ' prov skiljer, som mest ' + skillnad);
      kolla(js[0] === 0 && js[js.length - 1] === 0, l.id + '-' + k.id + '-' + st + ': börjar eller slutar inte i noll i sidan');
    });
  });
});

console.log('Sidan mot C++: ' + jamforda + ' prov jämförda, största skillnad ' + storst + '.');
console.log('Sidan: ' + kontroller + ' kontroller, ' + fel + ' fel.');
process.exit(fel === 0 ? 0 : 1);
