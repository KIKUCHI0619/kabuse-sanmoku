// Lv.99 の手順(book/lv6.bin)の検査。0対0から相手の全応手をたどり、CPUが先に1勝して不利になる局面が無いことを確かめる。
// 手順に無い局面は「9手以内に決着」のはずなので、抜き取りで探索に解かせる。 node tools/verify-book.js [抜き取り数]
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..');
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8'), cut = (a, b) => html.slice(html.indexOf(a), html.indexOf(b));
const think = new Function(cut('function engine(){', '\nlet wk=null') + ';return engine()')();
const book = new Function(cut('function makeBook(', '\nlet book=null') + ';return makeBook')()(new Uint8Array(fs.readFileSync(path.join(root, 'book/lv6.bin'))).buffer);
const N = +(process.argv[2] || 600), P3 = [1, 3, 9], LN = [7, 56, 448, 73, 146, 292, 273, 84];
const TOP = [...Array(27)].map((_, x) => { let t = -1; for (let z = 0; z < 3; z++) { const o = (x / P3[z] | 0) % 3; if (o) t = (o - 1) * 3 + z; } return t; });
const mask = (s, p) => { let m = 0; for (let i = 0; i < 9; i++) if (TOP[s[i]] >= 0 && (TOP[s[i]] / 3 | 0) === p) m |= 1 << i; return m; };
const has = m => LN.some(l => (m & l) === l);
const winner = (s, mover) => has(mask(s, 1 - mover)) ? 1 - mover : has(mask(s, mover)) ? mover : -1;
const can = (c, p, z) => TOP[c] < 0 || ((TOP[c] / 3 | 0) !== p && TOP[c] % 3 < z);
const used = (s, p, z) => { let n = 0; for (const c of s) if ((c / P3[z] | 0) % 3 === p + 1) n++; return n; };
function put(s, p, m) { const n = s.slice(); let z = m.z; if (m.from !== undefined) { z = TOP[s[m.from]] % 3; n[m.from] -= (p + 1) * P3[z]; } n[m.to] += (p + 1) * P3[z]; return n; }
function legal(s, p, m) { const z = m.from === undefined ? m.z : (TOP[s[m.from]] / 3 | 0) === p && TOP[s[m.from]] >= 0 ? TOP[s[m.from]] % 3 : -1; return z >= 0 && m.from !== m.to && can(s[m.to], p, z) && (m.from !== undefined || used(s, p, z) < 2); }
// CPU=0側 相手=1側
const seen = new Set(), out = new Set(), sample = [], queue = [], bad = { 不正な手: 0, CPUが先に1勝: 0 }, t0 = Date.now(); let gifts = 0;
function add(s) { const { id, m } = book.find(s); if (m) { if (!seen.has(id)) { seen.add(id); queue.push([s, m]); } } else if (!out.has(id)) { out.add(id); if (sample.length < N) sample.push(s); else { const r = Math.random() * out.size | 0; if (r < N) sample[r] = s; } } }
function replies(s) {
  const go = m => { const n = put(s, 1, m), w = winner(n, 1); if (w === 1) gifts++; else if (w === 0) bad.CPUが先に1勝++; else add(n); };
  for (let z = 0; z < 3; z++) if (used(s, 1, z) < 2) for (let to = 0; to < 9; to++) if (can(s[to], 1, z)) go({ z, to });
  for (let from = 0; from < 9; from++) if (TOP[s[from]] > 2) for (let to = 0; to < 9; to++) if (to !== from && can(s[to], 1, TOP[s[from]] % 3)) go({ from, to });
}
const e = Array(9).fill(0); add(e); replies(e);
while (queue.length) { const [s, m] = queue.pop(); if (!legal(s, 0, m)) { bad.不正な手++; continue; } const n = put(s, 0, m), w = winner(n, 0); if (w === 0) bad.CPUが先に1勝++; else if (w === 1) gifts++; else replies(n); }
console.log({ 手順の局面: book.size, たどった局面: seen.size, 相手が先に1勝して終わる枝: gifts, 手順の外: out.size, ...bad, 秒: (Date.now() - t0) / 1000 });
let ok = 0, slow = 0; const W = 20000, X = 10000;
for (const s of sample) { const b = s.map(x => [0, 1, 2].filter(z => (x / P3[z] | 0) % 3).map(z => ((x / P3[z] | 0) % 3 - 1) * 3 + z)), t = Date.now(), o = think(b, 0, [2, 2, 2, 2, 2, 2], 6000, [], null, 40, 0, [W, -X, X, -W], -1); if (o.v >= X - 9) ok++; slow = Math.max(slow, Date.now() - t); }
console.log(`抜き取り ${sample.length}局面: 9手以内の決着を確認 ${ok} / 最長 ${slow}ms`);
process.exitCode = bad.不正な手 || bad.CPUが先に1勝 || ok < sample.length ? 1 : 0;
