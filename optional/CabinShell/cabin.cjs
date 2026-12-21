// Local-only procedural OBJ8 patch, FlyJSim B721 V3.31 XP12. Node 20+, no packages.
// Only computed geometry and local file checks are implemented here. Never publish generated OBJs.
'use strict';
const fs = require('node:fs'),
  path = require('node:path'),
  crypto = require('node:crypto'),
  assert = require('node:assert/strict');
const [op, aircraft, storage] = process.argv.slice(2);
if (!['build', 'install', 'restore', 'check'].includes(op) || !aircraft || !storage)
  throw Error('node cabin.cjs build|install|restore|check <B721 aircraft folder> <private backup folder>');
const live = path.resolve(aircraft, 'objects'),
  base = path.resolve(storage),
  original = path.join(base, 'original'),
  output = path.join(base, 'built');
const names = ['FuseA100', 'FuseB100', 'FuseC100', 'ExtGlassWings', '_Extra'];
const allowed = [
  [
    '31158749ADD314F2A2A558DA6D78F2C80F1ECC79F38F28217078A9D3EBB14D86',
    '348CFCC74BD3CF638BB2D87B5561515EB7D23D84DECA608A7BA5D67122E883D4',
  ],
  ['06227101EBFFBD9E125D1E4425FA053325A25D2075740D3A600A6CF633DFBAB2'],
  ['1F228E4550AC0B6E3E1755EFB8CC6A6124B8CCE0EB20B3AAB883B068494CF47E'],
  ['4032C168A90D6E421C5CFBA73C29B00A9672E933DB613D0F487F29335AF410D4'],
  ['B58612E4B3BC4606510656F25CDFA4F2E7D4AAFBE292D4745686A2CE0959999B'],
];
const hash = (file) =>
  crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex').toUpperCase();
const file = (dir, k) => path.join(dir, names[k] + '.obj'),
  hashes = (dir) => names.map((_, k) => hash(file(dir, k)));
const known = (h) => h.every((s, k) => allowed[k].includes(s));
const baseline = () =>
  assert.equal(
    hash(path.resolve(aircraft, '727-100.acf')),
    'E97CCD121706EC92046476ECB0FF692BBE7A4E24E47C95220FAD98EBD83A3701',
  );
