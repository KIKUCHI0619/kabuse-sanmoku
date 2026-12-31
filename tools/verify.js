// Lv.5・Lv.99の検証。CPUの手に対して相手の合法手を全部試し、CPUが必ず勝つかを調べる。
// 使い方: node tools/verify.js 先手の勝ち数 後手の勝ち数 CPUの手番(0=先手 1=後手) [勝ち発見後に★勝ちを探すミリ秒] [6=Lv.99]
// 例: node tools/verify.js 0 1 0 20000
// ルール判定は index.html のエンジンとは別に書いてある。
const fs = require('fs'), path = require('path');
const html = fs.readFileSync(path.join(__dirname, '../index.html'), 'utf8');
const src = html.slice(html.indexOf('function engine(){'), html.indexOf('\nlet wk=null'));
const think = new Function(src + ';return engine()')();

const [wa = 0, wb = 0, cpu = 0, extra = 20000, level = 5] = process.argv.slice(2).map(Number);
const caps = w => w === 1 ? [2, 1, 2] : w === 2 ? [2, 2, 1] : [2, 2, 2];
const cap = [...caps(wa), ...caps(wb)], LIMIT = 100000;
const LINES = [[0,1,2],[3,4,5],[6,7,8],[0,3,6],[1,4,7],[2,5,8],[0,4,8],[2,4,6]];
const top = a => a.length ? a[a.length - 1] : -1, own = c => c < 3 ? 0 : 1;
const can = (a, c) => !a.length || (own(top(a)) !== own(c) && top(a) % 3 < c % 3);
const lines = (b, p) => LINES.filter(l => l.every(i => b[i].length && own(top(b[i])) === p));
const result = (b, p) => lines(b, 1 - p).length ? 1 - p : lines(b, p).length ? p : -1;
const starWin = (b, k) => !!k && k.at >= 0 && top(b[k.at]) === k.p * 3 && lines(b, k.p).some(l => l.includes(k.at));

function moves(b, p, k) {
  const r = [], all = b.flat(), star = k && k.p === p;
  for (let z = 0; z < 3; z++) {
    let left = cap[p * 3 + z] - all.filter(c => c === p * 3 + z).length;
    const kinds = [];
    if (z === 0 && star && k.at < 0) { kinds.push(true); left--; }
    if (left > 0) kinds.push(false);
    for (const mk of kinds) for (let to = 0; to < 9; to++) if (can(b[to], p * 3 + z)) r.push({ z, to, mk });
  }
  b.forEach((a, from) => {
    if (a.length && own(top(a)) === p) for (let to = 0; to < 9; to++) if (to !== from && can(b[to], top(a))) r.push({ from, to });
  });
  return r;
}
function apply(b, p, m, k) {
  const small = m.from !== undefined && top(b[m.from]) % 3 === 0;
  const mark = k && k.p === p && (m.mk || (small && m.from === k.at)) ? { p, at: m.to } : k;
  const n = b.map(a => a.slice());
  n[m.to].push(m.from === undefined ? p * 3 + m.z : n[m.from].pop());
  return [n, mark];
}
const rot = i => i % 3 * 3 + 2 - (i / 3 | 0), flip = i => (i / 3 | 0) * 3 + 2 - i % 3, SYM = [];
for (const f of [0, 1]) { let a = [...Array(9).keys()]; if (f) a = a.map(flip); for (let r = 0; r < 4; r++) { SYM.push(a); a = a.map(rot); } }
const canon = (b, k) => { const s = b.map((a, i) => a.join('') + (k && k.at === i ? '*' : '')); return SYM.map(y => y.map(i => s[i]).join()).sort()[0]; };
// 2=★勝ち確定 1=勝ち確定 0=勝ちが読めていない
const rank = v => v > 19000 ? 2 : v > 9000 ? 1 : 0;

// Lv.99は index.html の plan をそのまま使い、★勝ちだけを合格とする(ほかの勝ち負けの価値が通常と違うため)
const planSrc = html.slice(html.indexOf('const plan='), html.indexOf('\nfunction strongest'));
const me = cpu ? wb : wa, you = cpu ? wa : wb;
const pay = level === 6 ? new Function('ui', planSrc + ';return plan')({ star: true })(me, you) : [];
// 0勝1敗のLv.99は、★勝ちのほか「普通に負けて0勝2敗になる」のも優勝確定なので合格とする
const lossOk = level === 6 && me === 0 && you === 1, target = level === 6 && !lossOk ? 2 : 1;
const seen = new Set(), queue = [], count = { starWins: 0, wins: 0, failures: 0 }, t0 = Date.now();
let first = null;
const add = (b, k, need) => { const key = canon(b, k); if (!seen.has(key)) { seen.add(key); queue.push([b, k, need]); } };
const settle = (b, k, r) => { if (r !== cpu) lossOk ? count.wins++ : count.failures++; else if (lossOk && !(starWin(b, k) && k.p === cpu)) count.failures++; else if (starWin(b, k) && k.p === cpu) count.starWins++; else count.wins++; };
const replies = (b, k, need) => {
  for (const m of moves(b, 1 - cpu, k)) { const [n, kk] = apply(b, 1 - cpu, m, k), r = result(n, 1 - cpu); if (r >= 0) settle(n, kk, r); else add(n, kk, need); }
};
const empty = Array.from({ length: 9 }, () => []), mark = wa === wb ? null : { p: wa < wb ? 0 : 1, at: -1 };
if (cpu === 0) add(empty, mark, target); else replies(empty, mark, target);
while (queue.length && Date.now() - t0 < LIMIT) {
  const [b, k, need] = queue.pop(), o = think(b, cpu, cap, 60000, [], k, 40, extra, ...pay), g = rank(o.v);
  first = first === null ? g : first;
  const m = moves(b, cpu, k).find(m => m.z === o.move.z && m.from === o.move.from && m.to === o.move.to && !!m.mk === !!o.move.mk);
  if (g < need || !m) { count.failures++; continue; }
  const [n, kk] = apply(b, cpu, m, k), r = result(n, cpu);
  if (r >= 0) settle(n, kk, r); else replies(n, kk, g);
}
console.log({ 先手の勝ち数: wa, 後手の勝ち数: wb, Lv: level, CPU: cpu ? '後手' : '先手', 最初の読み: ['未確定', '勝ち確定', '★勝ち確定'][first], 局面数: seen.size, 未調査: queue.length, ...count, 秒: (Date.now() - t0) / 1000 });
process.exitCode = count.failures || queue.length ? 1 : 0;
