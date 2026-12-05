/* Drift Tycoon — shaped car bodies, body kits and wheels. A body is lofted from cross-sections along the car: each
   section is a half outline (floor, rocker, widest point, shoulder, window base, roof edge, roof) mirrored across the
   car, so bonnets and screens slope, the sides tuck in towards the roof, the corners are chamfered, the wheel arches
   are cut out and the fenders rise over the wheels. Body kit parts are shaped the same way and placed from the body
   itself (its nose, bonnet, roof, tail panel, sides and arches), so they sit on any shape and scale with the car.
   Everything is collected as flat-shaded triangles in three piles: the paint, everything else that is lit by the
   scene (one mesh, coloured per face) and the lamps (one mesh that glows).
   No DOM and no Three.js here: world.js turns the piles into meshes, and the tests check the parts (problems()).
   Axes: +x forward, +y up, z across the car. Lengths in metres. */
(function (root) {
  'use strict';
  const DT = (root.DT = root.DT || {});

  /* A line through [x, value] points (x rising): the value at any x. */
  const line = (pts) => (x) => {
    if (x <= pts[0][0]) return pts[0][1];
    for (let i = 1; i < pts.length; i++) {
      if (x <= pts[i][0]) { const a = pts[i - 1], b = pts[i]; return a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0]); }
    }
    return pts[pts.length - 1][1];
  };
  const clamp = (v, a, b) => Math.max(a, Math.min(b, v));

  /* What each named colour is. 'paint' is the car's own colour (its own mesh and material). A key starting '#' is a
     colour of its own. The GLOW colours are lamps: they glow. */
  const COLORS = {
    glass: 0x1b2a45, trim: 0x14171e, dark: 0x232a3a, grille: 0x0b0e15, chrome: 0xe3e8f0, metal: 0x9aa3b2, plate: 0xf2efe2,
    tyre: 0x16191f, wall: 0x242832, barrel: 0x1c2029, disc: 0x7b8494, carbon: 0x1b2130, red: 0xe5484d, cooler: 0xcfd6e2,
    rubber: 0x101318,
  };
  const GLOW = { lamp: 0xfff1a8, tail: 0xff3b30, amber: 0xffa52a, white: 0xf4f6ff, spot: 0xfff6d8 };

  /* ---------- Geometry ----------
     Triangles collected by colour name. With track on, each piece (a box, a loft, a wing post...) is also kept as a
     part of its own, so the tests can check that every part touches the body or another part. */
  function Geo(track) { this.groups = {}; this.parts = track ? [] : null; this.open = null; this.tag = ''; }
  Geo.prototype.tri = function (k, a, b, c) {
    const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    const nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    if (nx * nx + ny * ny + nz * nz < 1e-12) return;   // no area
    (this.groups[k] = this.groups[k] || []).push(a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]);
    if (this.open) this.open.t.push([a, b, c]);
  };
  /* Parts, for the tests: begin() and end() round a piece made of several calls; a single call is a part on its own. */
  Geo.prototype.begin = function (name, closed) {
    if (!this.parts || this.open) return false;
    this.open = { name: (this.tag ? this.tag + ': ' : '') + name, t: [], closed: !!closed };
    return true;
  };
  Geo.prototype.end = function (began) { if (began) { this.parts.push(this.open); this.open = null; } };
  Geo.prototype.quad = function (k, a, b, c, d) { this.tri(k, a, b, c); this.tri(k, a, c, d); };
  /* The same, wound so the face looks along h (roughly): saves working out the winding by hand. */
  Geo.prototype.triOut = function (k, a, b, c, h) {
    const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    if ((uy * vz - uz * vy) * h[0] + (uz * vx - ux * vz) * h[1] + (ux * vy - uy * vx) * h[2] < 0) this.tri(k, a, c, b); else this.tri(k, a, b, c);
  };
  Geo.prototype.quadOut = function (k, a, b, c, d, h) { this.triOut(k, a, b, c, h); this.triOut(k, a, c, d, h); };
  /* A box of size (sx, sy, sz) centred at c, turned by rz about the z axis (nose up for rz > 0), then ry about y. */
  Geo.prototype.box = function (k, cx, cy, cz, sx, sy, sz, rz, ry) {
    const b0 = this.begin('box ' + k, true);
    const cz_ = Math.cos(rz || 0), sz_ = Math.sin(rz || 0), cy_ = Math.cos(ry || 0), sy_ = Math.sin(ry || 0);
    const p = (i, j, l) => {
      const x = i * sx / 2, y = j * sy / 2, z = l * sz / 2;
      const x1 = x * cz_ - y * sz_, y1 = x * sz_ + y * cz_;
      return [cx + x1 * cy_ + z * sy_, cy + y1, cz - x1 * sy_ + z * cy_];
    };
    const v = [p(-1, -1, -1), p(1, -1, -1), p(1, 1, -1), p(-1, 1, -1), p(-1, -1, 1), p(1, -1, 1), p(1, 1, 1), p(-1, 1, 1)];
    [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [3, 7, 6, 2], [1, 2, 6, 5], [0, 4, 7, 3]].forEach((f) => this.quad(k, v[f[0]], v[f[1]], v[f[2]], v[f[3]]));
    this.end(b0);
  };
  /* A bar of square section `t` from a to b (a pillar, a strut, a shut line). */
  Geo.prototype.bar = function (k, a, b, t) {
    const b0 = this.begin('bar ' + k, true);
    const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], L = Math.hypot(d[0], d[1], d[2]) || 1;
    const f = d.map((x) => x / L), up = Math.abs(f[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0];
    let s = [f[1] * up[2] - f[2] * up[1], f[2] * up[0] - f[0] * up[2], f[0] * up[1] - f[1] * up[0]];
    const sl = Math.hypot(s[0], s[1], s[2]); s = s.map((x) => x / sl * t / 2);
    const u = [s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]];
    const at = (o, i, j) => [o[0] + s[0] * i + u[0] * j, o[1] + s[1] * i + u[1] * j, o[2] + s[2] * i + u[2] * j];
    const A = [at(a, -1, -1), at(a, 1, -1), at(a, 1, 1), at(a, -1, 1)], B = [at(b, -1, -1), at(b, 1, -1), at(b, 1, 1), at(b, -1, 1)];
    const mid = [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2];
    for (let i = 0; i < 4; i++) {
      const j = (i + 1) % 4, h = [(A[i][0] + B[j][0]) / 2 - mid[0], (A[i][1] + B[j][1]) / 2 - mid[1], (A[i][2] + B[j][2]) / 2 - mid[2]];
      this.quadOut(k, A[i], A[j], B[j], B[i], h);
    }
    this.quadOut(k, A[0], A[1], A[2], A[3], [-f[0], -f[1], -f[2]]); this.quadOut(k, B[0], B[1], B[2], B[3], f);
    this.end(b0);
  };
  /* A round tube of radius r from a to b, n sides, closed at both ends (capKey for the far end: a dark pipe opening). */
  Geo.prototype.tube = function (k, a, b, r, n, capKey) {
    const b0 = this.begin('tube ' + k, true);
    const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], L = Math.hypot(d[0], d[1], d[2]) || 1, f = d.map((x) => x / L);
    const up = Math.abs(f[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0];
    let s = [f[1] * up[2] - f[2] * up[1], f[2] * up[0] - f[0] * up[2], f[0] * up[1] - f[1] * up[0]];
    const sl = Math.hypot(s[0], s[1], s[2]); s = s.map((x) => x / sl);
    const u = [s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]];
    const ring = (o) => Array.from({ length: n }, (_, i) => { const t = i / n * Math.PI * 2, c = Math.cos(t) * r, q = Math.sin(t) * r; return [o[0] + s[0] * c + u[0] * q, o[1] + s[1] * c + u[1] * q, o[2] + s[2] * c + u[2] * q]; });
    const A = ring(a), B = ring(b);
    for (let i = 0; i < n; i++) {
      const j = (i + 1) % n, t = (i + 0.5) / n * Math.PI * 2, h = [s[0] * Math.cos(t) + u[0] * Math.sin(t), s[1] * Math.cos(t) + u[1] * Math.sin(t), s[2] * Math.cos(t) + u[2] * Math.sin(t)];
      this.quadOut(k, A[i], A[j], B[j], B[i], h);
      this.triOut(k, a, A[i], A[j], [-f[0], -f[1], -f[2]]);
      this.triOut(capKey || k, b, B[i], B[j], f);
    }
    this.end(b0);
  };
  /* A solid of revolution round an axis ('x', 'y' or 'z') through (cx, cy, cz). The outline is [radius, along, colour]
     points; each point's colour is for the stretch that starts there. n sides. */
  Geo.prototype.lathe = function (axis, cx, cy, cz, outline, n) {
    const b0 = this.begin('lathe', false);
    const at = (r, t, a) => (axis === 'z' ? [cx + Math.cos(a) * r, cy + Math.sin(a) * r, cz + t]
      : axis === 'y' ? [cx + Math.cos(a) * r, cy + t, cz + Math.sin(a) * r] : [cx + t, cy + Math.cos(a) * r, cz + Math.sin(a) * r]);
    for (let s = 0; s + 1 < outline.length; s++) {
      const p = outline[s], q = outline[s + 1], nr = q[1] - p[1], nt = -(q[0] - p[0]);   // the face's normal, as (radial, along)
      for (let i = 0; i < n; i++) {
        const a0 = i / n * Math.PI * 2, a1 = (i + 1) / n * Math.PI * 2, am = (a0 + a1) / 2;
        const h = axis === 'z' ? [Math.cos(am) * nr, Math.sin(am) * nr, nt] : axis === 'y' ? [Math.cos(am) * nr, nt, Math.sin(am) * nr] : [nt, Math.cos(am) * nr, Math.sin(am) * nr];
        this.quadOut(p[2], at(p[0], p[1], a0), at(p[0], p[1], a1), at(q[0], q[1], a1), at(q[0], q[1], a0), h);
      }
    }
    this.end(b0);
  };
  /* A flat plate with the outline pts ([x, z], round in order) between heights y0 and y1. */
  Geo.prototype.plate = function (k, pts, y0, y1) {
    const b0 = this.begin('plate ' + k, true);
    let mx = 0, mz = 0;
    for (const p of pts) { mx += p[0] / pts.length; mz += p[1] / pts.length; }
    for (let i = 0; i < pts.length; i++) {
      const a = pts[i], b = pts[(i + 1) % pts.length];
      this.triOut(k, [mx, y1, mz], [a[0], y1, a[1]], [b[0], y1, b[1]], [0, 1, 0]);
      this.triOut(k, [mx, y0, mz], [a[0], y0, a[1]], [b[0], y0, b[1]], [0, -1, 0]);
      this.quadOut(k, [a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y1, b[1]], [a[0], y1, a[1]], [(a[0] + b[0]) / 2 - mx, 0, (a[1] + b[1]) / 2 - mz]);
    }
    this.end(b0);
  };
  /* A side profile pts ([x, y], round in order) pushed across the car from z0 to z1 (a fin, a wing, an end plate). */
  Geo.prototype.prism = function (k, pts, z0, z1) {
    const b0 = this.begin('prism ' + k, true);
    let mx = 0, my = 0;
    for (const p of pts) { mx += p[0] / pts.length; my += p[1] / pts.length; }
    for (let i = 0; i < pts.length; i++) {
      const a = pts[i], b = pts[(i + 1) % pts.length];
      this.quadOut(k, [a[0], a[1], z0], [b[0], b[1], z0], [b[0], b[1], z1], [a[0], a[1], z1], [(a[0] + b[0]) / 2 - mx, (a[1] + b[1]) / 2 - my, 0]);
      this.triOut(k, [mx, my, z0], [a[0], a[1], z0], [b[0], b[1], z0], [0, 0, -1]);
      this.triOut(k, [mx, my, z1], [a[0], a[1], z1], [b[0], b[1], z1], [0, 0, 1]);
    }
    this.end(b0);
  };
  /* A flat piece t thick on the (flat, convex) outline pts in 3D: a canard, a mud flap. */
  Geo.prototype.slab = function (k, pts, t) {
    const b0 = this.begin('slab ' + k, true);
    let n = [0, 0, 0], m = [0, 0, 0];
    for (let i = 0; i < pts.length; i++) {
      const a = pts[i], b = pts[(i + 1) % pts.length];
      n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1]);
      for (let j = 0; j < 3; j++) m[j] += a[j] / pts.length;
    }
    const nl = Math.hypot(n[0], n[1], n[2]) || 1; n = n.map((x) => x / nl * t / 2);
    const A = pts.map((p) => [p[0] + n[0], p[1] + n[1], p[2] + n[2]]), B = pts.map((p) => [p[0] - n[0], p[1] - n[1], p[2] - n[2]]);
    for (let i = 0; i < pts.length; i++) {
      const j = (i + 1) % pts.length, h = [(pts[i][0] + pts[j][0]) / 2 - m[0], (pts[i][1] + pts[j][1]) / 2 - m[1], (pts[i][2] + pts[j][2]) / 2 - m[2]];
      this.quadOut(k, A[i], A[j], B[j], B[i], h);
      this.triOut(k, [m[0] + n[0], m[1] + n[1], m[2] + n[2]], A[i], A[j], n);
      this.triOut(k, [m[0] - n[0], m[1] - n[1], m[2] - n[2]], B[i], B[j], n.map((x) => -x));
    }
    this.end(b0);
  };
  /* A solid lofted along x through closed outlines: secs = [{ x, p: [[y, z], ...] }], every outline the same count. */
  Geo.prototype.loft = function (k, secs) {
    const b0 = this.begin('loft ' + k, true), n = secs[0].p.length;
    const cen = secs.map((s) => { let y = 0, z = 0; for (const q of s.p) { y += q[0] / n; z += q[1] / n; } return [y, z]; });
    const P = (s, j) => [s.x, s.p[j][0], s.p[j][1]];
    for (let i = 0; i + 1 < secs.length; i++) {
      const a = secs[i], b = secs[i + 1], cy = (cen[i][0] + cen[i + 1][0]) / 2, cz = (cen[i][1] + cen[i + 1][1]) / 2;
      for (let j = 0; j < n; j++) {
        const j2 = (j + 1) % n, my = (a.p[j][0] + a.p[j2][0] + b.p[j][0] + b.p[j2][0]) / 4, mz = (a.p[j][1] + a.p[j2][1] + b.p[j][1] + b.p[j2][1]) / 4;
        this.quadOut(k, P(a, j), P(a, j2), P(b, j2), P(b, j), [0, my - cy, mz - cz]);
      }
    }
    [[0, 1], [secs.length - 1, secs.length - 2]].forEach(([i, o]) => {
      const s = secs[i], c = [s.x, cen[i][0], cen[i][1]], dir = Math.sign(s.x - secs[o].x) || 1;
      for (let j = 0; j < n; j++) this.triOut(k, c, P(s, j), P(s, (j + 1) % n), [dir, 0, 0]);
    });
    this.end(b0);
  };
  Geo.prototype.count = function () { let n = 0; for (const k of Object.keys(this.groups)) n += this.groups[k].length / 9; return n; };
  /* The three piles: { paint, solid, lit }, each { position, color } arrays (or null when empty). */
  Geo.prototype.piles = function () {
    const out = { paint: null, solid: null, lit: null };
    const put = (name, pos, hex) => {
      const p = out[name] || (out[name] = { position: [], color: [] });
      const r = (hex >> 16 & 255) / 255, g = (hex >> 8 & 255) / 255, b = (hex & 255) / 255;
      for (let i = 0; i < pos.length; i += 3) { p.position.push(pos[i], pos[i + 1], pos[i + 2]); p.color.push(r, g, b); }
    };
    for (const k of Object.keys(this.groups)) {
      if (k === 'paint') put('paint', this.groups[k], 0xffffff);
      else if (k[0] === '#') put('solid', this.groups[k], parseInt(k.slice(1), 16));
      else if (GLOW[k] != null) put('lit', this.groups[k], GLOW[k]);
      else put('solid', this.groups[k], COLORS[k] != null ? COLORS[k] : 0xff00ff);
    }
    return out;
  };

  /* ---------- The shapes ----------
     Each is a set of lines along the car (x from the tail, negative, to the nose):
       top     the height of the centre line: bonnet, windscreen, roof, rear screen, boot
       belt    the height of the shoulder (the bottom of the side windows)
       waist   the height of the widest point of the side
       width   half the width at the waist
       bottom  the height of the underside (it rises at the nose and tail)
       flat    how far across the bonnet and boot are flat, as a share of the half width
     and where things are: cab [from, to] is the stretch with side windows; screen [from, to] the windscreen (roof to
     cowl); rear [from, to] the rear screen; roof the roof's half width as a share of the body's; door the door's two
     shut lines; hood [from, to] the stretch of bonnet free for kit parts (turbos, scoops); exhaust [z, y] its tip;
     spoiler the stock spoiler ({ kind: 'duck', len, h } or { kind: 'wing', ... }), which a kit with its own replaces;
     details() adds what only this model has (its lamps, grille, tail). */
  const SHAPES = {
    /* Kumo 180: a wedge-nosed fastback coupe with pop-up headlamps and a glass hatch. */
    kumo: {
      wheelX: 1.27, wheelY: 0.4, wheelR: 0.4, archR: 0.455, tuck: 0.175,
      top: [[-2.05, 0.9], [-1.98, 1.0], [-1.72, 1.045], [-0.78, 1.4], [-0.38, 1.43], [0.02, 1.385], [0.7, 0.935], [1.3, 0.885], [1.8, 0.8], [1.99, 0.71], [2.05, 0.64]],
      belt: [[-2.05, 0.88], [-1.95, 0.95], [-0.4, 0.955], [0.7, 0.93], [1.3, 0.885], [1.8, 0.8], [1.99, 0.71], [2.05, 0.64]],
      waist: [[-2.05, 0.66], [1.0, 0.62], [1.75, 0.56], [2.05, 0.5]],
      width: [[-2.05, 0.69], [-1.93, 0.81], [-1.6, 0.862], [1.45, 0.862], [1.82, 0.82], [1.98, 0.74], [2.05, 0.62]],
      bottom: [[-2.05, 0.4], [-1.95, 0.28], [-1.78, 0.22], [1.76, 0.22], [1.95, 0.25], [2.05, 0.33]],
      flat: [[-2.05, 0.72], [-0.8, 0.62], [0.7, 0.62], [2.05, 0.66]],
      cab: [-1.2, 0.02], screen: [0.02, 0.7], rear: [-1.72, -0.78], roof: 0.75, pillarB: -0.42,
      door: [-0.5, 0.58], mirror: 0.56, hood: [0.8, 1.42], exhaust: [-0.4, 0.33],
      spoiler: { kind: 'duck', len: 0.28, h: 0.05 },
      details: (g, B, o) => {
        const F = B.front, R = B.rear;
        g.tag = 'nose';
        // the nose: a slim intake, a lamp strip in each corner, and the lids of the pop-up lamps on the bonnet
        g.box('grille', F - 0.01, 0.43, 0, 0.05, 0.09, 0.74);
        g.box('trim', F + 0.012, 0.345, 0, 0.07, 0.035, 1.02);
        for (const sd of [-1, 1]) {
          g.box('white', F - 0.004, 0.555, sd * 0.4, 0.04, 0.05, 0.2);
          g.box('amber', F - 0.03, 0.555, sd * 0.535, 0.06, 0.05, 0.07, 0, -sd * 0.5);
          const lx = 1.6, lz = sd * 0.5, slope = B.slopeAt(lx);
          if (!o.lamps) {                                                                    // shut: just the lid's outline
            const ly = B.topAt(lx, lz) + 0.004, c = Math.cos(slope), s = Math.sin(slope);
            for (const e of [-1, 1]) {
              g.box('trim', lx + e * 0.15 * c, ly + e * 0.15 * s, lz, 0.014, 0.012, 0.34, slope);
              g.box('trim', lx, ly, lz + e * 0.17, 0.3, 0.012, 0.014, slope);
            }
          }
        }
        // the tail: a dark band right across with a lamp at each end, the plate under it, a valance and one exhaust
        g.tag = 'tail';
        g.box('trim', R + 0.012, 0.78, 0, 0.05, 0.13, 1.3);
        for (const sd of [-1, 1]) {
          g.box('tail', R + 0.002, 0.78, sd * 0.47, 0.05, 0.1, 0.34);
          g.box('amber', R + 0.002, 0.78, sd * 0.25, 0.05, 0.1, 0.08);
          g.box('white', R + 0.002, 0.78, sd * 0.17, 0.05, 0.1, 0.06);
        }
        g.box('plate', R + 0.006, 0.585, 0, 0.04, 0.12, 0.4);
        g.box('trim', R + 0.02, 0.36, 0, 0.09, 0.1, 1.06);
        if (!o.noExhaust) g.lathe('x', R - 0.03, 0.33, -0.4, [[0.035, 0.06, 'grille'], [0.035, -0.06, 'chrome'], [0.058, -0.07, 'chrome'], [0.058, 0.1, 'chrome']], 8);
        g.tag = '';
      },
      /* The pop-up lamps, raised: a pod each side with a lit lens. */
      pods: (g, B) => {
        const lx = 1.6, slope = B.slopeAt(lx);
        for (const sd of [-1, 1]) {
          const y = B.topAt(lx, sd * 0.5) + 0.055;
          g.box('paint', lx, y, sd * 0.5, 0.3, 0.13, 0.34, slope * 0.3);
          g.box('trim', lx + 0.148, y, sd * 0.5, 0.02, 0.115, 0.31, slope * 0.3);
          g.box('lamp', lx + 0.156, y, sd * 0.5, 0.02, 0.085, 0.26, slope * 0.3);
        }
      },
    },
    /* Hachi Coupe: a small upright hatchback with square edges, black bumpers and square lamps. */
    hachi: {
      wheelX: 1.21, wheelY: 0.4, wheelR: 0.4, archR: 0.455, tuck: 0.175,
      top: [[-1.95, 0.93], [-1.9, 1.0], [-1.78, 1.03], [-1.22, 1.43], [-1.05, 1.455], [-0.1, 1.46], [0.17, 1.44], [0.62, 0.95], [1.2, 0.91], [1.84, 0.87], [1.93, 0.8], [1.95, 0.72]],
      belt: [[-1.95, 0.9], [-1.86, 0.97], [-1.4, 0.98], [0.62, 0.95], [1.2, 0.93], [1.86, 0.89], [1.95, 0.8]],
      waist: [[-1.95, 0.72], [1.95, 0.7]],
      width: [[-1.95, 0.77], [-1.88, 0.825], [-1.7, 0.837], [1.7, 0.837], [1.88, 0.822], [1.95, 0.78]],
      bottom: [[-1.95, 0.36], [-1.85, 0.24], [-1.7, 0.21], [1.7, 0.21], [1.87, 0.24], [1.95, 0.32]],
      flat: [[-1.95, 0.8], [1.95, 0.82]],
      cab: [-1.42, 0.17], screen: [0.17, 0.62], rear: [-1.78, -1.22], roof: 0.83, pillarB: -0.6,
      roofEdge: [0.045, 0.008, 0.07], shoulder: 0.018, glassIn: 0.07, edge: 0.07,
      door: [-0.62, 0.57], mirror: 0.52, hood: [0.75, 1.45], exhaust: [-0.45, 0.33], wingShift: 0.2,
      details: (g, B, o) => {
        g.tag = 'nose';
        endBand(B, 'trim', 1, 0.39, 0.14, 0.8, 5, 0.12, 0.035);                                   // the black bumper
        endBox(B, 'trim', 1, 0.68, 0.5, 0.2, 0.36, 0.05, 0.008, true);                            // square lamps in a dark surround
        endBox(B, 'white', 1, 0.68, 0.5, 0.15, 0.15, 0.05, 0.016, true);
        endBox(B, 'white', 1, 0.68, 0.32, 0.15, 0.13, 0.05, 0.016, true);
        endBox(B, 'grille', 1, 0.68, 0, 0.12, 0.36, 0.05, 0.01);
        for (const y of [0.65, 0.71]) endBox(B, 'chrome', 1, y, 0, 0.012, 0.34, 0.05, 0.014);
        endBox(B, 'amber', 1, 0.53, 0.66, 0.06, 0.13, 0.05, 0.01, true);
        g.tag = 'tail';
        endBand(B, 'trim', -1, 0.41, 0.14, 0.8, 5, 0.12, 0.035);
        endBox(B, 'trim', -1, 0.79, 0, 0.2, 1.42, 0.06, 0.008);
        endBox(B, 'tail', -1, 0.79, 0.56, 0.17, 0.26, 0.05, 0.016, true);
        endBox(B, 'amber', -1, 0.79, 0.37, 0.17, 0.1, 0.05, 0.016, true);
        endBox(B, 'white', -1, 0.79, 0.27, 0.17, 0.08, 0.05, 0.016, true);
        endBox(B, 'plate', -1, 0.6, 0, 0.12, 0.38, 0.04, 0.008);
        if (!o.noExhaust) pipeTip(B, 0.33, -0.45, 0.05);
        g.tag = '';
      },
    },
    /* Kaze Tourer: a long four-door saloon with a proper boot. */
    kaze: {
      wheelX: 1.43, wheelY: 0.41, wheelR: 0.41, archR: 0.465, tuck: 0.175,
      top: [[-2.3, 0.98], [-2.25, 1.04], [-1.9, 1.065], [-1.55, 1.075], [-0.95, 1.43], [-0.7, 1.455], [0.0, 1.455], [0.3, 1.43], [0.95, 0.98], [1.6, 0.93], [2.16, 0.87], [2.27, 0.8], [2.3, 0.7]],
      belt: [[-2.3, 0.95], [-2.2, 1.02], [-1.5, 1.04], [0.95, 0.98], [1.6, 0.95], [2.16, 0.89], [2.3, 0.72]],
      waist: [[-2.3, 0.73], [1.0, 0.69], [2.0, 0.63], [2.3, 0.55]],
      width: [[-2.3, 0.77], [-2.2, 0.865], [-1.9, 0.887], [1.85, 0.887], [2.15, 0.855], [2.27, 0.79], [2.3, 0.71]],
      bottom: [[-2.3, 0.38], [-2.18, 0.25], [-1.95, 0.21], [1.95, 0.21], [2.18, 0.24], [2.3, 0.32]],
      flat: [[-2.3, 0.8], [2.3, 0.72]],
      cab: [-1.2, 0.3], screen: [0.3, 0.95], rear: [-1.55, -0.95], roof: 0.78, pillarB: -0.12,
      roofEdge: [0.06, 0.01, 0.11],
      door: [-1.12, -0.1, 0.92], mirror: 0.82, hood: [1.08, 1.75], exhaust: [-0.48, 0.33],
      details: (g, B, o) => {
        g.tag = 'nose';
        endBox(B, 'chrome', 1, 0.66, 0, 0.17, 0.62, 0.05, 0.01);                                  // a chrome grille between wide lamps
        endBox(B, 'grille', 1, 0.66, 0, 0.13, 0.56, 0.05, 0.016);
        for (const y of [0.62, 0.66, 0.7]) endBox(B, 'chrome', 1, y, 0, 0.012, 0.54, 0.05, 0.02);
        endBox(B, 'trim', 1, 0.68, 0.56, 0.15, 0.44, 0.05, 0.008, true);
        endBox(B, 'white', 1, 0.68, 0.5, 0.1, 0.26, 0.05, 0.016, true);
        endBox(B, 'amber', 1, 0.68, 0.72, 0.1, 0.1, 0.05, 0.016, true);
        endBox(B, 'grille', 1, 0.4, 0, 0.09, 0.9, 0.05, 0.01);                                     // the lower intake
        g.tag = 'tail';
        endBox(B, 'tail', -1, 0.86, 0.6, 0.13, 0.42, 0.05, 0.014, true);                          // wide tail lamps
        endBox(B, 'amber', -1, 0.86, 0.33, 0.13, 0.12, 0.05, 0.014, true);
        endBox(B, 'chrome', -1, 0.86, 0, 0.05, 0.54, 0.04, 0.008);
        endBox(B, 'plate', -1, 0.66, 0, 0.12, 0.38, 0.04, 0.008);
        endBox(B, 'trim', -1, 0.42, 0, 0.1, 1.3, 0.08, 0.02);
        lidLines(B, -1.52, B.rear + 0.04, 0.7);                                                    // the boot lid
        if (!o.noExhaust) for (const z of [-0.42, -0.56]) pipeTip(B, 0.33, z, 0.045);
        g.tag = '';
      },
    },
    /* Rotor Seven: a long low nose, a small rounded cabin over a bubble rear screen, slim lamps and a ducktail. */
    rotor: {
      wheelX: 1.33, wheelY: 0.4, wheelR: 0.4, archR: 0.46, tuck: 0.175,
      top: [[-2.15, 0.86], [-2.08, 0.94], [-1.85, 0.975], [-1.55, 1.0], [-0.6, 1.3], [-0.3, 1.315], [-0.05, 1.295], [0.6, 0.88], [1.3, 0.8], [1.85, 0.7], [2.06, 0.6], [2.15, 0.5]],
      belt: [[-2.15, 0.84], [-2.05, 0.9], [-1.5, 0.93], [-0.5, 0.92], [0.6, 0.88], [1.3, 0.83], [1.85, 0.72], [2.06, 0.62], [2.15, 0.5]],
      waist: [[-2.15, 0.62], [0.5, 0.58], [1.6, 0.52], [2.15, 0.4]],
      width: [[-2.15, 0.72], [-2.05, 0.87], [-1.8, 0.92], [-1.33, 0.928], [-0.6, 0.91], [1.33, 0.92], [1.85, 0.885], [2.08, 0.78], [2.15, 0.63]],
      bottom: [[-2.15, 0.38], [-2.05, 0.26], [-1.85, 0.2], [1.85, 0.2], [2.08, 0.24], [2.15, 0.3]],
      flat: [[-2.15, 0.6], [2.15, 0.55]],
      cab: [-1.0, -0.05], screen: [-0.05, 0.6], rear: [-1.55, -0.6], roof: 0.68, pillarB: -0.55,
      roofEdge: [0.1, 0.025, 0.18], shoulder: 0.05, glassIn: 0.095, edge: 0.13,
      door: [-0.62, 0.62], mirror: 0.48, hood: [0.75, 1.5], exhaust: [-0.36, 0.31],
      spoiler: { kind: 'duck', len: 0.3, h: 0.07 },
      details: (g, B, o) => {
        g.tag = 'nose';
        endBox(B, 'trim', 1, 0.47, 0.6, 0.07, 0.4, 0.05, 0.008, true);                            // slim lamps
        endBox(B, 'white', 1, 0.47, 0.6, 0.04, 0.34, 0.05, 0.014, true);
        endBox(B, 'grille', 1, 0.36, 0, 0.09, 0.8, 0.05, 0.01);                                    // a wide low mouth
        endBox(B, 'amber', 1, 0.36, 0.62, 0.05, 0.16, 0.05, 0.012, true);
        g.tag = 'tail';
        endBox(B, 'trim', -1, 0.79, 0, 0.11, 1.5, 0.06, 0.008);
        endBox(B, 'tail', -1, 0.79, 0.54, 0.06, 0.4, 0.05, 0.016, true);                          // slim tail lamps
        endBox(B, 'white', -1, 0.79, 0.28, 0.06, 0.08, 0.05, 0.016, true);
        endBox(B, 'plate', -1, 0.6, 0, 0.12, 0.38, 0.04, 0.008);
        endBox(B, 'trim', -1, 0.4, 0, 0.1, 1.2, 0.08, 0.02);
        if (!o.noExhaust) for (const z of [-0.36, 0.36]) pipeTip(B, 0.31, z, 0.05);
        g.tag = '';
      },
    },
    /* Skyward R: a square-shouldered wide coupe with a boot, a low wing and four round tail lamps. */
    skyward: {
      wheelX: 1.43, wheelY: 0.41, wheelR: 0.41, archR: 0.47, tuck: 0.175,
      top: [[-2.3, 1.0], [-2.24, 1.06], [-1.95, 1.08], [-1.5, 1.09], [-0.9, 1.41], [-0.6, 1.425], [0.2, 1.405], [0.85, 0.97], [1.5, 0.93], [2.12, 0.88], [2.25, 0.82], [2.3, 0.72]],
      belt: [[-2.3, 0.98], [-2.2, 1.04], [-1.5, 1.05], [0.85, 0.99], [1.5, 0.955], [2.15, 0.9], [2.3, 0.74]],
      waist: [[-2.3, 0.82], [2.0, 0.76], [2.3, 0.6]],
      width: [[-2.3, 0.84], [-2.22, 0.94], [-2.0, 0.962], [2.0, 0.962], [2.2, 0.93], [2.28, 0.86], [2.3, 0.78]],
      bottom: [[-2.3, 0.38], [-2.2, 0.25], [-2.0, 0.21], [1.95, 0.21], [2.2, 0.24], [2.3, 0.32]],
      flat: [[-2.3, 0.84], [2.3, 0.8]],
      cab: [-1.15, 0.2], screen: [0.2, 0.85], rear: [-1.5, -0.9], roof: 0.75, pillarB: -0.25,
      roofEdge: [0.05, 0.01, 0.08], shoulder: 0.015, glassIn: 0.075, edge: 0.07,
      door: [-0.7, 0.75], mirror: 0.78, hood: [1.0, 1.7], exhaust: [-0.5, 0.34],
      spoiler: { kind: 'wing', wing: 'sky' },
      details: (g, B, o) => {
        g.tag = 'nose';
        endBox(B, 'trim', 1, 0.7, 0.58, 0.11, 0.42, 0.05, 0.008, true);                           // thin headlamps
        endBox(B, 'white', 1, 0.7, 0.58, 0.07, 0.36, 0.05, 0.016, true);
        endBox(B, 'grille', 1, 0.7, 0, 0.07, 0.62, 0.05, 0.012);
        endBox(B, 'grille', 1, 0.42, 0, 0.15, 1.1, 0.06, 0.012);                                   // the big lower intake
        endBox(B, 'amber', 1, 0.45, 0.74, 0.06, 0.12, 0.05, 0.012, true);
        g.tag = 'tail';
        endBox(B, 'trim', -1, 0.84, 0, 0.24, 1.66, 0.06, 0.008);                                  // a dark band with four round lamps
        endRound(B, 'tail', -1, 0.84, 0.66, 0.088, 0.04, 0.02, 'chrome', true);
        endRound(B, 'tail', -1, 0.84, 0.38, 0.088, 0.04, 0.02, 'chrome', true);
        endBox(B, 'plate', -1, 0.62, 0, 0.12, 0.38, 0.04, 0.008);
        endBox(B, 'trim', -1, 0.42, 0, 0.1, 1.4, 0.08, 0.02);
        lidLines(B, -1.48, B.rear + 0.04, 0.78);
        if (!o.noExhaust) pipeTip(B, 0.34, -0.5, 0.065);
        g.tag = '';
      },
    },
    /* Shogun GT: a big heavy fastback GT with a long bonnet, a wide grille and its own wing. */
    shogun: {
      wheelX: 1.46, wheelY: 0.42, wheelR: 0.42, archR: 0.48, tuck: 0.18,
      top: [[-2.35, 1.02], [-2.28, 1.08], [-1.85, 1.1], [-1.7, 1.11], [-0.75, 1.37], [-0.45, 1.385], [-0.05, 1.37], [0.62, 0.99], [1.4, 0.95], [2.16, 0.9], [2.29, 0.84], [2.35, 0.74]],
      belt: [[-2.35, 1.0], [-2.25, 1.06], [-1.6, 1.08], [-0.5, 1.03], [0.62, 1.0], [1.4, 0.97], [2.2, 0.92], [2.35, 0.76]],
      waist: [[-2.35, 0.8], [2.0, 0.73], [2.35, 0.6]],
      width: [[-2.35, 0.85], [-2.27, 0.96], [-2.05, 0.987], [2.05, 0.987], [2.25, 0.95], [2.33, 0.88], [2.35, 0.8]],
      bottom: [[-2.35, 0.38], [-2.25, 0.25], [-2.05, 0.21], [2.0, 0.21], [2.25, 0.24], [2.35, 0.32]],
      flat: [[-2.35, 0.8], [2.35, 0.78]],
      cab: [-1.2, -0.05], screen: [-0.05, 0.62], rear: [-1.7, -0.75], roof: 0.74, pillarB: -0.62,
      door: [-0.85, 0.55], mirror: 0.5, hood: [0.8, 1.75], exhaust: [-0.55, 0.34],
      spoiler: { kind: 'wing', wing: 'shogun' },
      details: (g, B, o) => {
        g.tag = 'nose';
        endBox(B, 'chrome', 1, 0.6, 0, 0.24, 1.04, 0.06, 0.012);                                  // the wide grille
        endBox(B, 'grille', 1, 0.6, 0, 0.19, 0.98, 0.06, 0.02);
        for (const y of [0.55, 0.6, 0.65]) endBox(B, 'chrome', 1, y, 0, 0.012, 0.96, 0.05, 0.024);
        endBox(B, 'trim', 1, 0.77, 0.66, 0.08, 0.4, 0.05, 0.008, true);                           // slim lamps above it
        endBox(B, 'white', 1, 0.77, 0.66, 0.05, 0.34, 0.05, 0.016, true);
        endBox(B, 'grille', 1, 0.38, 0.62, 0.1, 0.3, 0.05, 0.012, true);                          // corner intakes
        g.tag = 'tail';
        endBox(B, 'trim', -1, 0.88, 0, 0.14, 1.7, 0.06, 0.008);
        endBox(B, 'tail', -1, 0.88, 0.56, 0.1, 0.58, 0.05, 0.016, true);                          // wide tail lamps
        endBox(B, 'white', -1, 0.88, 0.2, 0.1, 0.1, 0.05, 0.016, true);
        endBox(B, 'plate', -1, 0.64, 0, 0.12, 0.38, 0.04, 0.008);
        endBox(B, 'trim', -1, 0.43, 0, 0.1, 1.5, 0.08, 0.02);
        if (!o.noExhaust) for (const z of [-0.55, 0.55]) pipeTip(B, 0.34, z, 0.06);
        g.tag = '';
      },
    },
    /* Raijin RS: low, wide and cab-forward, the engine behind the cabin, a light bar right across each end. */
    raijin: {
      wheelX: 1.4, wheelY: 0.41, wheelR: 0.41, archR: 0.47, tuck: 0.18,
      top: [[-2.25, 0.94], [-2.2, 0.98], [-1.05, 1.0], [-0.8, 1.02], [-0.3, 1.215], [-0.05, 1.225], [0.3, 1.2], [1.0, 0.86], [1.6, 0.8], [2.1, 0.7], [2.2, 0.62], [2.25, 0.52]],
      belt: [[-2.25, 0.92], [-2.15, 0.96], [-1.4, 0.98], [-0.6, 0.93], [0.3, 0.88], [1.0, 0.86], [1.4, 0.84], [2.1, 0.72], [2.25, 0.54]],
      waist: [[-2.25, 0.7], [-1.4, 0.72], [0, 0.62], [2.25, 0.45]],
      width: [[-2.25, 0.86], [-2.17, 0.96], [-1.9, 0.987], [-1.0, 0.987], [-0.4, 0.95], [1.0, 0.96], [1.6, 0.98], [2.1, 0.94], [2.22, 0.86], [2.25, 0.76]],
      bottom: [[-2.25, 0.36], [-2.15, 0.24], [-1.95, 0.18], [1.95, 0.18], [2.17, 0.22], [2.25, 0.28]],
      flat: [[-2.25, 0.84], [2.25, 0.7]],
      cab: [-0.55, 0.3], screen: [0.3, 1.0], rear: [-0.8, -0.3], roof: 0.7, pillarB: -0.32,
      roofEdge: [0.06, 0.015, 0.12],
      door: [-0.35, 0.85], mirror: 0.85, hood: [1.1, 1.75], exhaust: [0, 0.37], engine: [-1.55, -0.9],
      spoiler: { kind: 'wing', wing: 'raijin' },
      details: (g, B, o) => {
        g.tag = 'nose';
        endBox(B, 'trim', 1, 0.56, 0.62, 0.08, 0.42, 0.05, 0.008, true);
        endBox(B, 'white', 1, 0.56, 0.62, 0.045, 0.36, 0.05, 0.016, true);
        endBand(B, 'white', 1, 0.62, 0.02, 0.5, 3, 0.04, 0.012);                                  // the light bar across the nose
        endBox(B, 'grille', 1, 0.36, 0, 0.1, 1.2, 0.05, 0.012);
        g.tag = 'sides';
        sideBox(B, 'grille', -0.78, 0.66, 0.2, 0.4, 0.06, 0.008);                                  // intakes behind the doors
        g.tag = 'tail';
        endBand(B, 'trim', -1, 0.84, 0.1, 0.9, 5, 0.06, 0.008);
        endBand(B, 'tail', -1, 0.84, 0.04, 0.88, 5, 0.05, 0.016);                                 // the light bar across the tail
        endBox(B, 'grille', -1, 0.58, 0, 0.2, 1.5, 0.06, 0.012);
        endBox(B, 'plate', -1, 0.58, 0, 0.12, 0.38, 0.04, 0.02);
        if (!o.engineBusy) for (let k = 0; k < 3; k++) patch(B, 'grille', -1.72 + k * 0.2, -1.62 + k * 0.2, -0.42, 0.42, 0.004);   // engine cover vents
        if (!o.noExhaust) for (const z of [-0.1, 0.1]) pipeTip(B, 0.37, z, 0.055);
        g.tag = '';
      },
    },
    /* Kaiju X: the widest and lowest, mid-engined, with a huge intake, vents and four exhausts. */
    kaiju: {
      wheelX: 1.52, wheelY: 0.42, wheelR: 0.42, archR: 0.485, tuck: 0.18,
      top: [[-2.45, 0.9], [-2.4, 0.94], [-1.0, 0.98], [-0.8, 1.0], [-0.25, 1.165], [0.0, 1.175], [0.35, 1.15], [1.05, 0.86], [1.7, 0.835], [2.25, 0.71], [2.4, 0.56], [2.45, 0.48]],
      belt: [[-2.45, 0.88], [-2.35, 0.93], [-1.5, 0.95], [-0.6, 0.88], [0.35, 0.85], [1.05, 0.86], [1.5, 0.85], [2.25, 0.72], [2.45, 0.5]],
      waist: [[-2.45, 0.66], [-1.5, 0.68], [0, 0.58], [2.45, 0.42]],
      width: [[-2.45, 0.9], [-2.37, 1.01], [-2.1, 1.037], [-1.0, 1.037], [-0.35, 0.98], [1.0, 1.0], [1.7, 1.03], [2.25, 0.99], [2.41, 0.9], [2.45, 0.8]],
      bottom: [[-2.45, 0.34], [-2.35, 0.22], [-2.1, 0.17], [2.1, 0.17], [2.35, 0.21], [2.45, 0.26]],
      flat: [[-2.45, 0.85], [2.45, 0.6]],
      cab: [-0.5, 0.35], screen: [0.35, 1.05], rear: [-0.8, -0.25], roof: 0.66, pillarB: -0.28,
      roofEdge: [0.06, 0.015, 0.12],
      door: [-0.32, 0.9], mirror: 0.9, hood: [1.15, 1.85], exhaust: [-0.13, 0.39], engine: [-1.65, -0.9],
      spoiler: { kind: 'wing', wing: 'kaiju', key: 'carbon' },
      details: (g, B, o) => {
        g.tag = 'nose';
        endBox(B, 'grille', 1, 0.38, 0, 0.2, 1.4, 0.06, 0.012);                                    // the huge intake
        for (const z of [-0.35, 0, 0.35]) endBox(B, 'carbon', 1, 0.38, z, 0.2, 0.03, 0.06, 0.02);
        endBox(B, 'trim', 1, 0.55, 0.7, 0.07, 0.42, 0.05, 0.008, true);                           // slim lamps
        endBox(B, 'white', 1, 0.55, 0.7, 0.035, 0.36, 0.05, 0.016, true);
        patch(B, 'grille', 1.95, 2.2, -0.62, -0.3, 0.004); patch(B, 'grille', 1.95, 2.2, 0.3, 0.62, 0.004);   // bonnet vents
        g.tag = 'sides';
        sideBox(B, 'grille', -0.78, 0.62, 0.24, 0.5, 0.07, 0.008);                                 // big side intakes
        g.tag = 'tail';
        endBox(B, 'trim', -1, 0.8, 0.66, 0.08, 0.5, 0.05, 0.008, true);
        endBox(B, 'tail', -1, 0.8, 0.66, 0.035, 0.46, 0.05, 0.016, true);                         // thin tail lamps
        endBox(B, 'grille', -1, 0.58, 0, 0.24, 1.7, 0.06, 0.012);
        endBox(B, 'plate', -1, 0.72, 0, 0.11, 0.36, 0.04, 0.008);
        if (!o.engineBusy) for (let k = 0; k < 4; k++) patch(B, 'grille', -1.9 + k * 0.22, -1.78 + k * 0.22, -0.5, 0.5, 0.004);   // engine cover slats
        if (!o.noExhaust) for (const z of [-0.26, -0.13, 0.13, 0.26]) pipeTip(B, 0.39, z, 0.052);
        g.tag = '';
      },
    },
  };

  /* One cross-section at x: nine points from the floor's centre round to the roof's centre, as [y, z]. */
  function section(S, f, x) {
    const w = f.width(x), yb0 = f.bottom(x), top = f.top(x);
    let arch = 0;
    for (const wc of [S.wheelX, -S.wheelX]) { const dx = Math.abs(x - wc); if (dx <= S.archR + 1e-6) arch = S.wheelY + Math.sqrt(Math.max(0, S.archR * S.archR - dx * dx)); }
    const inArch = arch > yb0, yb = inArch ? arch : yb0;
    const rise = inArch ? (arch - S.wheelY) / S.archR : 0;               // 0 at the arch's ends, 1 over the wheel
    const mid = Math.max(f.waist(x), yb + 0.045);                         // the widest point, clear of the arch
    const cab = x >= S.cab[0] - 1e-6 && x <= S.cab[1] + 1e-6;
    const belt = cab ? Math.max(f.belt(x), mid + 0.03) : Math.max(f.belt(x), mid + 0.035 + 0.015 * rise);   // the fender rises over the wheel
    const RE = S.roofEdge || [0.07, 0.012, 0.13];
    const p = [[yb0, 0], [yb, w - 0.05], [inArch ? yb : Math.min(yb0 + 0.16, mid - 0.05), w - 0.004], [mid, w + 0.012 + 0.032 * rise], [belt, w - (S.shoulder || 0.035)]];
    if (cab) {
      const rw = w * S.roof;
      p.push([belt + 0.012, w - (S.glassIn || 0.085)], [top - RE[0], rw], [top - RE[1], rw - RE[2]], [top, 0]);
    } else {
      const fw = Math.min(w * f.flat(x), w - 0.16), edge = [belt + 0.008, w - (S.edge || 0.1)];
      p.push(edge, edge, [Math.max(top, belt - 0.2), fw], [top + 0.012, 0]);
    }
    return { x, p, cab, inArch };
  }
  /* Readings of a half outline: how far out it is at height y, and how high (or low) it is at distance z from the
     middle. -1 / NaN when the outline doesn't reach. */
  function halfOf(p, y) {
    let best = -1;
    for (let i = 0; i + 1 < p.length; i++) {
      const a = p[i], b = p[i + 1], lo = Math.min(a[0], b[0]), hi = Math.max(a[0], b[0]);
      if (y < lo - 1e-9 || y > hi + 1e-9) continue;
      const z = hi - lo < 1e-9 ? Math.max(a[1], b[1]) : a[1] + (b[1] - a[1]) * (y - a[0]) / (b[0] - a[0]);
      if (z > best) best = z;
    }
    return best;
  }
  function heightOf(p, z, low) {
    z = Math.abs(z);
    let best = NaN;
    for (let i = 0; i + 1 < p.length; i++) {
      const a = p[i], b = p[i + 1], lo = Math.min(a[1], b[1]), hi = Math.max(a[1], b[1]);
      if (z < lo - 1e-9 || z > hi + 1e-9) continue;
      const y = hi - lo < 1e-9 ? (low ? Math.min(a[0], b[0]) : Math.max(a[0], b[0])) : a[0] + (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]);
      if (isNaN(best) || (low ? y < best : y > best)) best = y;
    }
    return best;
  }

  /* Build a model's body, with a body kit. o: { kit (a body kit id), lamps (pop-ups raised), track (keep parts) }.
     Returns the triangles and where things are (B), for the wheels and the meshes. */
  function build(modelId, o) {
    const S = SHAPES[modelId];
    if (!S) return null;
    o = o || {};
    const f = { top: line(S.top), belt: line(S.belt), waist: line(S.waist), width: line(S.width), bottom: line(S.bottom), flat: line(S.flat) };
    const front = S.top[S.top.length - 1][0], rear = S.top[0][0], g = new Geo(o.track);

    // where to cut sections: the corners of the shape's lines first, then round each wheel arch where there is room
    const xs = [S.cab[0], S.cab[1], S.screen[0], S.screen[1], S.rear[0], S.rear[1]];
    const add = (x, gap) => { if (x <= front && x >= rear && !xs.some((q) => Math.abs(q - x) < gap)) xs.push(x); };
    for (const l of [S.top, S.belt, S.width, S.bottom]) for (const q of l) add(q[0], 0.02);
    for (const wc of [S.wheelX, -S.wheelX]) for (const a of [-1.045, -1, -0.9, -0.68, -0.37, 0, 0.37, 0.68, 0.9, 1, 1.045]) add(wc + a * S.archR, Math.abs(a) >= 1 ? 0.012 : 0.03);
    xs.sort((a, b) => b - a);
    const secs = xs.map((x) => section(S, f, x));
    const P = (s, i, side) => [s.x, s.p[i][0], s.p[i][1] * side];
    const within = (a, b, r) => a <= r[1] + 1e-6 && b >= r[0] - 1e-6;   // the stretch from b up to a lies inside range r

    const began = g.begin('body', true);
    for (let i = 0; i + 1 < secs.length; i++) {
      const a = secs[i], b = secs[i + 1];
      const screen = within(a.x, b.x, S.screen), back = within(a.x, b.x, S.rear), sides = a.cab && b.cab;
      for (let k = 0; k < 8; k++) {
        let m = 'paint';
        if (k === 0) m = 'dark';
        else if (k === 5 && (sides || screen)) m = 'glass';
        else if (k === 6 && screen) m = 'glass';
        else if (k === 7 && (screen || back)) m = 'glass';
        g.quad(m, P(a, k, 1), P(a, k + 1, 1), P(b, k + 1, 1), P(b, k, 1));
        g.quad(m, P(a, k + 1, -1), P(a, k, -1), P(b, k, -1), P(b, k + 1, -1));
      }
    }
    // the nose and the tail: each end's outline closed off
    for (const [s, dir] of [[secs[0], 1], [secs[secs.length - 1], -1]]) {
      const ring = s.p.map((q, i) => P(s, i, 1)).concat(s.p.slice(1, -1).reverse().map((q) => [s.x, q[0], -q[1]]));
      const c = [s.x, (s.p[0][0] + s.p[8][0]) / 2, 0];
      for (let i = 0; i < ring.length; i++) g.triOut('paint', c, ring[i], ring[(i + 1) % ring.length], [dir, 0, 0]);
    }
    g.end(began);

    // readings of the body anywhere: its outline at x, how far out its side is at a height, the height of its top
    // (or underside) at a distance from the middle, and where its nose or tail is at a height and distance
    const at = (x) => section(S, f, clamp(x, rear, front));
    const halfAt = (x, y) => halfOf(at(x).p, y);
    const topAt = (x, z) => { const y = heightOf(at(x).p, z, false); return isNaN(y) ? f.bottom(clamp(x, rear, front)) : y; };
    const bottomAt = (x, z) => { const y = heightOf(at(x).p, z, true); return isNaN(y) ? f.bottom(clamp(x, rear, front)) : y; };
    const frontAt = (y, z) => { for (let x = front; x > front - 1.2; x -= 0.005) if (halfAt(x, y) >= Math.abs(z)) return x; return front - 1.2; };
    const rearAt = (y, z) => { for (let x = rear; x < rear + 1.2; x += 0.005) if (halfAt(x, y) >= Math.abs(z)) return x; return rear + 1.2; };
    const slopeAt = (x) => Math.atan2(topAt(x + 0.15, 0) - topAt(x - 0.15, 0), 0.3);
    const inside = (p, tol) => p[0] >= rear - tol && p[0] <= front + tol && halfAt(p[0], p[1]) >= Math.abs(p[2]) - tol;
    const W = f.width(0), deck = S.deck || [rear + 0.06, S.rear[0]];
    const B = {
      geo: g, shape: S, model: modelId, front, rear, f, at, halfAt, topAt, bottomAt, frontAt, rearAt, slopeAt, inside,
      W, scale: W / 0.862, deck, deckX: deck[0] + Math.min((deck[1] - deck[0]) / 2, 0.22), engine: S.engine,
      hood: S.hood || [S.screen[1] + 0.1, front - 0.5],
      noseStart: S.wheelX + S.archR + 0.03, tailStart: -S.wheelX - S.archR - 0.03,
      wheelX: S.wheelX, wheelY: S.wheelY, wheelR: S.wheelR, wheelZ: f.width(S.wheelX) - S.tuck, track: 0,
      roofY: Math.max.apply(null, S.top.map((q) => q[1])), roofX: (S.rear[1] + S.screen[0]) / 2, cowlX: S.screen[1],
      screenRise: f.top(S.screen[0]) - f.top(S.screen[1]), screenRun: S.screen[1] - S.screen[0],
      arches: [S.wheelX, -S.wheelX].map((wc) => ({ x: wc, y: S.wheelY, r: S.archR, z: f.width(wc) + 0.012 + 0.032 })),
      exhaust: { x: rear - 0.06, y: S.exhaust[1], z: S.exhaust[0] },
    };
    // a racing number on each door (Track Day kit): where it goes, and how it leans with the side
    const nd = S.door.length, rx = (S.door[nd - 2] + S.door[nd - 1]) / 2, ry = f.waist(rx) - 0.04;
    B.roundel = { x: rx, y: ry, z: halfAt(rx, ry) + 0.006, lean: Math.atan2(halfAt(rx, ry - 0.12) - halfAt(rx, ry + 0.12), 0.24), r: 0.21 * B.scale };

    common(B);
    const kit = KITS[o.kit] ? o.kit : 'stock';
    if (S.details) S.details(g, B, Object.assign({ noExhaust: KITS[kit].pipes || (KITS[kit].turbos && !!S.engine), engineBusy: !!(KITS[kit].turbos || KITS[kit].blower) }, o));
    fitKit(B, kit);
    return B;
  }

  /* What every shaped car has: pillars, door lines and handles, sills, mirrors and the scuttle. */
  function common(B) {
    const g = B.geo, S = B.shape, f = B.f, at = B.at, P = (s, i, side) => [s.x, s.p[i][0], s.p[i][1] * side];
    const cowl = at(S.screen[1]), roofF = at(S.screen[0]), cabR = at(S.cab[0]), tailG = at(S.rear[0]), roofR = at(S.rear[1]);
    g.tag = 'body';
    for (const sd of [-1, 1]) {
      g.bar('paint', P(cowl, 6, sd), P(roofF, 6, sd), 0.075);                                   // A pillar
      const pb = at(S.pillarB);
      g.bar('trim', [pb.x, pb.p[5][0], (pb.p[5][1] + 0.004) * sd], [pb.x, pb.p[6][0], (pb.p[6][1] + 0.004) * sd], 0.085);   // B pillar
      g.bar('paint', P(roofR, 7, sd), P(tailG, 7, sd), 0.06);                                   // the rear screen's edge
      g.bar('paint', P(cabR, 5, sd), P(cabR, 6, sd), 0.05);                                     // the back of the side glass
      // door lines and a handle, a hair proud of the side
      for (const dx of S.door) {
        const s = at(dx);
        for (let i = 2; i < 4; i++) g.bar('trim', [dx, s.p[i][0] + (i === 2 ? 0.02 : 0), (s.p[i][1] + 0.003) * sd], [dx, s.p[i + 1][0], (s.p[i + 1][1] + 0.003) * sd], 0.016);
      }
      for (let i = 0; i + 1 < S.door.length; i++) {                                              // a handle on each door
        const hx = S.door[i] + 0.2, hy = f.belt(hx) - 0.1;
        g.box('trim', hx, hy, (B.halfAt(hx, hy) + 0.004) * sd, 0.15, 0.035, 0.02);
      }
      // the sill between the wheels
      const x0 = -S.wheelX + S.archR + 0.05, x1 = S.wheelX - S.archR - 0.05, sy = f.bottom(0) + 0.045;
      g.box('trim', (x0 + x1) / 2, sy, (B.halfAt(0, sy) + 0.004) * sd, x1 - x0, 0.09, 0.03);
      // a door mirror on a short stalk out of the top of the door, just behind the windscreen
      const mx = S.mirror, my = f.belt(mx) + 0.025, mz = B.halfAt(mx, my);
      const tip = [mx - 0.02, my + 0.055, (mz + 0.085) * sd];
      g.bar('trim', [mx, my - 0.01, (mz - 0.02) * sd], tip, 0.032);
      g.box('paint', tip[0] - 0.005, tip[1] + 0.02, tip[2] + sd * 0.055, 0.1, 0.095, 0.15);
      g.box('glass', tip[0] - 0.058, tip[1] + 0.02, tip[2] + sd * 0.055, 0.012, 0.072, 0.12);
    }
    // the scuttle at the foot of the windscreen
    g.box('trim', S.screen[1] + 0.03, B.topAt(S.screen[1] + 0.03, 0) + 0.006, 0, 0.08, 0.02, f.width(S.screen[1]) * 1.3);
    g.tag = '';
  }

  /* ---------- Placing details on the body ----------
     A piece on the nose (end 1) or the tail (end -1): a box from z0 to z1 across the car, h tall at height y, d deep,
     its face standing `out` proud of the body and turned to lie along the surface there (both across and up). */
  function endPiece(B, key, end, y, h, z0, z1, d, out) {
    const at = (yy, zz) => (end > 0 ? B.frontAt(yy, Math.abs(zz)) : B.rearAt(yy, Math.abs(zz)));
    const w = z1 - z0, zc = (z0 + z1) / 2, xa = at(y, z0), xb = at(y, z1), xc = at(y, zc);
    const xm = end > 0 ? Math.max(xc, (xa + xb) / 2) : Math.min(xc, (xa + xb) / 2);
    const ry = Math.atan2(xb - xa, w), rz = Math.atan2(-(at(y + h / 2, zc) - at(y - h / 2, zc)), h);
    B.geo.box(key, xm + end * (out - d / 2), y, zc, d, h, w, rz, ry);
  }
  /* The same, centred at z and w wide; both = a pair, at z and -z. */
  function endBox(B, key, end, y, z, h, w, d, out, both) {
    for (const sd of both ? [-1, 1] : [1]) endPiece(B, key, end, y, h, sd * z - w / 2, sd * z + w / 2, d, out);
  }
  /* A band right across an end, in n pieces that follow its curve (a bumper, a light bar). */
  function endBand(B, key, end, y, h, half, n, d, out) {
    const step = half * 2 / n;
    for (let i = 0; i < n; i++) endPiece(B, key, end, y, h, -half + i * step - 0.002, -half + (i + 1) * step + 0.002, d, out);
  }
  /* A round lamp on an end: a rim (rimKey) round a lens (key), r across, set d into the body. both: a pair. */
  function endRound(B, key, end, y, z, r, d, out, rimKey, both) {
    for (const sd of both ? [-1, 1] : [1]) {
      const zz = sd * z, x = end > 0 ? Math.max(B.frontAt(y, Math.abs(zz) - r), B.frontAt(y, Math.abs(zz) + r)) : Math.min(B.rearAt(y, Math.abs(zz) - r), B.rearAt(y, Math.abs(zz) + r));
      const pts = [[0.001, -d, rimKey], [r, -d, rimKey], [r, out, rimKey], [r * 0.78, out, key], [0.001, out + 0.004, key]];
      const o = end > 0 ? pts : pts.map((p, i) => [p[0], -p[1], i > 0 ? pts[i - 1][2] : p[2]]).reverse();
      B.geo.lathe('x', x, y, zz, o, 12);
    }
  }
  /* An exhaust tip out of the tail at (y, z), radius r: a chrome pipe with a dark bore. */
  function pipeTip(B, y, z, r, key) {
    const x = B.rearAt(y, Math.abs(z) + r), k = r / 0.058;
    B.geo.lathe('x', x, y, z, [[0.035 * k, 0.06, 'grille'], [0.035 * k, -0.06, key || 'chrome'], [r, -0.07, key || 'chrome'], [r, 0.12, key || 'chrome']], 10);
  }
  /* A piece on each side at x (len long, h tall at height y), its face `out` proud of the side and turned along it. */
  function sideBox(B, key, x, y, h, len, d, out) {
    const za = B.halfAt(x - len / 2, y), zb = B.halfAt(x + len / 2, y), zc = Math.max(B.halfAt(x, y), (za + zb) / 2), ry = Math.atan2(zb - za, len);
    for (const sd of [-1, 1]) B.geo.box(key, x, y, sd * (zc + out - d / 2), len, h, d, 0, -sd * ry);
  }
  /* Shut lines round a boot lid or a bonnet: across at x0 and x1 and along both sides at z, on the surface. */
  function lidLines(B, x0, x1, z) {
    const g = B.geo, on = (x, zz) => [x, B.topAt(x, zz) + 0.004, zz], N = 4;
    for (const x of [x0, x1]) for (let i = 0; i < N; i++) g.bar('trim', on(x, -z + 2 * z * i / N), on(x, -z + 2 * z * (i + 1) / N), 0.014);
    for (const sd of [-1, 1]) for (let i = 0; i < N; i++) g.bar('trim', on(x0 + (x1 - x0) * i / N, sd * z), on(x0 + (x1 - x0) * (i + 1) / N, sd * z), 0.014);
  }

  /* ---------- Body kits ----------
     Each kit's level is its base: 1 a lip and side skirts (Street kits), 2 wide arches and an intercooler too (Amateur
     kits), 3 the Pro wide body (Pro and Top kits). Each adds its own look on top. front: the lip ('lip' by default),
     'splitter' or 'chin'. spoiler: a ducktail { len, h } on the tail panel. wing: one of WINGS. A kit that brings a
     spoiler or a wing replaces the model's stock spoiler, unless a Street kit meets a model whose stock one is a wing. */
  const KITS = {
    stock: { level: 0 },
    street: { level: 1, spoiler: { len: 0.32, h: 0.11 } },
    rally: { level: 1, mud: true, spots: true, roofVent: true },
    trackday: { level: 1, hooks: true, pins: true, spoiler: { len: 0.32, h: 0.085 } },
    clean: { level: 1, painted: true, spoiler: { len: 0.4, h: 0.13 }, sunStrip: true },
    drift: { level: 2, cooler: true, wing: 'gt' },
    twinturbo: { level: 2, turbos: true, vents: true, sideExhaust: true, spoiler: { len: 0.34, h: 0.09 }, wing: 'low' },
    boosted: { level: 2, cooler: true, blower: true, wing: 'lipwing' },
    pro: { level: 3, cooler: true, canards: 1, hoodScoop: 'pro', roofScoop: true, diffuser: 'pro', wing: 'pro' },
    widebody: { level: 3, cooler: true, bolts: true, hoodScoop: 'carbon', skirtFins: true, spoiler: { len: 0.4, h: 0.12 }, wing: 'wide' },
    timeattack: { level: 3, cooler: true, front: 'splitter', canards: 2, louvres: true, diffuser: 'big', wing: 'twin' },
    kaido: { level: 3, cooler: true, front: 'chin', boxy: true, hoodScoop: 'kaido', pipes: true, wing: 'kaido' },
  };
  const KIT_LEVEL = Object.fromEntries(Object.keys(KITS).map((k) => [k, KITS[k].level]));
  /* Wings: top is the blade's top above the roof (null: just above the tail panel, `deck` higher); chord and t the
     blade's depth and thickness; span past the body's width; aoa its angle, front edge down; plates its end plates
     [length, height, key]; flap a second element. */
  const WINGS = {
    gt: { top: 0, chord: 0.48, t: 0.07, span: 0.06, aoa: 0.17 },
    low: { top: 0, chord: 0.34, t: 0.06, span: -0.06, aoa: 0.15 },
    lipwing: { deck: 0.16, chord: 0.28, t: 0.05, span: -0.12, aoa: 0.12 },
    pro: { top: 0.12, chord: 0.6, t: 0.08, span: 0.26, aoa: 0.17, plates: [0.66, 0.28, 'paint'] },
    wide: { top: 0.12, chord: 0.55, t: 0.075, span: 0.26, aoa: 0.17, plates: [0.62, 0.27, 'paint'] },
    twin: { top: 0.06, chord: 0.8, t: 0.08, span: 0.42, aoa: 0.14, plates: [0.98, 0.56, 'paint'], flap: { chord: 0.46, t: 0.06, dx: -0.32, dy: 0.2, aoa: 0.44 } },
    kaido: { top: 0.9, chord: 0.78, t: 0.08, span: 0.24, aoa: 0.21, plates: [0.82, 0.36, 'paint'] },
    // the models' own wings (stock)
    sky: { deck: 0.17, chord: 0.3, t: 0.05, span: -0.25, aoa: 0.1 },
    shogun: { deck: 0.3, chord: 0.42, t: 0.06, span: 0, aoa: 0.12, plates: [0.46, 0.16, 'paint'] },
    raijin: { deck: 0.24, chord: 0.4, t: 0.06, span: -0.1, aoa: 0.12 },
    kaiju: { top: -0.04, chord: 0.5, t: 0.07, span: 0.1, aoa: 0.15, plates: [0.55, 0.22, 'carbon'] },
  };

  function fitKit(B, kitId) {
    const K = KITS[kitId], g = B.geo, S = B.shape, lvl = K.level, s = B.scale;
    const out = kitId === 'widebody' ? 0.3 : kitId === 'kaido' ? 0.26 : lvl >= 3 ? 0.19 : lvl >= 2 ? 0.12 : 0;
    B.track = out ? out - 0.035 : 0;                                                          // the wheels move out with the arches
    // front, sides and arches
    g.tag = 'front';
    if (K.front === 'splitter') splitter(B);
    else if (K.front === 'chin') chin(B);
    else if (lvl >= 1) lip(B, K.painted ? 'paint' : 'carbon', (lvl >= 3 ? 0.15 : lvl >= 2 ? 0.1 : K.painted ? 0.07 : 0.1) * s, 0.055);
    g.tag = 'skirts';
    if (lvl >= 1) skirts(B, K.painted ? 'paint' : 'carbon', out ? out * 0.7 : 0.05, K.skirtFins);
    g.tag = 'arches';
    if (lvl >= 2) {
      if (K.boxy) flares(B, 'paint', out, 0.19, { boxy: true, rivets: true });
      else flares(B, 'paint', out, 0.11, { bolts: K.bolts });
    }
    g.tag = 'bumper';
    if (K.cooler) cooler(B);
    if (K.vents) vents(B);
    if (K.spots) spotlights(B);
    if (K.hooks) towHooks(B);
    if (K.canards) canards(B, K.canards);
    if (K.mud) { g.tag = 'mud flaps'; mudFlaps(B); }
    // the bonnet and the roof
    g.tag = 'bonnet';
    const hx = (B.hood[0] + B.hood[1]) / 2, hl = B.hood[1] - B.hood[0];
    if (K.pins) pins(B);
    const ex = B.engine ? (B.engine[0] + B.engine[1]) / 2 : hx, el = B.engine ? B.engine[1] - B.engine[0] : hl;   // a mid-engined car: on the engine cover
    // a mid-engined car (an engine cover behind the cabin) has its own versions of the Twin Turbo and Boosted kits:
    // what shows is how the air gets in, not the turbos or the blower
    if (K.turbos) { if (B.engine) { earScoops(B); louvredCover(B); } else turbos(B, ex); }
    if (K.blower) { if (B.engine) { snorkel(B); trumpets(B); } else blower(B, ex, el); }
    if (K.louvres) louvres(B);
    if (K.hoodScoop === 'pro') scoop(B, 'paint', B.hood[0], B.hood[0] + Math.min(0.52, hl), 0.34 * s, 0.11, 0.8);
    if (K.hoodScoop === 'carbon') scoop(B, 'carbon', B.hood[0] + 0.05, B.hood[0] + 0.05 + Math.min(0.46, hl), 0.26 * s, 0.15, 0.8);
    if (K.hoodScoop === 'kaido') scoop(B, 'paint', B.hood[0], B.hood[0] + Math.min(0.62, hl), 0.4 * s, 0.22, 0.35);
    if (K.sunStrip) sunStrip(B);
    g.tag = 'roof';
    if (K.roofScoop) scoop(B, 'paint', B.roofX - 0.25, B.roofX + 0.18, 0.2 * s, 0.1, 0.8);
    if (K.roofVent) scoop(B, 'carbon', B.roofX - 0.18, B.roofX + 0.14, 0.15 * s, 0.055, 0.8);
    // the tail
    g.tag = 'tail';
    if (K.diffuser) diffuser(B, K.diffuser);
    if (K.sideExhaust && !B.engine) sideExhausts(B);
    if (K.turbos && B.engine) for (const z of [-0.17, 0.17]) pipeTip(B, B.exhaust.y, z * B.scale, 0.085);   // two big turbo tips in place of the car's own
    if (K.pipes) kaidoPipes(B);
    g.tag = 'spoiler';
    const stock = S.spoiler, kitHas = !!(K.spoiler || K.wing), keepStock = stock && (!kitHas || (lvl === 1 && stock.kind === 'wing'));
    if (keepStock) { if (stock.kind === 'wing') wing(B, WINGS[stock.wing], stock.key || 'paint'); else ducktail(B, 'paint', stock.len, stock.h); }
    if (K.spoiler && !(keepStock && stock.kind === 'wing')) ducktail(B, kitId === 'widebody' ? 'carbon' : 'paint', K.spoiler.len, K.spoiler.h);
    if (K.wing) { g.tag = 'wing'; wing(B, WINGS[K.wing], 'carbon'); }
    g.tag = '';
  }

  /* A front lip that follows the nose: its top tucked up under the bumper, its edge standing out ahead of it and
     wrapping round the corners. Starts just ahead of the front wheels. */
  function lip(B, key, out, deep) {
    const f = B.f, F = B.front, x0 = B.noseStart, low = f.bottom(F) - deep - 0.01;
    const secs = [];
    for (const x of [x0, x0 + (F - x0) * 0.4, x0 + (F - x0) * 0.75, F, F + out * 0.55, F + out]) {
      const t = clamp((x - x0) / (F - x0), 0, 1);
      let hw = x <= F ? f.width(x) - 0.05 + out * 0.45 * t : f.width(F) - 0.05 + out * 0.45 - (x - F) / out * (x >= F + out - 1e-6 ? 0.18 : 0.04);
      const top = x <= F ? Math.max(B.bottomAt(x, 0) + 0.015, low + 0.03) : low + 0.03;
      const bot = x <= F ? Math.min(low, B.bottomAt(x, 0) - 0.005) : low;
      secs.push({ x, p: edgeOutline(bot, top, hw) });
    }
    B.geo.loft(key, secs);
  }
  /* A closed outline across the car from y0 to y1 and out to hw, its outer bottom corners chamfered. */
  const edgeOutline = (y0, y1, hw, c) => { c = c == null ? 0.02 : c; return [[y0, -hw + c], [y0, hw - c], [y0 + c, hw], [y1, hw], [y1, -hw], [y0 + c, -hw]]; };
  /* Time Attack: a deep splitter, a carbon air dam under the bumper with a wide blade under it reaching well ahead of
     the nose, held up by two struts from the bumper. */
  function splitter(B) {
    const g = B.geo, f = B.f, F = B.front, s = B.scale, x0 = B.noseStart;
    lip(B, 'carbon', 0.06 * s, 0.1);
    const y1 = f.bottom(F) - 0.1, y0 = y1 - 0.035, wF = f.width(F) + 0.12 * s;
    g.plate('carbon', [[x0 + 0.04, -(f.width(x0) + 0.04)], [F, -wF], [F + 0.22 * s, -(wF - 0.04)], [F + 0.32 * s, -(wF - 0.2 * s)],
      [F + 0.32 * s, wF - 0.2 * s], [F + 0.22 * s, wF - 0.04], [F, wF], [x0 + 0.04, f.width(x0) + 0.04]], y0, y1 + 0.01);
    for (const sd of [-1, 1]) {
      const z = sd * 0.32 * s, y = f.bottom(F) + 0.1;
      g.bar('carbon', [F + 0.2 * s, y1, z], [B.frontAt(y, z) - 0.02, y, z], 0.03);
    }
  }
  /* Kaido: a long chin spoiler in the body colour, out of the bottom of the bumper and angled down and forward. */
  function chin(B) {
    const f = B.f, F = B.front, s = B.scale, x0 = B.noseStart, out = 0.5 * s, yF = f.bottom(F) - 0.09, drop = Math.tan(0.2);
    const secs = [];
    for (const x of [x0, x0 + (F - x0) * 0.5, F, F + out * 0.5, F + out * 0.9, F + out]) {
      const t = clamp((x - x0) / (F - x0), 0, 1), d = Math.max(0, x - F);
      const low = yF - d * drop, top = x <= F ? Math.max(B.bottomAt(x, 0) + 0.015, low + 0.05) : low + 0.05;
      const bot = x <= F ? Math.min(low, B.bottomAt(x, 0) - 0.005) : low;
      const hw = x <= F ? f.width(x) - 0.05 + 0.04 * t : f.width(F) - 0.01 - (x >= F + out - 1e-6 ? 0.2 : x > F + out * 0.6 ? 0.06 : 0);
      secs.push({ x, p: edgeOutline(bot, top, hw, 0.015) });
    }
    B.geo.loft('paint', secs);
  }
  /* Side skirts along the sills between the wheels, standing `out` proud; fins: two small fins on each. */
  function skirts(B, key, out, fins) {
    const g = B.geo, f = B.f;
    const xa = -B.wheelX + B.shape.archR + 0.02, xb = B.wheelX - B.shape.archR - 0.02;
    for (const sd of [-1, 1]) {
      const secs = [];
      for (const x of [xa, xa + 0.06, (xa + xb) / 2, xb - 0.06, xb]) {
        const yb = f.bottom(x), w = B.halfAt(x, yb + 0.12), end = x === xa || x === xb;
        const o = end ? out * 0.6 : out;
        const pts = [[yb - 0.025, w - 0.14], [yb - 0.025, w + o - 0.025], [yb, w + o], [yb + 0.11, w + 0.01], [yb + 0.13, w - 0.02], [yb + 0.13, w - 0.14]];
        secs.push({ x, p: pts.map((q) => [q[0], q[1] * sd]) });
      }
      g.loft(key, secs);
      if (fins) for (const fx of [-0.3, 0.3]) {
        const x = fx * (xb - xa) + (xa + xb) / 2, yb = f.bottom(x), w = B.halfAt(x, yb + 0.12);
        g.box('carbon', x, yb + 0.05, sd * (w + out - 0.01), 0.05, 0.15, 0.08);
      }
    }
  }
  /* Flares over the wheel arches: a band round each arch, standing `out` proud of the fender and `tall` up the body.
     o.bolts: bolt heads round it. o.boxy: kaido overfenders, flat faced and square edged in five straight pieces. */
  function flares(B, key, out, tall, o) {
    const g = B.geo, n = o.boxy ? 5 : 8;
    for (const ar of B.arches) {
      for (const sd of [-1, 1]) {
        const ang = (i) => Math.PI * (0.04 + 0.92 * i / n);
        const pt = (i, r, z) => [ar.x - Math.cos(ang(i)) * r, ar.y + Math.sin(ang(i)) * r, z * sd];
        const z0 = B.f.width(ar.x) - 0.03, z1 = ar.z + out, zt = o.boxy ? z1 - 0.015 : z1 - out * 0.3, r0 = ar.r - 0.015, r1 = ar.r + tall;
        const b0 = g.begin('flare', false);
        for (let i = 0; i < n; i++) {
          const am = (ang(i) + ang(i + 1)) / 2, rad = [-Math.cos(am), Math.sin(am), 0];
          g.quadOut(key, pt(i, r0, z1), pt(i + 1, r0, z1), pt(i + 1, r1, zt), pt(i, r1, zt), [rad[0] * 0.3, rad[1] * 0.3, sd]);          // the face
          g.quadOut(key, pt(i, r1, zt), pt(i + 1, r1, zt), pt(i + 1, r1 + 0.03, z0), pt(i, r1 + 0.03, z0), [rad[0], rad[1], sd * 0.3]);  // back to the body
          g.quadOut(key, pt(i, r0, z0), pt(i + 1, r0, z0), pt(i + 1, r0, z1), pt(i, r0, z1), [-rad[0], -rad[1], 0]);                    // the lip inside the arch
        }
        g.quadOut(key, pt(0, r0, z0), pt(0, r0, z1), pt(0, r1, zt), pt(0, r1 + 0.03, z0), [-1, -0.2, 0]);                              // the two ends
        g.quadOut(key, pt(n, r0, z1), pt(n, r0, z0), pt(n, r1 + 0.03, z0), pt(n, r1, zt), [1, -0.2, 0]);
        g.end(b0);
        // bolt heads (widebody) or rivets (kaido) round the face
        if (o.bolts || o.rivets) for (let i = 1; i < (o.rivets ? 2 * n : n); i++) {
          const a = Math.PI * (0.04 + 0.92 * i / (o.rivets ? 2 * n : n)), r = (r0 + r1) / 2, q = [ar.x - Math.cos(a) * r, ar.y + Math.sin(a) * r, sd * ((z1 + zt) / 2 + 0.006)];
          g.box('chrome', q[0], q[1], q[2], o.rivets ? 0.03 : 0.045, o.rivets ? 0.03 : 0.045, 0.03, -a);
        }
      }
    }
  }
  /* A front-mount intercooler, set into a bigger opening in the bumper. */
  function cooler(B) {
    const g = B.geo, f = B.f, F = B.front, y = f.bottom(F) + 0.105, half = f.width(F) - 0.19, x = B.frontAt(y, half);
    g.box('grille', x - 0.03, y, 0, 0.1, 0.17, half * 2 + 0.12);
    g.box('cooler', x + 0.005, y, 0, 0.05, 0.12, half * 2);
    for (let k = -3; k <= 3; k++) g.box('metal', x + 0.032, y, k * half / 3.5, 0.012, 0.12, 0.014);
    for (const sd of [-1, 1]) g.box('metal', x + 0.008, y, sd * (half + 0.02), 0.06, 0.14, 0.04);
  }
  /* Twin Turbo: a vented bumper, three dark slots across the nose. */
  function vents(B) {
    const g = B.geo, f = B.f, F = B.front, y0 = f.bottom(F) + 0.06, half = f.width(F) * 0.62;
    for (let k = 0; k < 3; k++) {
      const y = y0 + k * 0.07, x = B.frontAt(y, half);
      g.box('grille', x - 0.012, y, 0, 0.04, 0.04, half * 2);
    }
  }
  /* Rally: four round spotlights on a bar across the front of the bumper. */
  function spotlights(B) {
    const g = B.geo, f = B.f, F = B.front, s = B.scale, y = f.bottom(F) + 0.11, zs = [-0.48, -0.17, 0.17, 0.48].map((z) => z * s);
    const xb = Math.max(B.frontAt(y, 0), B.frontAt(y, 0.48 * s)) + 0.07;
    g.bar('trim', [xb, y, -0.56 * s], [xb, y, 0.56 * s], 0.035);
    for (const sd of [-1, 1]) g.bar('trim', [xb, y, sd * 0.3 * s], [B.frontAt(y, 0.3 * s) - 0.02, y, sd * 0.3 * s], 0.03);
    for (const z of zs) {
      const r = 0.085 * s, cy = y + r + 0.03;
      g.box('trim', xb, y + 0.03, z, 0.03, 0.06, 0.03);
      g.lathe('x', xb, cy, z, [[0.001, -0.05, 'trim'], [r * 0.75, -0.05, 'trim'], [r, 0.015, 'chrome'], [r, 0.03, 'chrome'], [r * 0.82, 0.03, 'spot'], [0.001, 0.03, 'spot']], 10);
    }
  }
  /* Track Day: red tow hooks out of the front and rear bumpers. */
  function towHooks(B) {
    const g = B.geo, f = B.f, s = B.scale;
    const hook = (x0, dir, y, z) => {
      g.bar('red', [x0 - dir * 0.03, y, z], [x0 + dir * 0.09, y, z], 0.045);
      g.bar('red', [x0 + dir * 0.09, y - 0.02, z], [x0 + dir * 0.09, y + 0.1, z], 0.035);
      g.bar('red', [x0 + dir * 0.09, y + 0.1, z], [x0 + dir * 0.02, y + 0.1, z], 0.03);
    };
    const yf = f.bottom(B.front) + 0.06, yr = f.bottom(B.rear) + 0.06;
    hook(B.frontAt(yf, 0.3 * s), 1, yf, -0.3 * s);
    hook(B.rearAt(yr, 0.3 * s), -1, yr, 0.3 * s);
  }
  /* Pro and Time Attack: canards on the front corners, ahead of the arches. rows: 1 or 2 a side. */
  function canards(B, rows) {
    const g = B.geo, f = B.f, F = B.front, s = B.scale;
    for (let r = 0; r < rows; r++) {
      const y = f.bottom(F) + 0.2 - r * 0.11, xf = F - 0.04 - r * 0.03, xb = Math.max(B.noseStart, F - 0.3);
      for (const sd of [-1, 1]) {
        const zf = B.halfAt(xf, y) - 0.012, zb = B.halfAt(xb, y + 0.05) - 0.012, reach = (0.13 - r * 0.02) * s;
        g.slab('carbon', [[xf, y, zf * sd], [xb, y + 0.05, zb * sd], [xb + 0.02, y + 0.08, (zb + reach) * sd], [xf - 0.08, y + 0.02, (zf + reach * 0.9) * sd]], 0.022);
      }
    }
  }
  /* Rally: mud flaps behind every wheel, hanging from the underside, inside the line of the arch. */
  function mudFlaps(B) {
    const g = B.geo, s = B.scale;
    for (const wc of [B.wheelX, -B.wheelX]) {
      const x = wc - B.shape.archR - 0.025, top = B.bottomAt(x, B.wheelZ) + 0.03;
      for (const sd of [-1, 1]) g.box('rubber', x, (top + 0.08) / 2, sd * (B.wheelZ + B.track), 0.022, top - 0.08, 0.3 * s);
    }
  }
  /* Track Day: two bonnet pins near the front of the bonnet. */
  function pins(B) {
    const g = B.geo, s = B.scale, x = Math.min(B.front - 0.17, B.hood[1] + 0.3);
    for (const sd of [-1, 1]) {
      const z = sd * 0.3 * s, y = B.topAt(x, z);
      g.lathe('y', x, y, z, [[0.001, -0.02, 'chrome'], [0.045, -0.02, 'chrome'], [0.045, 0.012, 'chrome'], [0.001, 0.012, 'chrome']], 10);
      g.bar('chrome', [x, y + 0.012, z], [x - 0.07, y + 0.006, z], 0.012);
    }
  }
  /* A dark patch that follows the surface (a hole in the bonnet, a sun strip): x0..x1 along the car, z0..z1 across. */
  function patch(B, key, x0, x1, z0, z1, lift) {
    const secs = [];
    for (let i = 0; i <= 3; i++) {
      const x = x0 + (x1 - x0) * i / 3, zs = [0, 0.25, 0.5, 0.75, 1].map((t) => z0 + (z1 - z0) * t);
      secs.push({ x, p: zs.map((z) => [B.topAt(x, z) - 0.015, z]).concat(zs.slice().reverse().map((z) => [B.topAt(x, z) + lift, z])) });
    }
    B.geo.loft(key, secs);
  }
  /* Twin Turbo: two turbos poking up through holes in the bonnet: the snail housing lying across the car, its
     inlet, and a chrome intake trumpet on top. */
  function turbos(B, x) {
    const g = B.geo, s = B.scale, r = 0.136 * s;
    for (const sd of [-1, 1]) {
      const z = sd * 0.4 * B.W, y = B.topAt(x, z);
      patch(B, 'grille', x - r * 1.25, x + r * 1.25, z - r * 1.25, z + r * 1.25, 0.004);
      g.tube('metal', [x, y + r * 0.4, z - r * 0.55], [x, y + r * 0.4, z + r * 0.55], r, 12);
      g.tube('metal', [x, y + r * 0.4, z + r * 0.5], [x, y + r * 0.4, z + r * 0.85], r * 0.55, 10, 'grille');
      g.lathe('y', x, y + r * 1.3, z, [[0.001, 0, 'chrome'], [r * 0.48, 0, 'chrome'], [r * 0.8, r * 0.9, 'chrome'], [r * 0.64, r * 0.9, 'grille'], [r * 0.4, r * 0.2, 'grille'], [0.001, r * 0.2, 'grille']], 12);
    }
  }
  /* Boosted: a supercharger through the bonnet: the ribbed blower case on its manifold, the drive pulley and belt at
     the front, and a chrome scoop on top. Set along the slope of the bonnet. */
  function blower(B, x, hl) {
    const g = B.geo, s = B.scale, L = Math.min(0.62, hl * 0.62) * s, a = B.slopeAt(x), y0 = B.topAt(x, 0), c = Math.cos(a), sn = Math.sin(a);
    const P = (dx, dy) => [x + dx * c - dy * sn, y0 + dx * sn + dy * c];
    patch(B, 'grille', x - L / 2 - 0.06, x + L / 2 + 0.06, -0.24 * s, 0.24 * s, 0.004);
    let q = P(0, 0.035); g.box('carbon', q[0], q[1], 0, L, 0.09, 0.38 * s, a);                        // the manifold
    q = P(0, 0.16); g.box('metal', q[0], q[1], 0, L, 0.2, 0.32 * s, a);                               // the blower case
    for (let k = 0; k < 5; k++) { q = P(-L / 2 + 0.06 + k * (L - 0.12) / 4, 0.265); g.box('cooler', q[0], q[1], 0, 0.035, 0.035, 0.3 * s, a); }   // ribs
    q = P(L / 2 + 0.03, 0.15); g.tube('carbon', [q[0] - 0.03, q[1], 0.07], [q[0] + 0.03, q[1], 0.07], 0.09, 12);   // the pulley
    const b1 = P(L / 2 + 0.045, 0.12), b2 = P(L / 2 + 0.045, -0.04); g.bar('rubber', [b1[0], b1[1], 0.07], [b2[0], b2[1], 0.07], 0.05);   // its belt
    q = P(0.04, 0.33); g.box('chrome', q[0], q[1], 0, L * 0.5, 0.15, 0.26 * s, a);                    // the scoop on top
    q = P(0.04 + L * 0.25 + 0.004, 0.33); g.box('grille', q[0], q[1], 0, 0.012, 0.11, 0.21 * s, a);   // its mouth
  }
  /* Time Attack: louvred vents on each side of the bonnet: a dark opening with carbon slats across it. */
  function louvres(B) {
    const g = B.geo, s = B.scale, x0 = B.hood[0] + 0.12, x1 = Math.min(B.hood[1], x0 + 0.36);
    for (const sd of [-1, 1]) {
      const z0 = sd * 0.3 * s, z1 = sd * 0.52 * s;
      patch(B, 'grille', x0, x1, Math.min(z0, z1), Math.max(z0, z1), 0.004);
      for (let k = 0; k < 4; k++) {
        const x = x0 + 0.04 + k * (x1 - x0 - 0.08) / 3;
        g.bar('carbon', [x, B.topAt(x, z0) + 0.012, z0], [x, B.topAt(x, z1) + 0.012, z1], 0.024);
      }
    }
  }
  /* A scoop on the bonnet or the roof facing forward: low at the back, rising to an open mouth at the front.
     rise < 1 makes it climb quickly (boxy). */
  function scoop(B, key, x0, x1, hw, h, rise, zc) {
    zc = zc || 0;
    const g = B.geo, hi = (x) => Math.max(B.topAt(x, zc - hw), B.topAt(x, zc), B.topAt(x, zc + hw));   // its base, on the highest point under it
    const top1 = hi(x1) + h, base0 = hi(x0) + 0.006, secs = [], N = 4;
    for (let i = 0; i <= N; i++) {
      const x = x0 + (x1 - x0) * i / N, w = hw * (0.8 + 0.2 * i / N);
      const top = Math.max(base0 + (top1 - base0) * Math.pow(i / N, rise), hi(x) + 0.006);
      secs.push({ x, p: [[B.topAt(x, zc - w) - 0.02, zc - w], [B.topAt(x, zc) - 0.02, zc], [B.topAt(x, zc + w) - 0.02, zc + w], [top - 0.02, zc + w - 0.004], [top, zc + w - 0.035], [top, zc - w + 0.035], [top - 0.02, zc - w + 0.004]] });
    }
    g.loft(key, secs);
    const by = hi(x1), mh = top1 - by;
    g.box('grille', x1 + 0.004, by + mh * 0.48, zc, 0.012, mh * 0.6, hw * 1.55);
  }
  /* Twin Turbo, mid-engined: a carbon scoop on top of each rear fender, behind the rear glass, its mouth facing forward. */
  function earScoops(B) {
    const s = B.scale, x1 = B.shape.rear[0] - 0.05, x0 = x1 - 0.5 * s, hw = 0.11 * s;
    for (const sd of [-1, 1]) scoop(B, 'carbon', x0, x1, hw, 0.15, 0.45, sd * (B.f.width(x1) - 0.2 * s));
  }
  /* Twin Turbo, mid-engined: the engine cover opened up with carbon slats across it. */
  function louvredCover(B) {
    const g = B.geo, s = B.scale, x0 = B.engine[0] + 0.05, x1 = B.engine[1] - 0.05, z = 0.42 * s;
    patch(B, 'grille', x0, x1, -z, z, 0.004);
    for (let k = 0; k < 6; k++) {
      const x = x0 + 0.04 + k * (x1 - x0 - 0.08) / 5, on = (zz) => [x, B.topAt(x, zz) + 0.012, zz];
      for (let i = 0; i < 4; i++) g.bar('carbon', on(-z + 2 * z * i / 4), on(-z + 2 * z * (i + 1) / 4), 0.026);
    }
  }
  /* Boosted, mid-engined: a chrome snorkel from the roof, its mouth facing forward, running back over the rear glass
     down to the engine cover. */
  function snorkel(B) {
    const S = B.shape, s = B.scale, hw0 = 0.2 * s, xm = B.roofX + 0.08, xr = S.rear[1], xe = B.engine[1], hy = B.roofY + 0.24;
    const tops = [[xm, hy], [xr, hy - 0.02], [(xr + S.rear[0]) / 2, B.topAt((xr + S.rear[0]) / 2, 0) + 0.2], [S.rear[0], B.topAt(S.rear[0], 0) + 0.15], [xe + 0.06, B.topAt(xe + 0.06, 0) + 0.11], [xe - 0.04, B.topAt(xe - 0.04, 0) + 0.03]];
    const secs = tops.map(([x, t], i) => {
      const w = hw0 * (1 - 0.25 * i / (tops.length - 1)), y = (z) => B.topAt(x, z) - 0.02;
      return { x, p: [[y(-w), -w], [y(0), 0], [y(w), w], [t - 0.03, w - 0.004], [t, w - 0.04], [t, -w + 0.04], [t - 0.03, -w + 0.004]] };
    });
    B.geo.loft('chrome', secs);
    const by = B.topAt(xm, 0);
    B.geo.box('grille', xm + 0.004, (by + hy) / 2 + 0.01, 0, 0.012, (hy - by) * 0.66, hw0 * 1.6);   // its mouth
  }
  /* Boosted, mid-engined: chrome intake trumpets showing through a dark opening in the engine cover. */
  function trumpets(B) {
    const s = B.scale, x0 = B.engine[0] + 0.1, x1 = B.engine[1] - 0.12, z = 0.3 * s;
    patch(B, 'grille', x0, x1, -z, z, 0.004);
    for (let i = 0; i < 3; i++) for (const zz of [-0.13 * s, 0.13 * s]) {
      const x = x0 + (x1 - x0) * (i + 0.5) / 3, y = B.topAt(x, zz) - 0.03, r = 0.05 * s;
      B.geo.lathe('y', x, y, zz, [[0.001, 0, 'chrome'], [r * 0.8, 0, 'chrome'], [r * 0.8, 0.07, 'chrome'], [r * 1.25, 0.12, 'chrome'], [r * 0.95, 0.12, 'grille'], [r * 0.6, 0.05, 'grille'], [0.001, 0.05, 'grille']], 10);
    }
  }
  /* Clean: a sun strip across the top of the windscreen. */
  function sunStrip(B) {
    const x0 = B.shape.screen[0] + 0.01, hw = B.f.width(x0) * B.shape.roof - 0.1;
    patch(B, 'grille', x0, x0 + 0.16, -hw, hw, 0.004);
  }
  /* Pro and Time Attack: fins under the tail, behind the rear wheels (big: deeper, reaching out behind the bumper). */
  function diffuser(B, kind) {
    const g = B.geo, R = B.rear, xs = B.tailStart, big = kind === 'big';
    const ext = big ? 0.18 : 0.03, yLow = big ? 0.15 : 0.21, zs = (big ? [-0.75, -0.25, 0.25, 0.75] : [-0.55, 0, 0.55]).map((z) => z * 0.62 * B.W);
    for (const z of zs) {
      const pts = [];
      for (let i = 0; i <= 4; i++) { const x = xs + (R - xs) * i / 4; pts.push([x, B.bottomAt(x, z) + 0.03]); }
      if (big) pts.push([R - ext, B.bottomAt(R, z) + 0.03]);
      pts.push([R - ext, yLow], [xs + 0.12, B.bottomAt(xs + 0.12, z) - 0.01]);
      g.prism('carbon', pts.reverse(), z - 0.02, z + 0.02);
    }
    if (big) g.plate('carbon', [[R + 0.05, -0.8 * B.W], [R - ext, -0.8 * B.W], [R - ext, 0.8 * B.W], [R + 0.05, 0.8 * B.W]], yLow, yLow + 0.03);
  }
  /* Twin Turbo: side-exit exhausts poking out of the sills just ahead of the rear wheels. */
  function sideExhausts(B) {
    const g = B.geo, x = -B.wheelX + B.shape.archR + 0.22, y = B.f.bottom(x) + 0.075;
    for (const sd of [-1, 1]) {
      const w = B.halfAt(x, y);
      g.tube('chrome', [x, y, sd * (w - 0.08)], [x, y, sd * (w + 0.07)], 0.055, 10, 'grille');
    }
  }
  /* Kaido: two exhaust pipes out of the rear bumper, raked back and up past the roof, on brackets. */
  function kaidoPipes(B) {
    const g = B.geo, s = B.scale, lean = 0.52, y0 = B.f.bottom(B.rear) + 0.05;
    for (const sd of [-1, 1]) {
      const z = sd * 0.32 * s, xr = B.rearAt(y0, z), base = [xr - 0.13, y0, z];
      const len = (B.roofY + 0.6 - y0) / Math.cos(lean), top = [base[0] - Math.sin(lean) * len, base[1] + Math.cos(lean) * len, z];
      g.tube('chrome', [base[0] + 0.03, base[1] - 0.06, z], top, 0.075 * s, 8);
      const l2 = lean + 0.35, tip = [top[0] - Math.sin(l2) * 0.26, top[1] + Math.cos(l2) * 0.26, z];
      g.tube('chrome', [top[0] + Math.sin(l2) * 0.05, top[1] - Math.cos(l2) * 0.05, z], tip, 0.1 * s, 8, 'grille');
      g.box('trim', (xr + base[0]) / 2, y0, z, xr - base[0] + 0.06, 0.1, 0.13);
    }
  }
  /* A ducktail on the tail panel: a wedge in the body's line that kicks up towards the back and overhangs it a little. */
  function ducktail(B, key, len, h) {
    const f = B.f, R = B.rear, xe = R + 0.035, xo = R - 0.03, x0 = Math.min(B.deck[1] + 0.06, R + len);
    const peak = Math.max(B.topAt(x0, 0), B.topAt(xe, 0)) + h, y0 = B.topAt(x0, 0) + 0.006;
    const top = (x) => y0 + (peak - y0) * Math.pow((x0 - x) / (x0 - xe), 1.4);
    const sec = (x, t, under) => {
      const hw = f.width(clamp(x, R, B.front)) - 0.13, zs = [-hw, -hw / 2, 0, hw / 2, hw];
      const p = zs.map((z) => [under != null ? under : B.topAt(x, z) - 0.02, z]);
      p.push([t - 0.015, hw + 0.006], [t, hw - 0.03], [t, -hw + 0.03], [t - 0.015, -hw - 0.006]);
      return { x, p };
    };
    const secs = [0, 0.35, 0.7, 1].map((u) => { const x = x0 + (xe - x0) * u; return sec(x, Math.max(top(x), B.topAt(x, 0) + 0.006)); });
    secs.push(sec(xo, peak + 0.004, peak - 0.04));
    B.geo.loft(key, secs);
  }
  /* A wing on posts standing on the tail panel (or, for the tallest, on long posts). */
  function aerofoil(c, t) {
    return [[0.5, 0], [0.46, 0.3], [0.3, 0.5], [-0.1, 0.42], [-0.5, 0.1], [-0.5, -0.06], [-0.1, -0.36], [0.3, -0.5], [0.46, -0.32]].map((p) => [p[0] * c, p[1] * t]);
  }
  function blade(g, key, xc, yc, c, t, aoa, half) {
    const ca = Math.cos(-aoa), sa = Math.sin(-aoa);
    const pts = aerofoil(c, t).map((p) => [xc + p[0] * ca - p[1] * sa, yc + p[0] * sa + p[1] * ca]);
    g.prism(key, pts.reverse(), -half, half);
  }
  function wing(B, Wd, key) {
    const g = B.geo, s = B.scale, c = Wd.chord * s, t = Wd.t, half = B.W + Wd.span / 2 * s, px = B.deckX, xc = px - 0.05 + (B.shape.wingShift || 0) * c;   // wingShift: a hatch's blade sits further forward, over the glass
    const deckY = B.topAt(px, 0);
    const yc = Wd.deck != null ? deckY + Wd.deck : B.roofY + Wd.top - t / 2;
    blade(g, key, xc, yc, c, t, Wd.aoa, half);
    if (Wd.flap) { const F2 = Wd.flap; blade(g, key, xc + F2.dx * s, yc + F2.dy, F2.chord * s, F2.t, F2.aoa, half); }
    // posts: from the tail panel up into the blade's underside
    const pz = Math.min(0.55 * B.W, half - 0.15);
    for (const sd of [-1, 1]) {
      const z = sd * pz, yb = B.topAt(px, z), yt = yc - t * 0.25 - (px - xc) * Math.tan(Wd.aoa) + 0.005;
      const wb = Wd.deck != null ? 0.05 : 0.065;
      g.prism(key, [[px + wb, yb - 0.03], [px + wb * 0.7, yt], [px - wb * 0.7, yt], [px - wb, yb - 0.03]], z - 0.018, z + 0.018);
      g.box(key, px, yb + 0.006, z, 0.16, 0.025, 0.07, B.slopeAt(px));
    }
    if (Wd.plates) {
      const [len, h, pk] = Wd.plates, L = len * s, x1 = xc + L * 0.42, x0 = xc - L * 0.58, y1 = yc + h * (Wd.flap ? 0.55 : 0.45), y0 = yc - h * 0.55;
      const ch = Math.min(0.1, h * 0.3), prof = [[x1, y0 + ch], [x1, y1 - ch], [x1 - ch, y1], [x0 + ch * 0.5, y1], [x0, y1 - ch * 0.5], [x0, y0 + ch * 0.5], [x0 + ch * 0.5, y0], [x1 - ch, y0]];
      for (const sd of [-1, 1]) g.prism(pk, prof.slice().reverse(), sd > 0 ? half - 0.01 : -half - 0.03, sd > 0 ? half + 0.03 : -half + 0.01);
    }
  }

  /* The pop-up lamps in their raised state, as a pile of their own (null for a model without them). */
  function pods(modelId, track) {
    const S = SHAPES[modelId];
    if (!S || !S.pods) return null;
    const B = build(modelId, { track });
    const g = new Geo(track);
    S.pods(g, B);
    return g;
  }

  /* ---------- Wheels ----------
     One wheel, its outer face towards +z: a tyre with rounded shoulders and a sidewall, a rim with a lip, a barrel
     set back behind the face, a brake disc at the bottom of it, then the design: spokes, a deep dish, or a steel
     wheel with holes. def is a row of data.RIMS. */
  function wheel(def, R, W) {
    const g = new Geo(), r = def.r, h = W / 2, col = '#' + String(def.color).replace('#', '');
    const c = parseInt(col.slice(1), 16), bright = ((c >> 16 & 255) * 0.3 + (c >> 8 & 255) * 0.59 + (c & 255) * 0.11) / 255 > 0.55;
    const spoked = def.spokes > 0, dish = /dish/.test(def.id), deep = dish ? 0.15 : spoked ? 0.105 : 0.04;
    const face = spoked ? 'barrel' : col, lug = bright ? 'grille' : 'chrome';
    g.lathe('z', 0, 0, 0, [
      [0, -h + 0.03, 'tyre'], [r + 0.03, -h + 0.03, 'tyre'], [R - 0.055, -h, 'tyre'], [R, -h + 0.06, 'tyre'], [R, h - 0.06, 'tyre'],
      [R - 0.055, h, 'wall'], [r + 0.022, h - 0.012, col], [r + 0.004, h + 0.008, col], [r - 0.024, h + 0.008, face === col && !dish ? col : 'barrel'],
      [r - 0.04, h - deep, face], [spoked ? 0.21 : 0.001, h - deep, spoked ? 'disc' : face], [0.001, h - deep, face],
    ], 16);
    const zf = h - 0.012;                                                                       // the face of the spokes
    if (spoked) {
      const n = def.spokes, wide = n >= 10 ? 0.042 : n >= 7 ? 0.06 : 0.078, len = r - 0.085;
      for (let k = 0; k < n; k++) {
        const a = k / n * Math.PI * 2 + 0.2, m = 0.06 + len / 2;
        g.box(col, Math.cos(a) * m, Math.sin(a) * m, zf - 0.02, len, wide, 0.04, a);
        g.box(col, Math.cos(a) * (r - 0.05), Math.sin(a) * (r - 0.05), zf - 0.05, 0.05, wide, 0.1, a);   // the spoke's foot, down into the barrel
      }
      g.lathe('z', 0, 0, 0, [[0.1, h - deep, col], [0.1, zf - 0.02, col], [0.075, zf, col], [0.001, zf, col]], 10);   // the hub
    } else {
      g.lathe('z', 0, 0, 0, [[0.105, h - deep, col], [0.09, h - deep + 0.03, col], [0.001, h - deep + 0.03, col]], 10);   // a centre cap
      if (def.id === 'steel') for (let k = 0; k < 5; k++) { const a = k / 5 * Math.PI * 2 + 0.93; g.box('grille', Math.cos(a) * 0.17, Math.sin(a) * 0.17, h - deep + 0.004, 0.07, 0.05, 0.01, a + Math.PI / 2); }
    }
    const lz = spoked ? zf + 0.004 : h - deep + 0.034;
    for (let k = 0; k < 5; k++) { const a = k / 5 * Math.PI * 2 + 0.3; g.box(lug, Math.cos(a) * 0.055, Math.sin(a) * 0.055, lz, 0.03, 0.03, 0.02, a); }
    return g;
  }

  /* ---------- Checks (for the tests) ----------
     Every part must touch the body or a part that does (nothing floats), stay above the ground, and keep clear of the
     wheels (with the fronts steered either way). extra: more parts (the raised pop-up lamps). */
  function problems(B, extra) {
    const parts = B.geo.parts.concat(extra ? extra.parts : []), TOL = 0.012, out = [];
    const box = (P) => { const b = [Infinity, Infinity, Infinity, -Infinity, -Infinity, -Infinity]; for (const t of P.t) for (const v of t) for (let i = 0; i < 3; i++) { b[i] = Math.min(b[i], v[i]); b[i + 3] = Math.max(b[i + 3], v[i]); } return b; };
    const verts = (P) => { const m = new Map(); for (const t of P.t) for (const v of t) m.set(v.join(','), v); return [...m.values()]; };
    parts.forEach((P) => { P.box = box(P); P.v = verts(P); });
    const near = (v, b) => v[0] > b[0] - TOL && v[1] > b[1] - TOL && v[2] > b[2] - TOL && v[0] < b[3] + TOL && v[1] < b[4] + TOL && v[2] < b[5] + TOL;
    const distTri = (p, t) => {   // the distance from p to triangle t
      const [a, b, c] = t, ab = sub(b, a), ac = sub(c, a), ap = sub(p, a);
      const d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return len(ap);
      const bp = sub(p, b), d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return len(bp);
      const vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) return len(sub(ap, mul(ab, d1 / (d1 - d3))));
      const cp = sub(p, c), d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return len(cp);
      const vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) return len(sub(ap, mul(ac, d2 / (d2 - d6))));
      const va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { const w = (d4 - d3) / ((d4 - d3) + (d5 - d6)); return len(sub(p, add(b, mul(sub(c, b), w)))); }
      const den = 1 / (va + vb + vc), v = vb * den, w = vc * den; return len(sub(ap, add(mul(ab, v), mul(ac, w))));
    };
    const insideMesh = (p, P) => {   // a ray along +x crosses a closed part's surface an odd number of times from inside
      let n = 0; const o = [p[0], p[1] + 1.3e-5, p[2] + 0.7e-5], d = [1, 0, 0];
      for (const t of P.t) {
        const e1 = sub(t[1], t[0]), e2 = sub(t[2], t[0]), h = cross(d, e2), a = dot(e1, h); if (Math.abs(a) < 1e-12) continue;
        const f = 1 / a, sv = sub(o, t[0]), u = f * dot(sv, h); if (u < 0 || u > 1) continue;
        const q = cross(sv, e1), v = f * dot(d, q); if (v < 0 || u + v > 1) continue;
        if (f * dot(e2, q) > 0) n++;
      }
      return n % 2 === 1;
    };
    const segHits = (a, b, t) => {   // does the segment a-b cross triangle t
      const d = sub(b, a), e1 = sub(t[1], t[0]), e2 = sub(t[2], t[0]), h = cross(d, e2), det = dot(e1, h);
      if (Math.abs(det) < 1e-12) return false;
      const f = 1 / det, sv = sub(a, t[0]), u = f * dot(sv, h); if (u < 0 || u > 1) return false;
      const q = cross(sv, e1), v = f * dot(d, q); if (v < 0 || u + v > 1) return false;
      const k = f * dot(e2, q); return k >= 0 && k <= 1;
    };
    const touches = (P, Q) => {
      if (P.box[3] < Q.box[0] - TOL || Q.box[3] < P.box[0] - TOL || P.box[4] < Q.box[1] - TOL || Q.box[4] < P.box[1] - TOL || P.box[5] < Q.box[2] - TOL || Q.box[5] < P.box[2] - TOL) return false;
      for (const [X, Y] of [[P, Q], [Q, P]]) for (const v of X.v) {
        if (!near(v, Y.box)) continue;
        if (Y.name === 'body' ? B.inside(v, TOL) : (Y.closed && insideMesh(v, Y))) return true;
        for (const t of Y.t) if (distTri(v, t) < TOL) return true;
      }
      // crossing: an edge of one part passes through a face of the other
      for (const [X, Y] of [[P, Q], [Q, P]]) for (const t of X.t) for (let e = 0; e < 3; e++) {
        const a = t[e], b = t[(e + 1) % 3];
        if (!near(a, Y.box) && !near(b, Y.box)) continue;
        for (const u of Y.t) if (segHits(a, b, u)) return true;
      }
      return false;
    };
    const on = new Set(parts.filter((P) => P.name === 'body'));
    let grew = true;
    while (grew) {
      grew = false;
      for (const P of parts) if (!on.has(P)) for (const Q of on) if (touches(P, Q)) { on.add(P); grew = true; break; }
    }
    for (const P of parts) if (!on.has(P)) out.push(P.name + ' floats (at ' + P.box.slice(0, 3).map((x) => x.toFixed(2)) + ')');
    for (const P of parts) if (P.box[1] < 0.03) out.push(P.name + ' reaches the ground (' + P.box[1].toFixed(3) + ')');
    // clear of the wheels: no corner of any part inside a tyre, the fronts steered straight, half and full lock
    const wz = B.wheelZ + B.track;
    for (const P of parts) for (const v of P.v) for (const wx of [B.wheelX, -B.wheelX]) for (const sd of [-1, 1]) {
      for (const steer of wx > 0 ? [0, 0.35, -0.35, 0.6, -0.6] : [0]) {
        const dx = v[0] - wx, dz = v[2] - sd * wz, c = Math.cos(steer), sn = Math.sin(steer);
        const lx = dx * c - dz * sn, lz = dx * sn + dz * c;
        if (Math.hypot(lx, v[1] - B.wheelY) < B.wheelR - 0.01 && Math.abs(lz) < 0.14) { out.push(P.name + ' hits a wheel'); break; }
      }
    }
    return [...new Set(out)];
  }
  const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]], mul = (a, k) => [a[0] * k, a[1] * k, a[2] * k];
  const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len = (a) => Math.hypot(a[0], a[1], a[2]);
  const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];

  DT.carBody = { SHAPES, KITS, KIT_LEVEL, WINGS, COLORS, Geo, build, pods, wheel, problems, has: (id) => !!SHAPES[id] };
})(typeof window !== 'undefined' ? window : globalThis);