baseline();
assert(
  !base.toLowerCase().startsWith(path.resolve(aircraft).toLowerCase() + path.sep),
  'Choose a backup outside Aircraft',
);
const manifest = path.join(base, 'manifest.json');
const old = fs.existsSync(manifest) ? JSON.parse(fs.readFileSync(manifest)) : null;
const current = hashes(live);
if (!old) {
  assert(['install', 'build'].includes(op) && known(current), 'Unsupported files or missing backup');
  fs.mkdirSync(original, { recursive: true });
  names.forEach((_, k) => {
    let dst = file(original, k);
    if (!fs.existsSync(dst)) fs.copyFileSync(file(live, k), dst, fs.constants.COPYFILE_EXCL);
  });
  assert.deepEqual(hashes(original), current);
}
const before = hashes(original);
assert(known(before));
if (old) assert.deepEqual(before, old.before);
assert(
  current.every((h, k) => h === before[k] || h === old?.after[k]),
  'An object changed externally. Aborting without writes.',
);
function replaceSet(src, expected) {
  const saved = names.map((_, k) => fs.readFileSync(file(live, k)));
  const stage = names.map((_, k) => file(live, k) + '.b721tmp-' + process.pid);
  assert.deepEqual(hashes(live), current);
  let done = 0;
  try {
    for (const [k, p] of stage.entries()) {
      fs.copyFileSync(file(src, k), p, fs.constants.COPYFILE_EXCL);
      assert.equal(hash(p), expected[k]);
    }
    for (const [k, p] of stage.entries()) {
      fs.renameSync(p, file(live, k));
      done++;
    }
    assert.deepEqual(hashes(live), expected);
    baseline();
  } catch (e) {
    for (let i = 0; i < done; i++) fs.writeFileSync(file(live, i), saved[i]);
    throw e;
  } finally {
    for (const p of stage) if (fs.existsSync(p)) fs.unlinkSync(p);
  }
}
if (op === 'restore') {
  replaceSet(original, before);
  console.log('Restored all five verified original objects.');
  process.exit(0);
}
if (op === 'check') {
  console.log(
    JSON.stringify({
      installed: current.every((h, k) => h === old.after[k]),
      original: current.every((h, k) => h === before[k]),
      audit: old.audit,
    }),
  );
  process.exit(0);
}
if (op === 'build') assert.deepEqual(current, before, 'Restore before building a different version');
fs.mkdirSync(output, { recursive: true });
function parse(dir, k) {
  const l = fs.readFileSync(file(dir, k), 'utf8').split(/\r?\n/),
    v = [],
    idx = [];
  for (const line of l) {
    if (/^VT\s/.test(line)) v.push(line.trim().split(/\s+/).slice(1).map(Number));
    if (/^IDX(10)?\s/.test(line)) idx.push(...line.trim().split(/\s+/).slice(1).map(Number));
  }
  const counts = l
    .find((x) => x.startsWith('POINT_COUNTS'))
    .trim()
    .split(/\s+/)
    .slice(1)
    .map(Number);
  assert.deepEqual(counts, [v.length, 0, 0, idx.length]);
  assert(v.length < 65536 && idx.every((i) => Number.isInteger(i) && v[i]));
  const draws = l
    .filter((t) => /^\s*TRIS\s/.test(t))
    .map((t) => t.trim().split(/\s+/).slice(1, 3).map(Number));
  for (const [off, n] of draws) assert(off >= 0 && off + n <= idx.length && n % 3 === 0);
  const len = draws.find((p) => !p[0])[1];
  return { l, v, idx, len, draws };
}
const models = names.map((_, k) => parse(original, k));
function skin(models) {
  const bins = new Map();
  for (let k = 0; k < 3; k++) {
    let { v, idx, len } = models[k];
    for (let j = 0; j < len; j += 3) {
      let pts = idx.slice(j, j + 3).map((i) => v[i]),
        side = Math.sign(pts[0][0]);
      if (!pts.every((p) => p[0] * side > 1 && p[3] * side > 0.4)) continue;
      let [p, q, r] = pts,
        a = q[1] - p[1],
        b = q[2] - p[2],
        c = r[1] - p[1],
        d = r[2] - p[2],
        det = a * d - c * b;
      if (Math.abs(det) < 1e-10) continue;
      function sample(y, z) {
        let u = ((y - p[1]) * d - (z - p[2]) * c) / det,
          t = (a * (z - p[2]) - b * (y - p[1])) / det;
        if (u >= -1e-6 && t >= -1e-6 && u + t <= 1.000001)
          return p.map((n, i) => n * (1 - u - t) + q[i] * u + r[i] * t);
      }
      for (
        let i = Math.floor(Math.min(...pts.map((t) => t[2])) * 10);
        i <= Math.floor(Math.max(...pts.map((t) => t[2])) * 10);
        i++
      ) {
        let key = side + '_' + i;
        if (!bins.has(key)) bins.set(key, []);
        bins.get(key).push({ k, sample });
      }
    }
  }
  return (side, y, z) => {
    let best;
    for (let e of bins.get(side + '_' + Math.floor(z * 10)) || []) {
      let v = e.sample(y, z);
      if (v && (!best || Math.abs(v[0]) > Math.abs(best.v[0]))) best = { v, k: e.k };
    }
    return best;
  };
}
// Derive centers from the installed stock DXT1 light masks, not a bilateral seat pitch.
function dxtRed(p) {
  const b = fs.readFileSync(p),
    width = b.readUInt32LE(16),
    height = b.readUInt32LE(12);
  assert.equal(b.toString('ascii', 84, 88), 'DXT1');
  return (u, v) => {
    let x = Math.floor(u * width) & (width - 1),
      y = Math.floor((1 - v) * height) & (height - 1);
    let o = 128 + 8 * ((y >> 2) * (width / 4) + (x >> 2)),
      p = b.readUInt16LE(o),
      q = b.readUInt16LE(o + 2);
    let i = (b.readUInt32LE(o + 4) >> (2 * ((y % 4) * 4 + (x % 4)))) & 3;
    let a = ((p >> 11) * 255) / 31,
      c = ((q >> 11) * 255) / 31;
    return i === 0
      ? a
      : i === 1
        ? c
        : p <= q
          ? i === 2
            ? (a + c) / 2
            : 0
          : i === 2
            ? (2 * a + c) / 3
            : (a + 2 * c) / 3;
  };
}
const ray = skin(models),
  wins = [],
  lit = names.slice(0, 3).map((n) => dxtRed(path.join(live, n + '_LIT.dds')));
