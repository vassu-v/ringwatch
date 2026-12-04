// Checks every time on a 12-hour dial against the face rules. Run: node sim/test-face.js
// The rules live in face.html (<script id="rules">), so the page and this test share one copy.
const html = require('fs').readFileSync(require('path').join(__dirname, 'face.html'), 'utf8');
const faceFrame = new Function(html.match(/<script id="rules">([\s\S]*?)<\/script>/)[1] + '\nreturn faceFrame;')();
let bad = 0, ccw = 0;
const fail = (t, msg) => { bad++; if (bad <= 10) console.log('FAIL', t, msg); };

for (let h = 0; h < 12; h++) for (let m = 0; m < 60; m++) {
  const t = `${h || 12}:${String(m).padStart(2, '0')}`, f = faceFrame(h, m);
  const count = c => f.filter(x => x === c).length;
  const minLed = Math.floor(m / 5), extra = m % 5;

  if (f[h] !== 'orange' || count('orange') !== 1) fail(t, 'hour LED wrong');
  if (minLed === h ? count('purple') !== 0 : f[minLed] !== 'purple' || count('purple') !== 1)
    fail(t, 'purple wrong');
  if (count('blue') !== extra) fail(t, `want ${extra} blue, got ${count('blue')}`);

  // blue must be one unbroken run right next to purple
  const cw  = [...Array(extra)].every((_, k) => f[(minLed + k + 1) % 12] === 'blue');
  const ccwOk = [...Array(extra)].every((_, k) => f[(minLed - k - 1 + 12) % 12] === 'blue');
  if (extra && !cw && !ccwOk) fail(t, 'blue not next to purple');
  if (extra && !cw) ccw++;
}
console.log(bad ? `${bad} failures` : 'all 720 times OK', `| blue went counter-clockwise at ${ccw} times`);
for (const [h, m] of [[9, 17], [9, 47], [4, 17], [12, 3], [2, 13]])
  console.log(`${h}:${String(m).padStart(2, '0')}`.padEnd(6),
    faceFrame(h, m).map(c => ({ orange: 'O', purple: 'P', blue: 'b' }[c] || '.')).join(' '));
