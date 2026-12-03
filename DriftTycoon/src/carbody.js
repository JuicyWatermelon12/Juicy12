/* Drift Tycoon — shaped car bodies and wheels. A body is lofted from cross-sections along the car: each section is
   a half outline (floor, rocker, widest point, shoulder, window base, roof edge, roof) mirrored across the car, so
   bonnets and screens slope, the sides tuck in towards the roof, the corners are chamfered, the wheel arches are cut
   out and the fenders rise over the wheels. Everything is collected as flat-shaded triangles in three piles: the
   paint, everything else that is lit by the scene (one mesh, coloured per face) and the lamps (one mesh that glows).
   No DOM and no Three.js here: world.js turns the piles into meshes.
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

  /* What each named colour is. 'paint' is the car's own colour (its own mesh and material). A key starting '#' is a
     colour of its own; one starting '!' glows (lamps). */
  const COLORS = {
    glass: 0x1b2a45, trim: 0x14171e, dark: 0x232a3a, grille: 0x0b0e15, chrome: 0xe3e8f0, metal: 0x9aa3b2, plate: 0xf2efe2,
    tyre: 0x16191f, wall: 0x242832, barrel: 0x1c2029, disc: 0x7b8494, carbon: 0x1b2130, red: 0xe5484d, cooler: 0xcfd6e2,
  };
  const GLOW = { lamp: 0xfff1a8, tail: 0xff3b30, amber: 0xffa52a, white: 0xf4f6ff };

  /* Triangles collected by colour name. */
  function Geo() { this.groups = {}; }
  Geo.prototype.tri = function (k, a, b, c) {
    const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    const nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    if (nx * nx + ny * ny + nz * nz < 1e-12) return;   // no area
    (this.groups[k] = this.groups[k] || []).push(a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]);
  };
  Geo.prototype.quad = function (k, a, b, c, d) { this.tri(k, a, b, c); this.tri(k, a, c, d); };
  /* The same, wound so the face looks along h (roughly): saves working out the winding by hand. */
  Geo.prototype.triOut = function (k, a, b, c, h) {
    const ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    if ((uy * vz - uz * vy) * h[0] + (uz * vx - ux * vz) * h[1] + (ux * vy - uy * vx) * h[2] < 0) this.tri(k, a, c, b); else this.tri(k, a, b, c);
  };
  Geo.prototype.quadOut = function (k, a, b, c, d, h) { this.triOut(k, a, b, c, h); this.triOut(k, a, c, d, h); };
  /* A box of size (sx, sy, sz) centred at c, turned by rz about the z axis (nose up for rz > 0), then ry about y. */
  Geo.prototype.box = function (k, cx, cy, cz, sx, sy, sz, rz, ry) {
    const cz_ = Math.cos(rz || 0), sz_ = Math.sin(rz || 0), cy_ = Math.cos(ry || 0), sy_ = Math.sin(ry || 0);
    const p = (i, j, l) => {
      const x = i * sx / 2, y = j * sy / 2, z = l * sz / 2;
      const x1 = x * cz_ - y * sz_, y1 = x * sz_ + y * cz_;
      return [cx + x1 * cy_ + z * sy_, cy + y1, cz - x1 * sy_ + z * cy_];
    };
    const v = [p(-1, -1, -1), p(1, -1, -1), p(1, 1, -1), p(-1, 1, -1), p(-1, -1, 1), p(1, -1, 1), p(1, 1, 1), p(-1, 1, 1)];
    [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [3, 7, 6, 2], [1, 2, 6, 5], [0, 4, 7, 3]].forEach((f) => this.quad(k, v[f[0]], v[f[1]], v[f[2]], v[f[3]]));
  };
  /* A bar of square section `t` from a to b (a pillar, a strut, a shut line). */
  Geo.prototype.bar = function (k, a, b, t) {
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
  };
  /* A solid of revolution round an axis ('x' or 'z') through (cx, cy, cz). The outline is [radius, along, colour]
     points, drawn so that going along the axis the surface faces out, and going in towards the axis it faces forward;
     each point's colour is for the stretch that starts there. n sides. */
  Geo.prototype.lathe = function (axis, cx, cy, cz, outline, n) {
    const at = (r, t, a) => (axis === 'z' ? [cx + Math.cos(a) * r, cy + Math.sin(a) * r, cz + t] : [cx + t, cy + Math.cos(a) * r, cz + Math.sin(a) * r]);
    for (let s = 0; s + 1 < outline.length; s++) {
      const p = outline[s], q = outline[s + 1], nr = q[1] - p[1], nt = -(q[0] - p[0]);   // the face's normal, as (radial, along)
      for (let i = 0; i < n; i++) {
        const a0 = i / n * Math.PI * 2, a1 = (i + 1) / n * Math.PI * 2, am = (a0 + a1) / 2;
        const h = axis === 'z' ? [Math.cos(am) * nr, Math.sin(am) * nr, nt] : [nt, Math.cos(am) * nr, Math.sin(am) * nr];
        this.quadOut(p[2], at(p[0], p[1], a0), at(p[0], p[1], a1), at(q[0], q[1], a1), at(q[0], q[1], a0), h);
      }
    }
  };
  /* A flat plate with the outline pts ([x, z], any order round) between heights y0 and y1. */
  Geo.prototype.plate = function (k, pts, y0, y1) {
    let mx = 0, mz = 0;
    for (const p of pts) { mx += p[0] / pts.length; mz += p[1] / pts.length; }
    for (let i = 0; i < pts.length; i++) {
      const a = pts[i], b = pts[(i + 1) % pts.length];
      this.triOut(k, [mx, y1, mz], [a[0], y1, a[1]], [b[0], y1, b[1]], [0, 1, 0]);
      this.triOut(k, [mx, y0, mz], [a[0], y0, a[1]], [b[0], y0, b[1]], [0, -1, 0]);
      this.quadOut(k, [a[0], y0, a[1]], [b[0], y0, b[1]], [b[0], y1, b[1]], [a[0], y1, a[1]], [(a[0] + b[0]) / 2 - mx, 0, (a[1] + b[1]) / 2 - mz]);
    }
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
      else if (k[0] === '!') put('lit', this.groups[k], parseInt(k.slice(1), 16));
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
     shut lines; details() adds what only this model has (its lamps, grille, tail). */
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
      door: [-0.5, 0.58], mirror: 0.56,
      details: (g, B, o) => {
        const F = B.front, R = B.rear, f = B.f;
        // the nose: a slim intake, a lamp strip in each corner, and the lids of the pop-up lamps on the bonnet
        g.box('grille', F - 0.01, 0.43, 0, 0.05, 0.09, 0.74);
        g.box('trim', F + 0.012, 0.345, 0, 0.07, 0.035, 1.02);
        for (const sd of [-1, 1]) {
          g.box('white', F - 0.004, 0.555, sd * 0.4, 0.04, 0.05, 0.2);
          g.box('amber', F - 0.03, 0.555, sd * 0.535, 0.06, 0.05, 0.07, 0, -sd * 0.5);
          const lx = 1.6, lz = sd * 0.5, slope = Math.atan2(f.top(lx + 0.2) - f.top(lx - 0.2), 0.4);
          if (!o.lamps) {                                                                    // shut: just the lid's outline
            const ly = f.top(lx) + 0.004, c = Math.cos(slope), s = Math.sin(slope);
            for (const e of [-1, 1]) {
              g.box('trim', lx + e * 0.15 * c, ly + e * 0.15 * s, lz, 0.014, 0.012, 0.34, slope);
              g.box('trim', lx, ly, lz + e * 0.17, 0.3, 0.012, 0.014, slope);
            }
          }
        }
        // the tail: a dark band right across with a lamp at each end, the plate under it, a valance and one exhaust
        g.box('trim', R + 0.012, 0.78, 0, 0.05, 0.13, 1.3);
        for (const sd of [-1, 1]) {
          g.box('tail', R + 0.002, 0.78, sd * 0.47, 0.05, 0.1, 0.34);
          g.box('amber', R + 0.002, 0.78, sd * 0.25, 0.05, 0.1, 0.08);
          g.box('white', R + 0.002, 0.78, sd * 0.17, 0.05, 0.1, 0.06);
        }
        g.box('plate', R + 0.006, 0.585, 0, 0.04, 0.12, 0.4);
        g.box('trim', R + 0.02, 0.36, 0, 0.09, 0.1, 1.06);
        g.lathe('x', R - 0.03, 0.33, -0.4, [[0.035, 0.06, 'grille'], [0.035, -0.06, 'chrome'], [0.058, -0.07, 'chrome'], [0.058, 0.1, 'chrome']], 8);
        // a small lip spoiler across the foot of the hatch
        g.box('paint', R + 0.2, f.top(R + 0.2) + 0.03, 0, 0.26, 0.05, f.width(R + 0.2) * 1.72, -0.12);
      },
      /* The pop-up lamps, raised: a pod each side with a lit lens. */
      pods: (g, B) => {
        const f = B.f, lx = 1.6, slope = Math.atan2(f.top(lx + 0.2) - f.top(lx - 0.2), 0.4);
        for (const sd of [-1, 1]) {
          const y = f.top(lx) + 0.055;
          g.box('paint', lx, y, sd * 0.5, 0.3, 0.13, 0.34, slope * 0.3);
          g.box('trim', lx + 0.148, y, sd * 0.5, 0.02, 0.115, 0.31, slope * 0.3);
          g.box('lamp', lx + 0.156, y, sd * 0.5, 0.02, 0.085, 0.26, slope * 0.3);
        }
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
    const p = [[yb0, 0], [yb, w - 0.05], [inArch ? yb : Math.min(yb0 + 0.16, mid - 0.05), w - 0.004], [mid, w + 0.012 + 0.032 * rise], [belt, w - 0.035]];
    if (cab) {
      const rw = w * S.roof;
      p.push([belt + 0.012, w - 0.085], [top - 0.07, rw], [top - 0.012, rw - 0.13], [top, 0]);
    } else {
      const fw = Math.min(w * f.flat(x), w - 0.16), edge = [belt + 0.008, w - 0.1];
      p.push(edge, edge, [Math.max(top, belt - 0.2), fw], [top + 0.012, 0]);
    }
    return { x, p, cab, inArch };
  }

  /* Build a model's body. o: { lamps: true when the lamps are on (pop-ups raised) }.
     Returns the triangles and where things are, for the kits and the wheels. */
  function build(modelId, o) {
    const S = SHAPES[modelId];
    if (!S) return null;
    o = o || {};
    const f = { top: line(S.top), belt: line(S.belt), waist: line(S.waist), width: line(S.width), bottom: line(S.bottom), flat: line(S.flat) };
    const front = S.top[S.top.length - 1][0], rear = S.top[0][0], g = new Geo();

    // where to cut sections: the corners of the shape's lines first, then round each wheel arch where there is room
    const xs = [S.cab[0], S.cab[1], S.screen[0], S.screen[1], S.rear[0], S.rear[1]];
    const add = (x, gap) => { if (x <= front && x >= rear && !xs.some((q) => Math.abs(q - x) < gap)) xs.push(x); };
    for (const l of [S.top, S.belt, S.width, S.bottom]) for (const q of l) add(q[0], 0.02);
    for (const wc of [S.wheelX, -S.wheelX]) for (const a of [-1.045, -1, -0.9, -0.68, -0.37, 0, 0.37, 0.68, 0.9, 1, 1.045]) add(wc + a * S.archR, Math.abs(a) >= 1 ? 0.012 : 0.03);
    xs.sort((a, b) => b - a);
    const secs = xs.map((x) => section(S, f, x));
    const P = (s, i, side) => [s.x, s.p[i][0], s.p[i][1] * side];
    const within = (a, b, r) => a <= r[1] + 1e-6 && b >= r[0] - 1e-6;   // the stretch from b up to a lies inside range r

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

    const at = (x) => section(S, f, x), sideZ = (x, y) => {   // how far out the body's side is at a height
      const p = at(x).p;
      for (let i = 2; i < 5; i++) if (y <= p[i][0]) { const a = p[i - 1], b = p[i]; return b[0] === a[0] ? b[1] : a[1] + (b[1] - a[1]) * (y - a[0]) / (b[0] - a[0]); }
      return p[4][1];
    };

    // pillars: the windscreen's edges, the door's rear edge, the rear screen's edges
    const cowl = at(S.screen[1]), roofF = at(S.screen[0]), cabR = at(S.cab[0]), tailG = at(S.rear[0]), roofR = at(S.rear[1]);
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
      const hx = S.door[0] + 0.2, hy = f.belt(hx) - 0.1;
      g.box('trim', hx, hy, (sideZ(hx, hy) + 0.006) * sd, 0.15, 0.035, 0.02);
      // the sill between the wheels
      const x0 = -S.wheelX + S.archR + 0.05, x1 = S.wheelX - S.archR - 0.05, sy = f.bottom(0) + 0.045;
      g.box('trim', (x0 + x1) / 2, sy, (f.width(0) - 0.012) * sd, x1 - x0, 0.09, 0.03);
      // a door mirror on a short stalk at the foot of the A pillar
      const mx = S.mirror, my = f.belt(mx) + 0.085, mz = (f.width(mx) - 0.02) * sd;
      g.box('trim', mx, my - 0.03, mz, 0.05, 0.03, 0.12);
      g.box('paint', mx - 0.005, my + 0.015, mz + sd * 0.085, 0.1, 0.1, 0.15);
      g.box('glass', mx - 0.058, my + 0.015, mz + sd * 0.085, 0.01, 0.075, 0.12);
    }
    // the scuttle at the foot of the windscreen
    g.box('trim', S.screen[1] + 0.03, f.top(S.screen[1]) + 0.008, 0, 0.08, 0.02, f.width(S.screen[1]) * 1.3);

    const arches = [];
    for (const wc of [S.wheelX, -S.wheelX]) arches.push({ x: wc, y: S.wheelY, r: S.archR, z: f.width(wc) + 0.012 + 0.032 });
    const B = {
      geo: g, shape: S, front, rear, f, at, sideZ, arches,
      wheelX: S.wheelX, wheelY: S.wheelY, wheelR: S.wheelR, wheelZ: f.width(S.wheelX) - S.tuck,
      roofY: Math.max.apply(null, S.top.map((q) => q[1])), roofX: (S.rear[1] + S.screen[0]) / 2, cowlX: S.screen[1],
      screenRise: f.top(S.screen[0]) - f.top(S.screen[1]), screenRun: S.screen[1] - S.screen[0],
    };
    if (S.details) S.details(g, B, o);
    return B;
  }

  /* The pop-up lamps in their raised state, as a pile of their own (null for a model without them). */
  function pods(modelId) {
    const S = SHAPES[modelId];
    if (!S || !S.pods) return null;
    const f = { top: line(S.top), width: line(S.width) }, g = new Geo();
    S.pods(g, { f });
    return g;
  }

  /* Flares over the wheel arches (wide-body kits): a band round each arch, standing `out` proud of the fender and
     `tall` up the body. o.bolts: a row of bolt heads round it. */
  function flares(B, key, out, tall, o) {
    const g = B.geo, n = 8;
    o = o || {};
    for (const ar of B.arches) {
      for (const sd of [-1, 1]) {
        const ang = (i) => Math.PI * (0.04 + 0.92 * i / n);
        const pt = (i, r, z) => [ar.x - Math.cos(ang(i)) * r, ar.y + Math.sin(ang(i)) * r, z * sd];
        const z0 = B.f.width(ar.x) - 0.03, z1 = ar.z + out, zt = z1 - out * 0.3, r0 = ar.r - 0.015, r1 = ar.r + tall;
        for (let i = 0; i < n; i++) {
          const am = (ang(i) + ang(i + 1)) / 2, rad = [-Math.cos(am), Math.sin(am), 0];
          g.quadOut(key, pt(i, r0, z1), pt(i + 1, r0, z1), pt(i + 1, r1, zt), pt(i, r1, zt), [rad[0] * 0.3, rad[1] * 0.3, sd]);          // the face
          g.quadOut(key, pt(i, r1, zt), pt(i + 1, r1, zt), pt(i + 1, r1 + 0.03, z0), pt(i, r1 + 0.03, z0), [rad[0], rad[1], sd * 0.3]);  // back to the body
          g.quadOut(key, pt(i, r0, z0), pt(i + 1, r0, z0), pt(i + 1, r0, z1), pt(i, r0, z1), [-rad[0], -rad[1], 0]);                    // the lip inside the arch
          if (o.bolts && i > 0) { const q = pt(i, (r0 + r1) / 2, (z1 + zt) / 2 + 0.012); g.box('chrome', q[0], q[1], q[2], 0.045, 0.045, 0.03); }
        }
        g.quadOut(key, pt(0, r0, z0), pt(0, r0, z1), pt(0, r1, zt), pt(0, r1 + 0.03, z0), [-1, -0.2, 0]);                              // the two ends
        g.quadOut(key, pt(n, r0, z1), pt(n, r0, z0), pt(n, r1 + 0.03, z0), pt(n, r1, zt), [1, -0.2, 0]);
      }
    }
  }
  /* A front lip that follows the nose: a plate under the bumper standing `out` proud of it. */
  function lip(B, key, out, deep) {
    const f = B.f, F = B.front, back = F - 0.62, half = [];
    for (const x of [back, F - 0.32, F - 0.16, F - 0.06, F]) half.push([x + (x >= F - 0.06 ? out : out * 0.4), f.width(x) - 0.05 + out * (x >= F ? 0.2 : 0.75)]);
    const pts = half.concat(half.slice().reverse().map((p) => [p[0], -p[1]]));
    const y = f.bottom(F - 0.3) - 0.01;
    B.geo.plate(key, pts, y - (deep || 0.05), y);
  }
  /* Side skirts between the wheels. */
  function skirts(B, key, out) {
    const S = B.shape, x0 = -S.wheelX + S.archR + 0.03, x1 = S.wheelX - S.archR - 0.03, y = B.f.bottom(0);
    for (const sd of [-1, 1]) {
      const z = (B.f.width(0) + out / 2 - 0.02) * sd;
      B.geo.box(key, (x0 + x1) / 2, y + 0.03, z, x1 - x0, 0.11, out + 0.04);
      B.geo.box(key, x1 - 0.12, y + 0.1, z, 0.24, 0.06, out + 0.04, 0.25);                       // a kick-up behind the front wheel
    }
  }

  /* A front-mount intercooler, set into a bigger opening in the bumper. */
  function cooler(B) {
    const g = B.geo, F = B.front, y = B.f.bottom(F) + 0.105, half = B.f.width(F) - 0.19;
    g.box('grille', F - 0.02, y, 0, 0.1, 0.17, half * 2 + 0.12);
    g.box('cooler', F + 0.01, y, 0, 0.05, 0.12, half * 2);
    for (let k = -3; k <= 3; k++) g.box('metal', F + 0.036, y, k * half / 3.5, 0.012, 0.12, 0.014);
    for (const sd of [-1, 1]) g.box('metal', F + 0.012, y, sd * (half + 0.02), 0.06, 0.14, 0.04);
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

  DT.carBody = { SHAPES, COLORS, Geo, build, pods, flares, lip, skirts, cooler, wheel, has: (id) => !!SHAPES[id] };
})(typeof window !== 'undefined' ? window : globalThis);