for (let side of [-1, 1]) {
  function light(y, z) {
    let hit = ray(side, y, z);
    return hit && lit[hit.k](hit.v[6], hit.v[7]) > 25;
  }
  let start;
  for (let i = -15000; i < 5200; i++) {
    let z = i / 1000;
    if (light(0.34, z)) {
      start ??= z;
      continue;
    }
    if (start == null) continue;
    if (z - start > 0.15) {
      let mid = (start + z) / 2,
        ys = [];
      for (let j = 80; j <= 600; j++) if (light(j / 1000, mid)) ys.push(j / 1000);
      let y = (ys[0] + ys.at(-1)) / 2;
      assert(Math.abs(y - 0.344) < 0.012 && Math.abs(z - start - 0.243) < 0.012);
      wins.push({ side, z: mid, y, perimeter: 0, area: 0 });
    }
    start = null;
  }
  assert.equal(wins.filter((w) => w.side === side).length, side === -1 ? 37 : 31);
}
// Split convex polygons in the fuselage Y/Z plane. Keep positions, normals and UVs interpolated together.
const mix = (a, b, t) => a.map((x, i) => x * (1 - t) + b[i] * t);
function split(poly, distance) {
  const inside = [],
    outside = [];
  let a = poly.at(-1),
    da = distance(a);
  for (const b of poly) {
    const db = distance(b);
    if (da * db < 0) {
      const c = mix(a, b, da / (da - db));
      inside.push(c);
      outside.push(c);
    }
    if (db >= 0) inside.push(b);
    if (db <= 0) outside.push(b);
    a = b;
    da = db;
  }
  return [inside, outside];
}
const halfZ = 0.118,
  halfY = 0.169,
  radius = 0.054;
const planes = [];
for (let i = 0; i < 28; i++) {
  let a = (Math.PI * i) / 14,
    c = Math.cos(a),
    s = Math.sin(a),
    support = Math.abs(c) * (halfZ - radius) + Math.abs(s) * (halfY - radius) + radius;
  planes.push([c, s, support]);
}
const ordered = [0, 7, 14, 21, ...planes.map((_, i) => i).filter((i) => i % 7 !== 0)];
const length = (v) => Math.hypot(...v),
  unit = (v) => v.map((x) => x / length(v));
const sub = (a, b) => a.slice(0, 3).map((x, i) => x - b[i]);
const cross = ([x, y, z], [a, b, c]) => [y * c - z * b, z * a - x * c, x * b - y * a],
  dot = (a, b) => a.reduce((t, x, i) => t + x * b[i], 0);
// Use zero-gloss, unlit neutral swatches in the stock non-livery interior atlas.
// Map well below one texel to avoid pickup from adjacent reflective parts.
const matte = [
  [0.48876953125, 0.38232421875],
  [0.7900390625, 0.6240234375],
  [0.78955078125, 0.5166015625],
  [0.7900390625, 0.56884765625],
  [0.251953125, 0.4638671875],
  [0.7900390625, 0.53125],
  [0.7900390625, 0.744140625],
];
function painted(k, n, p, t) {
  const [u, v] = matte[n];
  return [...p.slice(0, 3), ...t, u + 0.000008 * (p[0] + p[2] * 0.13), v + 0.000009 * (p[1] + p[2] * 0.12)];
}
function triangle(out, p, q, r) {
  let n = cross(sub(q, p), sub(r, p));
  if (length(n) < 1e-10) return;
  if (dot(n, p.slice(3, 6)) > 0) out.push(p, r, q);
  else out.push(p, q, r);
}
function fan(out, poly) {
  for (let i = 1; i < poly.length - 1; i++) triangle(out, poly[0], poly[i], poly[i + 1]);
}
function quad(out, a, b, c, d) {
  triangle(out, a, b, c);
  triangle(out, a, c, d);
}
const front = -15.78,
  aft = 4.74,
  floorY = -0.515;
const lining = (p) => [p[0] * 0.979, p[1] * 0.979, p[2]];
const walls = [],
  ends = [[], []],
  glass = [],
  trims = [[], [], []],
  backs = [[], [], []],
  deck = [];
