// Checks every time on a 12-hour dial against the face rules. Run: node sim/test-face.js
// The rules live in face.html (<script id="rules">), so the page and this test share one copy.
const html = require('fs').readFileSync(require('path').join(__dirname, 'face.html'), 'utf8');
const faceFrame = new Function(html.match(/<script id="rules">([\s\S]*?)<\/script>/)[1] + '\nreturn faceFrame;')();

const wrap = i => ((i % 12) + 12) % 12;
let bad = 0, ccw = 0, touching = 0, onTwelve = [];
const fail = (t, msg, f) => { bad++; if (bad <= 10) console.log('FAIL', t, msg, show(f)); };
const show = f => f.map(c => ({ orange: 'O', purple: 'P', blue: 'b' }[c] || '.')).join(' ');

for (let h = 0; h < 12; h++) for (let m = 0; m < 60; m++) {
  const t = `${h || 12}:${String(m).padStart(2, '0')}`, f = faceFrame(h, m);
  const count = c => f.filter(x => x === c).length;
  const minLed = Math.floor(m / 5), extra = m % 5;

  if (f[h] !== 'orange' || count('orange') !== 1) fail(t, 'hour LED wrong', f);
  if (minLed === h ? count('purple') !== 0 : f[minLed] !== 'purple' || count('purple') !== 1)
    fail(t, 'purple wrong', f);
  if (count('blue') !== extra) fail(t, `want ${extra} blue`, f);
  if (!extra) continue;

  // blue = one run starting 2 LEDs from purple, with empty LEDs on both ends of the run
  const side = dir => [...Array(extra)].every((_, k) => f[wrap(minLed + dir * (k + 2))] === 'blue');
  const dir = side(1) ? 1 : side(-1) ? -1 : 0;
  if (!dir) { fail(t, 'blue not one run with a gap after purple', f); continue; }
  if (f[wrap(minLed + dir)] !== null) fail(t, 'no gap between purple and blue', f);
  const hourOpposite = extra === 4 && wrap(h - minLed) === 6;      // needs 13 LEDs: allowed to touch
  if (f[wrap(minLed + dir * (extra + 2))] !== null) {
    if (hourOpposite && dir === 1) touching++; else fail(t, 'no gap between blue and hour', f);
  }
  if (dir < 0) ccw++;
  if (f[0] === 'blue') onTwelve.push(t);
}
console.log(bad ? `${bad} failures` : 'all 720 times OK',
  `| counter-clockwise ${ccw} | blue touches orange (unavoidable) ${touching} | blue on 12 ${onTwelve.length}`);
for (const [h, m] of [[9, 17], [4, 17], [5, 17], [9, 47], [12, 3], [2, 13], [10, 52]])
  console.log(`${h}:${String(m).padStart(2, '0')}`.padEnd(6), show(faceFrame(h, m)));
if (onTwelve.length) console.log('blue on 12 (no other side fits):', onTwelve.slice(0, 12).join(' '), onTwelve.length > 12 ? '...' : '');