function recess(k, w, poly, dist) {
  const side = w.side;
  function pane(p, sign) {
    return [
      p[0] - side * 0.008,
      p[1],
      p[2],
      ...p.slice(3, 6).map((f) => sign * f),
      0.1 + 0.14 * (p[2] - w.z),
      0.1 + 0.14 * (p[1] - w.y),
    ];
  }
  for (let sign of [1, -1])
    fan(
      glass,
      poly.map((p) => pane(p, sign)),
    );
  for (let i = 0; i < poly.length; i++) {
    const p = poly[i],
      q = poly[(i + 1) % poly.length];
    w.area += ((p[2] - w.z) * (q[1] - w.y) - (p[1] - w.y) * (q[2] - w.z)) * 0.5;
    if (length(sub(p, q)) < 1e-7) continue;
    const e = dist.findIndex((f) => Math.abs(f(p)) < 1e-7 && Math.abs(f(q)) < 1e-7);
    if (e === -1) continue;
    w.perimeter += Math.hypot(p[1] - q[1], p[2] - q[2]);
    const [c, s] = planes[e],
      n = [0, -s, -c];
    // Recessed gasket, dark seal, then the return to the reverse side of the skin.
    for (let [lo, hi, tone] of [
      [0, 0.12, 1],
      [0.12, 0.34, 0],
      [0.34, 1, 2],
    ]) {
      function pt(x, h) {
        return painted(k, tone, mix(x.slice(0, 3), lining(x), h), n);
      }
      quad(trims[k], pt(p, lo), pt(q, lo), pt(q, hi), pt(p, hi));
    }
  }
}
function cut(k, points) {
  let parts = [points],
    side = Math.sign(points[0][0]);
  if (!points.every((p) => p[0] * side > 1 && p[3] * side > 0.4)) return parts;
  for (let w of wins) {
    if (
      w.side !== side ||
      points.every((p) => p[2] < w.z - halfZ) ||
      points.every((p) => p[2] > w.z + halfZ) ||
      points.every((p) => p[1] < w.y - halfY) ||
      points.every((p) => p[1] > w.y + halfY)
    )
      continue;
    let dist = planes.map(
      ([c, s, h]) =>
        (p) =>
          h - c * (p[2] - w.z) - s * (p[1] - w.y),
    );
    const next = [];
    for (const part of parts) {
      if (dist.some((f) => part.every((p) => f(p) <= 0))) {
        next.push(part);
        continue;
      }
      let poly = part,
        rest = [];
      for (let e of ordered) {
        let [inside, outside] = split(poly, dist[e]);
        if (outside.length >= 3) rest.push(outside);
        poly = inside;
        if (poly.length < 3) break;
      }
      if (poly.length >= 3) {
        recess(k, w, poly, dist);
        next.push(...rest);
      } else next.push(part);
    }
    parts = next;
  }
  return parts;
}
function reverseSkin(k, p) {
  // Reverse only the cabin wall and crown, leaving the underside, doors and moving parts alone.
  if (p.every((q) => q[1] < floorY - 0.05) || p.every((q) => q[2] < front) || p.every((q) => q[2] > aft))
    return;
  if (!p.every((q) => q[0] * q[3] + q[1] * q[4] > 1.0)) return;
  for (let d of [(q) => q[2] - front, (q) => aft - q[2], (q) => q[1] - floorY + 0.04]) {
    p = split(p, d)[0];
    if (p.length < 3) return;
  }
  for (let [i, z] of [front, aft].entries())
    for (let q of p) if (Math.abs(q[2] - z) < 1e-6) ends[i].push(lining(q));
  fan(
    backs[k],
    p.map((q) =>
      painted(
        k,
        3,
        lining(q),
        q.slice(3, 6).map((x) => -x),
      ),
    ),
  );
}
// Close the ends at actual clipped shell cross sections. Recess the center
// slightly and add a narrow flush perimeter seal, clear of cockpit and stairs.
function closeEnds() {
  for (let [i, z] of [front, aft].entries()) {
    let f = i ? 1 : -1,
      pts = ends[i].map(([x, y]) => [x, y, z]);
    assert(pts.length > 12);
    let left = pts.filter((p) => p[0] < 0).sort((a, b) => a[1] - b[1])[0];
    let right = pts.filter((p) => p[0] > 0).sort((a, b) => a[1] - b[1])[0];
    pts.push([left[0], floorY - 0.02, z], [right[0], floorY - 0.02, z]);
    let cy = 0.49;
    pts.sort(([x, y], [u, v]) => Math.atan2(y - cy, x) - Math.atan2(v - cy, u));
    let n = [0, 0, -f],
      center = [0, cy, z];
    for (let j = 0; j < pts.length; j++) {
      let a = pts[j],
        b = pts[(j + 1) % pts.length];
      if (length(sub(a, b)) < 1e-7) continue;
      function border(p, h) {
        let q = mix(center, p, h);
        q[2] = z + f * (h < 0.96 ? 0.008 : 0);
        return q;
      }
      for (let [lo, hi, tone] of [
        [0.982, 1.006, 1],
        [0.962, 0.982, 2],
        [0.955, 0.962, 5],
      ]) {
        let paint = (q, h) => painted(4, tone, border(q, h), n);
        quad(walls, paint(a, lo), paint(b, lo), paint(b, hi), paint(a, hi));
      }
      let pt = (q) => painted(4, 3, q, n);
      triangle(walls, pt([0, cy, z + f * 0.008]), pt(border(a, 0.955)), pt(border(b, 0.955)));
      // Backing disk and a short solid collar to keep direct light off the join.
      function back(p, h, depth) {
        let q = mix(center, p, h);
        q[2] = z + f * depth;
        return painted(4, 1, q, [0, 0, f]);
      }
      triangle(walls, back(center, 0, 0.085), back(a, 1.002, 0.085), back(b, 1.002, 0.085));
      let dir = unit([-(a[0] + b[0]) / 2, cy - (a[1] + b[1]) / 2, 0]);
      function lip(p, h, d) {
        let q = mix(center, p, h);
        q[2] = z + f * d;
        return painted(4, 1, q, dir);
      }
      quad(walls, lip(a, 0.951, 0.014), lip(b, 0.951, 0.014), lip(b, 0.972, -0.065), lip(a, 0.972, -0.065));
      quad(walls, lip(a, 0.972, -0.065), lip(b, 0.972, -0.065), lip(b, 1.004, -0.09), lip(a, 1.004, -0.09));
    }
  }
}
function floor() {
  let N = Math.ceil((aft - front) / 0.74);
  for (let i = 0; i < N; i++) {
    const a = front + ((aft - front) * i) / N,
      b = front + ((aft - front) * (i + 1)) / N;
    for (let [z0, z1, tone] of [
      [a, a + 0.008, 0],
      [a + 0.008, b, 1],
    ]) {
      const m = Math.ceil((z1 - z0) / 0.095);
      for (let j = 0; j < m; j++) {
        function row(z) {
          let x = [-1, 1].map((s) => ray(s, floorY, z).v[0] * 0.988);
          assert(x[0] < -1.4 && x[1] > 1.4);
          return [x[0], x[0] + 0.06, -0.355, -0.347, 0.347, 0.355, x[1] - 0.06, x[1]].map((t) => [
            t,
            floorY,
            z,
          ]);
        }
        let p = row(z0 + ((z1 - z0) * j) / m),
          q = row(z0 + ((z1 - z0) * (j + 1)) / m);
        for (let t = 0; t < 7; t++) {
          let color = [0, 2, 4, 6].includes(t) ? 0 : tone;
          let vertex = (v) => painted(1, color === 0 ? 0 : t === 3 ? 6 : 1, v, [0, 1, 0]);
          quad(deck, vertex(p[t]), vertex(q[t]), vertex(q[t + 1]), vertex(p[t + 1]));
        }
      }
    }
  }
}
floor();
const audit = { port: 37, starboard: 31, floorLengthM: +(aft - front).toFixed(2), objects: [] };
function write(k) {
  const { v, idx, l, len } = models[k],
    verts = [],
    newIndices = [],
    lut = new Map();
  const fmt = (n) => {
    assert(Number.isFinite(n));
    return String(+n.toFixed(8));
  };
  function index(p) {
    let s = [...p.slice(0, 3), ...unit(p.slice(3, 6)), ...p.slice(6)].map(fmt).join(' ');
    if (!lut.has(s)) {
      lut.set(s, v.length + verts.length);
      verts.push('VT ' + s);
    }
    return lut.get(s);
  }
  if (k < 3) {
    for (let j = 0; j < len; j += 3) {
      const tri = idx.slice(j, j + 3).map((i) => v[i]),
        parts = cut(k, tri);
      if (parts.length === 1 && parts[0] === tri) newIndices.push(...idx.slice(j, j + 3));
      else
        for (const p of parts) {
          let out = [];
          fan(out, p);
          for (let x of out) newIndices.push(index(x));
        }
      for (const p of parts) reverseSkin(k, p);
    }
  } else newIndices.push(...idx.slice(0, len));
  const shift = newIndices.length - len;
  for (let i = len; i < idx.length; i++) newIndices.push(idx[i]);
  const append = newIndices.length;
  if (k === 3) for (const p of glass) newIndices.push(index(p));
  if (k === 4) {
    closeEnds();
    for (let chunk of [...trims, ...backs, deck, walls])
      for (let p of chunk) {
        // _Extra is attached 10.006561279 feet aft of the three fuselage objects.
        const q = p.slice();
        q[2] -= 3.05;
        newIndices.push(index(q));
      }
  }
  assert(v.length + verts.length < 65536);
  const lines = [];
  let inserted = false;
  for (let line of l) {
    if (/^POINT_COUNTS/.test(line))
      line = 'POINT_COUNTS ' + [v.length + verts.length, 0, 0, newIndices.length].join(' ');
    if (/^IDX(10)?\s/.test(line)) {
      if (!inserted) {
        for (let s of verts) lines.push(s);
        for (let i = 0; i < newIndices.length; ) {
          if (i + 10 <= newIndices.length) {
            lines.push('IDX10 ' + newIndices.slice(i, i + 10).join(' '));
            i += 10;
          } else lines.push('IDX ' + newIndices[i++]);
        }
        inserted = true;
      }
      continue;
    }
    line = line.replace(/^(\s*TRIS\s+)(\d+)\s+(\d+)/, (_, s, i, n) => {
      if (+i === 0) return s + '0 ' + (len + shift);
      assert(+i >= len);
      return s + (+i + shift) + ' ' + n;
    });
    lines.push(line);
  }
  if (newIndices.length > append)
    lines.push(
      '',
      '# B721 local cabin shell v2',
      'ATTR_draw_enable',
      'ATTR_light_level_reset',
      'TRIS ' + append + ' ' + (newIndices.length - append),
      '',
    );
  fs.writeFileSync(file(output, k), lines.join('\n'));
  const built = parse(output, k);
  assert.deepEqual(built.idx.slice(len + shift, append), idx.slice(len));
  assert.equal(built.draws.length, models[k].draws.length + (k >= 3 ? 1 : 0));
  assert.deepEqual(
    built.l.filter((l) => /^\s*(ANIM|LIGHT_PARAM)/.test(l)),
    l.filter((l) => /^\s*(ANIM|LIGHT_PARAM)/.test(l)),
  );
  audit.objects.push({
    name: names[k],
    vertices: built.v.length,
    extraTriangles: (newIndices.length - idx.length) / 3,
  });
  return built;
}
const patched = names.map((_, k) => write(k));
const probe = skin(patched);
let rays = 0;
for (let w of wins) {
  const { side, y, z, area, perimeter } = w;
  assert(
    Math.abs(area) > 0.073 && Math.abs(area) < 0.081 && perimeter > 1.02 && perimeter < 1.11,
    JSON.stringify(w),
  );
  for (let i = -14; i <= 14; i++)
    for (let j = -19; j <= 19; j++) {
      const inside = planes.every(([a, b, d]) => (a * i) / 100 + (b * j) / 100 < d - 1e-6);
      if (planes.some(([a, b, d]) => Math.abs((a * i) / 100 + (b * j) / 100 - d) < 1e-5)) continue;
      const hit = probe(side, y + j / 100, z + i / 100);
      assert(
        inside ? !hit : !!hit,
        'Unexpected shell intersection ' + JSON.stringify({ w, i, j, inside, hit }),
      );
      rays++;
    }
}
audit.endTriangles = walls.length / 3;
audit.rays = rays;
audit.glassTriangles = glass.length / 3;
audit.deckTriangles = deck.length / 3;
assert(geometrySafe());
function geometrySafe() {
  for (let i = 0; i < deck.length; i += 3) {
    for (let [x, y, z] of deck.slice(i, i + 3)) {
      const hit = ray(Math.sign(x), y, z);
      if (!hit || Math.abs(x) > Math.abs(hit.v[0]) - 0.005) return false;
    }
  }
  return true;
}
const after = hashes(output);
fs.writeFileSync(manifest, JSON.stringify({ before, after, audit }, null, 2));
if (op === 'install') replaceSet(output, after);
console.log(op, JSON.stringify(audit));
