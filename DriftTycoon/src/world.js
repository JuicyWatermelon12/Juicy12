/* Drift Tycoon — the 3D venue: track, cars, smoke, crashes, mechanics, crowd. Needs THREE (r128). */
(function (root) {
  'use strict';
  const DT = root.DT, THREE = root.THREE, D = DT.data, G = DT.game;
  const V3 = THREE.Vector3;

  /* The venue footprint. FS scales the lot and every placement along it (the pieces themselves keep their size), so
     the venues have room, not bigger things. Every venue is at FS 2: twice the original 34 x 72 m lot, with a pit lane.
     Placements written as S(x) were laid out for the original lot and spread out by FS. */
  const FOOTPRINT = 2;
  const BIG_SPEED = 1.4;                   // cars drive this much faster than on the original lot, so a lap doesn't take twice as long
  let FS = FOOTPRINT;
  const LOT = { hx: 17, hz: 36 };          // half size of the asphalt (set per venue by setFootprint)
  let VENUE_FRAME_Z = [-28, 22];            // the stretch of the track (z) the Venue menu's framing fits
  let PIT_X = LOT.hx + 5.2;                // centre line of the pit tents
  const CAR_SCALE = 1.5;                   // cars and people are drawn big, toy-style, so they read on a phone
  const BOUNDS = { x0: 0, x1: 0, z0: 0, z1: 0 }; // where a spinning car may end up
  function setFootprint(id) {
    FS = FOOTPRINT;
    LOT.hx = 17 * FS; LOT.hz = 36 * FS;
    VENUE_FRAME_Z = [-28 * FS, 22 * FS];
    PIT_X = LOT.hx + 5.2;
    Object.assign(BOUNDS, { x0: -LOT.hx + 3, x1: LOT.hx - 3, z0: -LOT.hz + 3, z1: LOT.hz - 3 });
  }
  setFootprint('');
  const S = (v) => v * FS;                 // a position along the lot, spread out with the footprint
  const LANE_X = () => PIT_X - 3.4;        // where cars drive down a pit lane
  /* What each venue looks like. All venues share the lot's footprint (so the pit lane, stands and the camera stay put);
     the drift line, the surface and everything around the lot change. The drift lines themselves are in tracks.js. */
  const THEMES = {
    lot: { sky: 0xa9def2, ground: 0x7cc45c, asphalt: '#414a5c', rim: 0xb9c0cc, pad: 0xc9cfda, edge: 'rgba(255,205,60,0.75)' },
    docks: { garage: [0x2f8fff, 0x2a3142], sky: 0xbfd3df, ground: 0x2c7396, asphalt: '#565d6a', rim: 0x8d96a3, pad: 0xaab2bd, edge: 'rgba(255,255,255,0.7)' },
    airfield: { garage: [0x9aa894, 0x6f7a6c], sky: 0xf6dcae, ground: 0xb7bf78, asphalt: '#3a3d47', rim: 0x9a9a8c, pad: 0xbdbba8, edge: 'rgba(255,205,60,0.85)' },
    pro: { garage: [0xeef1f6, 0x2f8fff], sky: 0xa8d8f5, ground: 0x5fb456, asphalt: '#3a404e', rim: 0xd6dbe3, pad: 0xc6ccd6, edge: 'rgba(255,255,255,0.85)' },
    stadium: { garage: [0xcfd5df, 0x26579a], sky: 0xf2cfa6, ground: 0x3f8f45, asphalt: '#454b59', rim: 0x7d8494, pad: 0xb5bbc6, edge: 'rgba(255,255,255,0.8)' },
    // night: the light is cool and dim, and lit things glow (light: hemisphere sky, ground, strength; moon colour, strength)
    neon: { garage: [0x2b2f4a, 0xff4fd8], sky: 0x10153a, ground: 0x1b1f30, asphalt: '#262b3d', rim: 0x3a4058, pad: 0x4b5170, edge: 'rgba(255,80,210,0.95)',
      light: [0x8f9cff, 0x2a1f40, 0.62, 0xb7c0ff, 0.42] },
    carrier: { garage: [0x6c7380, 0x2a3142], sky: 0x9fd6f7, ground: 0x2a76b8, asphalt: '#4d535f', rim: 0x5f6672, pad: 0x7d8492, edge: 'rgba(255,210,60,0.9)' },
  };
  const DAY_LIGHT = [0xffffff, 0x9bb07a, 0.72, 0xfff1d8, 0.62];
  const themeOf = (state) => THEMES[G.place(state).id] || THEMES.lot;
  /* A venue's drift line as [x, z] points for the curve below. */
  const trackPoints = (id) => DT.tracks.sample(DT.tracks.LAYOUTS[id] ? id : 'lot', 150).pts.map((p) => [p.x * FS, p.z * FS]);
  const YAW = 10 * Math.PI / 180, EL = 52 * Math.PI / 180;
  const TAU = Math.PI * 2;
  const CROWD_COLORS = [0xff5a36, 0x19b3f5, 0xffd23f, 0x7ed957, 0xb56bff, 0xff6fb5, 0xffffff, 0x2a3142, 0xff9f1c];
  const BANNERS = [['KUMO TIRES', '#ff5a36'], ['APEX OIL', '#1877d4'], ['TOFU EXPRESS', '#22b573'], ['SLIDEWAYS', '#8a4dff']];

  const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
  const lerp = (a, b, t) => a + (b - a) * t;
  const rand = (a, b) => a + Math.random() * (b - a);
  const wrapPi = (a) => { a = (a + Math.PI) % TAU; if (a < 0) a += TAU; return a - Math.PI; };
  const ease = (t) => t * t * (3 - 2 * t);

  /* ---------- Small building helpers ---------- */

  const matCache = {};
  function mat(color, extra) {
    const key = color + (extra ? JSON.stringify(extra) : '');
    if (!matCache[key]) matCache[key] = new THREE.MeshLambertMaterial(Object.assign({ color }, extra || {}));
    return matCache[key];
  }
  const UNIT_BOX = new THREE.BoxGeometry(1, 1, 1);
  const WHITE = new THREE.MeshLambertMaterial({ color: 0xffffff });
  const tmpObj = new THREE.Object3D(), tmpCol = new THREE.Color();

  function mesh(geo, material, x, y, z, parent, shadow) {
    const m = new THREE.Mesh(geo, material);
    m.position.set(x, y, z);
    if (shadow) m.castShadow = true;
    if (parent) parent.add(m);
    return m;
  }
  const box = (w, h, d, color, x, y, z, parent, shadow) =>
    mesh(new THREE.BoxGeometry(w, h, d), mat(color), x, y, z, parent, shadow);

  /* Many coloured copies of one shape in a single draw call. */
  function Batch(geo, material) { this.geo = geo || UNIT_BOX; this.material = material || WHITE; this.items = []; }
  Batch.prototype.add = function (w, h, d, color, x, y, z, ry) { this.items.push([w, h, d, color, x, y, z, ry || 0]); return this; };
  Batch.prototype.build = function (parent, shadow) {
    if (!this.items.length) return null;
    const m = new THREE.InstancedMesh(this.geo, this.material, this.items.length);
    this.items.forEach((it, i) => {
      tmpObj.position.set(it[4], it[5], it[6]);
      tmpObj.rotation.set(0, it[7], 0);
      tmpObj.scale.set(it[0], it[1], it[2]);
      tmpObj.updateMatrix();
      m.setMatrixAt(i, tmpObj.matrix);
      m.setColorAt(i, tmpCol.set(it[3]));
    });
    m.frustumCulled = false;
    m.castShadow = shadow !== false;
    m.receiveShadow = true;
    parent.add(m);
    return m;
  };

  function textTexture(text, bg, fg, w, h, size) {
    const c = document.createElement('canvas');
    c.width = w; c.height = h;
    const g = c.getContext('2d');
    g.fillStyle = bg; g.fillRect(0, 0, w, h);
    g.fillStyle = fg; g.textAlign = 'center'; g.textBaseline = 'middle';
    g.font = '700 ' + size + 'px Fredoka, "Arial Rounded MT Bold", Arial, sans-serif';
    g.fillText(text, w / 2, h / 2 + size * 0.04);
    const t = new THREE.CanvasTexture(c);
    t.anisotropy = 4;
    return t;
  }

  /* A white racing roundel with a black number, for the Track Day kit's doors. */
  function roundel(n) {
    const c = document.createElement('canvas'); c.width = c.height = 128;
    const g = c.getContext('2d');
    g.fillStyle = '#f4f6fa'; g.beginPath(); g.arc(64, 64, 62, 0, Math.PI * 2); g.fill();
    g.fillStyle = '#15181f'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.font = '700 72px Fredoka, Arial, sans-serif';
    g.fillText(String(n), 64, 68);
    return new THREE.CanvasTexture(c);
  }

  function disposeGroup(group) {
    group.traverse((o) => {
      if (o.geometry && o.geometry !== UNIT_BOX && !o.geometry.userData.shared) o.geometry.dispose();
      if (o.material && o.material.map) { o.material.map.dispose(); o.material.dispose(); }
    });
    while (group.children.length) group.remove(group.children[0]);
  }

  /* ---------- The drift line ---------- */

  function buildPath(track) {
    const curve = new THREE.CatmullRomCurve3(track.map((p) => new V3(p[0], 0, p[1])), true, 'centripetal');
    curve.arcLengthDivisions = 2400;
    const N = 720;
    const pts = curve.getSpacedPoints(N);
    pts.pop();
    const L = curve.getLength(), ds = L / N;
    const ang = new Float32Array(N), raw = new Float32Array(N), kap = new Float32Array(N);
    for (let i = 0; i < N; i++) {
      const a = pts[(i + 1) % N], b = pts[(i - 1 + N) % N];
      ang[i] = Math.atan2(-(a.z - b.z), a.x - b.x);
    }
    for (let i = 0; i < N; i++) raw[i] = wrapPi(ang[(i + 1) % N] - ang[(i - 1 + N) % N]) / (2 * ds);
    for (let i = 0; i < N; i++) {
      let sum = 0;
      for (let k = -6; k <= 6; k++) sum += raw[(i + k + N) % N];
      kap[i] = sum / 13;
    }
    return { pts, ang, kap, L, ds, N };
  }

  function samplePath(P, s, out) {
    const u = (((s % P.L) + P.L) % P.L) / P.ds;
    const i = Math.floor(u) % P.N, j = (i + 1) % P.N, f = u - Math.floor(u);
    out.x = lerp(P.pts[i].x, P.pts[j].x, f);
    out.z = lerp(P.pts[i].z, P.pts[j].z, f);
    out.ang = P.ang[i] + wrapPi(P.ang[j] - P.ang[i]) * f;
    out.kap = lerp(P.kap[i], P.kap[j], f);
    return out;
  }

  function nearestS(P, x, z) {
    let best = 0, bd = Infinity;
    for (let i = 0; i < P.N; i++) {
      const dx = P.pts[i].x - x, dz = P.pts[i].z - z, d = dx * dx + dz * dz;
      if (d < bd) { bd = d; best = i; }
    }
    return best * P.ds;
  }

  /* Corners: the points of tightest turn, used for cones, tire walls and kerbs. */
  function findCorners(P) {
    const out = [];
    for (let i = 0; i < P.N; i++) {
      const k = Math.abs(P.kap[i]);
      if (k < 0.045) continue;
      let peak = true;
      for (let d = -40; d <= 40 && peak; d++) if (Math.abs(P.kap[(i + d + P.N) % P.N]) > k) peak = false;
      if (peak) out.push(i);
    }
    return out;
  }

  /* ---------- Textures ---------- */

  function asphaltTexture(P, theme, kind) {
    const S = 16 / FS, w = LOT.hx * 2 * S, h = LOT.hz * 2 * S;
    const c = document.createElement('canvas');
    c.width = w; c.height = h;
    const g = c.getContext('2d');
    const X = (x) => (x + LOT.hx) * S, Z = (z) => (z + LOT.hz) * S;
    g.fillStyle = theme.asphalt; g.fillRect(0, 0, w, h);
    for (let i = 0; i < 9; i++) {   // patched repairs
      g.fillStyle = i % 2 ? 'rgba(255,255,255,0.035)' : 'rgba(0,0,0,0.06)';
      g.fillRect(rand(0, w), rand(0, h), rand(60, 220), rand(60, 260));
    }
    for (let i = 0; i < 7000; i++) {
      g.fillStyle = Math.random() < 0.5 ? 'rgba(255,255,255,0.05)' : 'rgba(0,0,0,0.08)';
      g.fillRect(Math.random() * w, Math.random() * h, 2, 2);
    }
    const bx0 = -LOT.hx + 0.6, bx1 = -LOT.hx + 5, bz = Math.floor((LOT.hz - 3) / 3.2) * 3.2;
    if (kind === 'lot') {            // parking bays down the left side
      g.strokeStyle = 'rgba(255,255,255,0.5)'; g.lineWidth = 3;
      for (let z = -bz; z <= bz + 0.01; z += 3.2) {
        g.beginPath(); g.moveTo(X(bx0), Z(z)); g.lineTo(X(bx1), Z(z)); g.stroke();
      }
      g.beginPath(); g.moveTo(X(bx1), Z(-bz)); g.lineTo(X(bx1), Z(bz)); g.stroke();
    } else if (kind === 'docks') {   // container slots and hazard hatching along the quay side
      g.strokeStyle = 'rgba(255,255,255,0.35)'; g.lineWidth = 3;
      for (let z = -bz; z < bz; z += 12.8) g.strokeRect(X(bx0), Z(z), (bx1 - bx0) * S, 11.2 * S);
      g.strokeStyle = 'rgba(255,200,40,0.6)'; g.lineWidth = 5;
      for (let z = -LOT.hz; z < LOT.hz; z += 2.4) { g.beginPath(); g.moveTo(X(LOT.hx - 2.6), Z(z)); g.lineTo(X(LOT.hx - 0.8), Z(z + 1.8)); g.stroke(); }
    } else if (kind === 'pro') {     // a starting grid and the pit lane line down the left side
      g.strokeStyle = 'rgba(255,255,255,0.55)'; g.lineWidth = 3;
      for (let z = -bz, k = 0; z <= bz + 0.01; z += 4.8, k++) {
        const x0 = k % 2 ? bx0 : (bx0 + bx1) / 2;
        g.beginPath(); g.moveTo(X(x0), Z(z)); g.lineTo(X(x0 + 2.2), Z(z)); g.lineTo(X(x0 + 2.2), Z(z + 1.2)); g.stroke();
      }
      g.setLineDash([22, 16]);
      g.beginPath(); g.moveTo(X(bx1 + 0.6), Z(-LOT.hz)); g.lineTo(X(bx1 + 0.6), Z(LOT.hz)); g.stroke();
      g.setLineDash([]);
    } else if (kind === 'neon') {    // wet city streets: lane lines, crosswalks, puddles catching the neon
      for (let i = 0; i < 26; i++) {
        g.fillStyle = ['rgba(255,80,210,0.07)', 'rgba(60,220,255,0.07)', 'rgba(160,110,255,0.07)'][i % 3];
        g.beginPath(); g.ellipse(rand(0, w), rand(0, h), rand(30, 110), rand(16, 60), 0, 0, Math.PI * 2); g.fill();
      }
      g.fillStyle = 'rgba(255,255,255,0.4)';
      [-LOT.hz + 4, LOT.hz - 6].forEach((z) => { for (let x = -LOT.hx + 2; x < LOT.hx - 2; x += 1.6) g.fillRect(X(x), Z(z), 0.8 * S, 2 * S); });
      g.strokeStyle = 'rgba(255,220,90,0.35)'; g.lineWidth = 3; g.setLineDash([26, 18]);
      g.beginPath(); g.moveTo(X(0), Z(-LOT.hz + 7)); g.lineTo(X(0), Z(LOT.hz - 7)); g.stroke();
      g.setLineDash([]);
    } else if (kind === 'carrier') { // flight deck: the angled landing area, its centre line and the catapult tracks
      g.strokeStyle = 'rgba(255,210,60,0.75)'; g.lineWidth = 5;
      [-3.5, 3.5].forEach((o) => { g.beginPath(); g.moveTo(X(-LOT.hx + o), Z(LOT.hz)); g.lineTo(X(LOT.hx + o - 6), Z(-LOT.hz)); g.stroke(); });
      g.strokeStyle = 'rgba(255,255,255,0.55)'; g.lineWidth = 4; g.setLineDash([30, 22]);
      g.beginPath(); g.moveTo(X(-LOT.hx + 3), Z(LOT.hz)); g.lineTo(X(LOT.hx - 3), Z(-LOT.hz)); g.stroke();
      g.setLineDash([]);
      g.strokeStyle = 'rgba(20,22,30,0.45)'; g.lineWidth = 6;
      [-LOT.hx + 2.4, -LOT.hx + 4.4].forEach((x) => { g.beginPath(); g.moveTo(X(x), Z(-LOT.hz)); g.lineTo(X(x), Z(-6 * FS)); g.stroke(); });
      g.fillStyle = 'rgba(255,255,255,0.5)'; g.font = '700 ' + 9 * S + 'px Arial'; g.textAlign = 'center';
      g.fillText('8', X(0), Z(LOT.hz - 4));
    } else if (kind === 'stadium') { // the football pitch's lines, still showing under the temporary surface
      g.strokeStyle = 'rgba(255,255,255,0.22)'; g.lineWidth = 6;
      g.beginPath(); g.moveTo(X(-LOT.hx), Z(0)); g.lineTo(X(LOT.hx), Z(0)); g.stroke();
      const k = FS;
      g.beginPath(); g.arc(X(0), Z(0), 9 * k * S, 0, Math.PI * 2); g.stroke();
      [-1, 1].forEach((e) => { g.strokeRect(X(-10 * k), Z(e < 0 ? -LOT.hz : LOT.hz - 14 * k), 20 * k * S, 14 * k * S); g.strokeRect(X(-4.5 * k), Z(e < 0 ? -LOT.hz : LOT.hz - 5.5 * k), 9 * k * S, 5.5 * k * S); });
    } else {                         // a taxiway centre line and hold bars across the apron
      g.strokeStyle = 'rgba(255,205,60,0.7)'; g.lineWidth = 4;
      g.beginPath(); g.moveTo(X(0), Z(-LOT.hz)); g.lineTo(X(0), Z(LOT.hz)); g.stroke();
      g.setLineDash([18, 14]);
      [-30, 30].forEach((z) => { g.beginPath(); g.moveTo(X(-LOT.hx), Z(z * FS)); g.lineTo(X(LOT.hx), Z(z * FS)); g.stroke(); });
      g.setLineDash([]);
    }
    g.strokeStyle = theme.edge; g.lineWidth = 4;   // edge line
    g.strokeRect(X(-LOT.hx + 0.6), Z(-LOT.hz + 0.6), (LOT.hx * 2 - 1.2) * S, (LOT.hz * 2 - 1.2) * S);
    const line = (width, style, jitter) => {                    // rubber laid down on the drift line
      g.strokeStyle = style; g.lineWidth = width * S; g.lineJoin = 'round';
      g.beginPath();
      P.pts.forEach((p, i) => {
        const jx = jitter ? Math.sin(i * 0.11 + jitter) * jitter * S : 0;
        if (i) g.lineTo(X(p.x) + jx, Z(p.z)); else g.moveTo(X(p.x) + jx, Z(p.z));
      });
      g.closePath(); g.stroke();
    };
    line(7.4, 'rgba(18,20,28,0.16)');
    line(4.4, 'rgba(18,20,28,0.2)');
    line(0.5, 'rgba(10,12,18,0.3)', 1.3);
    line(0.4, 'rgba(10,12,18,0.3)', -1.1);
    const t = new THREE.CanvasTexture(c);
    t.anisotropy = 8;
    return t;
  }

  /* ---------- Car models ---------- */

  function taperedBox(len, h, wid, tf, tr, squeeze) {
    const geo = new THREE.BoxGeometry(len, h, wid);
    const p = geo.attributes.position;
    for (let i = 0; i < p.count; i++) {
      if (p.getY(i) > 0) {
        p.setX(i, p.getX(i) > 0 ? p.getX(i) - tf : p.getX(i) + tr);
        p.setZ(i, p.getZ(i) * squeeze);
      }
    }
    geo.computeVertexNormals();
    return geo;
  }

  function carSignature(c) {
    return [c.model, c.paint, c.color, c.rims, c.kit, c.glow].join('|');   // the look comes from cosmetics; parts only change performance
  }
  /* The body paint: flat, or with a finish (pearl, chrome, a colour that shifts). */
  function paintMaterial(def, color) {
    const f = def && def.finish;
    if (f === 'pearl') return new THREE.MeshPhongMaterial({ color, specular: 0x9aa0b4, shininess: 45 });
    if (f === 'chrome') return new THREE.MeshPhongMaterial({ color, specular: 0xffffff, shininess: 140, emissive: new THREE.Color(color).multiplyScalar(0.18) });
    if (f === 'shift') return new THREE.MeshPhongMaterial({ color, specular: 0xb0b8d0, shininess: 70 });
    if (f === 'matte') return new THREE.MeshLambertMaterial({ color: new THREE.Color(color).multiplyScalar(0.9) });
    return mat(color);
  }

  /* Shaped bodies and wheels (carbody.js): its piles of triangles become meshes here. One mesh for the paint, one for
     everything else the scene lights (coloured per face) and one for the lamps, which glow. Cars that look the same
     share their geometry, so each look is built once. */
  const SOLID = new THREE.MeshLambertMaterial({ vertexColors: true }), LIT = new THREE.MeshBasicMaterial({ vertexColors: true });
  function pileGeo(pile) {
    if (!pile) return null;
    const geo = new THREE.BufferGeometry();
    geo.setAttribute('position', new THREE.Float32BufferAttribute(pile.position, 3));
    geo.setAttribute('color', new THREE.Float32BufferAttribute(pile.color, 3));
    geo.computeVertexNormals();   // not indexed, so every face is flat
    geo.userData.shared = true;
    return geo;
  }
  const pilesOf = (geo) => { const p = geo.piles(); return { paint: pileGeo(p.paint), solid: pileGeo(p.solid), lit: pileGeo(p.lit) }; };
  const addPiles = (p, pm, parent, shadow) => {
    if (p.paint) mesh(p.paint, pm, 0, 0, 0, parent, shadow);
    if (p.solid) mesh(p.solid, SOLID, 0, 0, 0, parent);
    if (p.lit) mesh(p.lit, LIT, 0, 0, 0, parent);
  };
  const bodyCache = new Map(), wheelCache = new Map();
  /* A shaped body with the parts of its kit that follow the body (lip, skirts, arch flares) built in. */
  function shapedBody(model, kitId, kit, late) {
    const key = model + '|' + kitId;
    let e = bodyCache.get(key);
    if (!e) {
      const CB = DT.carBody, B = CB.build(model), clean = kitId === 'clean';
      const out = late === 'widebody' ? 0.3 : late === 'kaido' ? 0.26 : kit >= 3 ? 0.19 : 0.12;
      if (kit >= 1) { CB.lip(B, clean ? 'paint' : 'carbon', late === 'widebody' ? 0.26 : kit >= 3 ? 0.15 : clean ? 0.07 : 0.09, late === 'widebody' ? 0.06 : 0.05); CB.skirts(B, clean ? 'paint' : 'carbon', 0.05); }
      if (kit >= 2) CB.flares(B, kitId === 'boosted' ? 'red' : 'paint', out, late === 'kaido' ? 0.2 : 0.11, { bolts: late === 'widebody' });
      if (kit >= 2 && kitId !== 'twinturbo') CB.cooler(B);
      const pods = CB.pods(model);
      e = { B, piles: pilesOf(B.geo), pods: pods && pilesOf(pods), track: kit >= 2 ? out - 0.035 : 0 };
      B.geo = null;
      bodyCache.set(key, e);
    }
    return e;
  }
  /* A wheel's two geometries: its face towards +z, and towards -z for the other side of the car. */
  function shapedWheel(def, R) {
    const key = def.id + '|' + R;
    let e = wheelCache.get(key);
    if (!e) {
      const a = pilesOf(DT.carBody.wheel(def, R, 0.3)).solid, b2 = a.clone().rotateY(Math.PI);
      b2.userData.shared = true;
      wheelCache.set(key, (e = [a, b2]));
    }
    return e;
  }

  /* Local axes: +X is forward, +Y up. opts.lamps: the lamps are on (it is dark), so pop-up lamps are raised. */
  function makeCarMesh(c, opts) {
    const b = G.model(c.model).body, shaped = DT.carBody.has(c.model);
    const g = new THREE.Group(), body = new THREE.Group(), anim = [];
    g.add(body);
    const paint = c.color, pdef = D.PAINTS.find((p) => p.id === c.paint), pm = paintMaterial(pdef, paint);
    const pbox = (w, h, d, x, y, z, shadow) => mesh(new THREE.BoxGeometry(w, h, d), pm, x, y, z, body, shadow);
    if (pdef && pdef.finish === 'shift') {   // slides between its two colours as the car moves
      const c1 = new THREE.Color(pdef.color), c2 = new THREE.Color(pdef.color2), ph = Math.random() * 6;
      anim.push((t) => pm.color.copy(c1).lerp(c2, 0.5 + 0.5 * Math.sin(t * 1.3 + ph)));
    }
    // body kit. Stock to Pro each build on the last; the three late kits each have a look of their own on
    // top of the Drift kit's base. The stock body keeps whatever wing the model came with.
    // A kit's level is its base: 1 a lip and skirts (Street kits), 2 arches too (Amateur kits), 3 the Pro wide body
    // (Pro and Top kits). Each kit adds its own look on top of its base.
    const KIT_LEVEL = { stock: 0, street: 1, rally: 1, trackday: 1, clean: 1, drift: 2, twinturbo: 2, boosted: 2, pro: 3, widebody: 3, timeattack: 3, kaido: 3 };
    const kitId = KIT_LEVEL[c.kit] != null ? c.kit : 'stock', kit = KIT_LEVEL[kitId];
    const late = ['widebody', 'timeattack', 'kaido'].includes(kitId) ? kitId : null, dark = 0x1b2130, rear = -b.len / 2, front = b.len / 2;
    // the body: shaped (carbody.js) where the model has a shape, or the old one built from boxes.
    // A says where things are on it, for the kit parts and the wheels.
    let A, pods = null;
    if (shaped) {
      const e = shapedBody(c.model, kitId, kit, late), B = e.B;
      addPiles(e.piles, pm, body, true);
      if (e.pods) { pods = new THREE.Group(); addPiles(e.pods, pm, pods); pods.visible = !!(opts && opts.lamps); body.add(pods); }
      A = { hood: B.f.top, deck: B.f.top, roofX: B.roofX, roofY: B.roofY, cabFront: B.cowlX, tf: B.screenRun, cabH: B.screenRise,
        archX: B.wheelX, wheelY: B.wheelY, wheelR: B.wheelR, wheelZ: B.wheelZ, track: e.track };
    } else {
      pbox(b.len, 0.6, b.wid, 0, 0.62, 0, true);
      box(b.len + 0.14, 0.2, b.wid + 0.06, 0x2a3142, 0, 0.3, 0, body);
      const cabW = b.wid * 0.9;
      mesh(taperedBox(b.cabLen, b.cabH, cabW, b.tf, b.tr, 0.84), mat(0x22304a), b.cabOff, 0.92 + b.cabH / 2, 0, body, true);
      const roofLen = Math.max(0.55, b.cabLen - b.tf - b.tr + 0.12);
      pbox(roofLen, 0.07, cabW * 0.84 + 0.04, b.cabOff + (b.tr - b.tf) / 2, 0.92 + b.cabH + 0.03, 0);
      const lamp = mat(0xfff1a8, { emissive: 0x9a8a4a }), tail = mat(0xff3b30, { emissive: 0x701010 });
      [-1, 1].forEach((s) => {
        mesh(new THREE.BoxGeometry(0.08, 0.16, 0.42), lamp, b.len / 2 + 0.01, 0.7, s * (b.wid / 2 - 0.32), body);
        mesh(new THREE.BoxGeometry(0.08, 0.14, 0.5), tail, -b.len / 2 - 0.01, 0.74, s * (b.wid / 2 - 0.34), body);
      });
      A = { hood: () => 0.92, deck: () => 0.98, roofX: b.cabOff + (b.tr - b.tf) / 2, roofY: 0.92 + b.cabH, cabFront: b.cabOff + b.cabLen / 2, tf: b.tf, cabH: b.cabH,
        archX: b.len * 0.31, wheelY: 0.4, wheelR: 0.4, wheelZ: b.wid / 2 - 0.02, track: kit >= 2 ? 0.07 : 0 };
    }
    const roofX = A.roofX, roofY = A.roofY, cabFront = A.cabFront, archX = A.archX;
    const bonnetX = (cabFront + front) / 2;   // the middle of the bonnet, ahead of the windscreen
    const hoodY = A.hood(bonnetX), deckY = A.deck(rear + 0.24), postY = deckY - 0.04;
    const chrome = mat(0xeef2f8), metal = mat(0x9aa3b2), flat = mat(dark);
    // the wing: the kit's own, or (Street-level kits that don't bring one) whatever the model came with
    const OWN_WING = { clean: 0, trackday: 0, twinturbo: 3, boosted: 1 };
    const wing = late === 'kaido' || late === 'timeattack' ? 0
      : OWN_WING[kitId] != null ? (kit === 1 && b.wing === 2 ? 2 : OWN_WING[kitId])
      : kit >= 2 ? 2 : Math.max(b.wing, kit >= 1 ? 1 : 0);
    // every wing and spoiler is tilted front edge down, back edge up (rotation.z < 0, since +x is the front)
    const TILT = 0.17;                                                                                              // about 10 degrees
    const onBoot = (d, h, x, y, a) => {   // a part on the boot lid, tilted about its front edge so the front stays on the lid
      const m = pbox(d, h, b.wid * 0.92, x + d / 2 - (d / 2) * Math.cos(a), y + (d / 2) * Math.sin(a), 0);
      m.rotation.z = -a; return m;
    };
    if (wing === 1) onBoot(0.36, 0.09, rear + 0.24, deckY, TILT);                                                    // lip spoiler
    if (wing === 2) {
      const big = kit >= 3, tall = late === 'widebody', wy = tall ? 1.9 : big ? 1.68 : 1.5;
      box(big ? 0.75 : 0.6, 0.08, b.wid + (big ? 0.3 : 0.1), dark, rear + 0.3, wy, 0, body, true).rotation.z = -TILT;
      [-1, 1].forEach((s) => box(0.12, wy - postY, 0.08, dark, rear + 0.34, (wy + postY) / 2, s * b.wid * 0.3, body));
      if (big) [-1, 1].forEach((s) => pbox(0.8, 0.34, 0.06, rear + 0.3, wy + 0.05, s * (b.wid / 2 + 0.15)));
    }
    if (wing === 3) {   // a short ducktail with a small, low wing on short posts
      onBoot(0.42, 0.1, rear + 0.22, deckY, TILT);
      const wy = 1.24;
      box(0.45, 0.07, b.wid - 0.05, dark, rear + 0.32, wy, 0, body, true).rotation.z = -TILT;
      [-1, 1].forEach((s) => box(0.1, wy - deckY - 0.02, 0.07, dark, rear + 0.34, (wy + deckY + 0.02) / 2, s * b.wid * 0.3, body));
    }
    if (kit >= 1 && !shaped) {   // a shaped body has its lip and skirts built in
      const clean = kitId === 'clean';
      if (clean) pbox(0.36, 0.07, b.wid + 0.1, front + 0.08, 0.27, 0);                                           // a body-coloured splitter
      else box(0.3, 0.08, b.wid + (kit >= 3 ? 0.3 : 0.12), dark, front + 0.06, 0.2, 0, body);                  // front lip
      [-1, 1].forEach((s) => (clean ? pbox(b.len * 0.5, 0.12, 0.1, 0, 0.3, s * (b.wid / 2 + 0.04))           // side skirts
        : box(b.len * 0.5, 0.1, 0.1, dark, 0, 0.22, s * (b.wid / 2 + 0.04), body)));
    }
    if (kitId === 'rally') {
      [1, -1].forEach((fx) => [-1, 1].forEach((s) => box(0.04, 0.34, 0.32, 0x15181f, fx * archX - 0.5, 0.26, s * (b.wid / 2 - 0.16), body)));   // mud flaps
      const spot = mat(0xfff6d8, { emissive: 0xb8a060 });
      [-0.55, -0.2, 0.2, 0.55].forEach((z) => {   // round spotlights on the bumper
        const lamp = mesh(new THREE.CylinderGeometry(0.11, 0.11, 0.08, 10), spot, front + 0.1, 0.5, z * b.wid / 2 * 1.1, body);
        lamp.rotation.z = Math.PI / 2;
        box(0.05, 0.24, 0.05, dark, front + 0.06, 0.36, z * b.wid / 2 * 1.1, body);
      });
      box(0.4, 0.08, 0.34, dark, roofX - 0.05, roofY + 0.1, 0, body).add(box(0.05, 0.06, 0.3, 0x0b0e15, 0.15, 0.02, 0));   // a roof vent
    }
    if (kitId === 'trackday') {
      [[front + 0.08, -0.32], [rear - 0.08, 0.32]].forEach(([x, z]) => box(0.16, 0.06, 0.08, 0xe5484d, x, 0.36, z, body).add(box(0.06, 0.12, 0.08, 0xe5484d, Math.sign(x) * 0.07, 0.06, 0)));   // tow hooks
      [-0.4, 0.4].forEach((z) => { const pin = mesh(new THREE.CylinderGeometry(0.05, 0.05, 0.04, 8), chrome, front - 0.2, A.hood(front - 0.2) + 0.02, z * b.wid / 2, body); });   // bonnet pins
      onBoot(0.32, 0.08, rear + 0.24, deckY, TILT);                                                                // a small ducktail
      const num = 1 + (c.id * 7) % 98, tex = roundel(num);
      [-1, 1].forEach((s) => {   // a racing number on each door
        const r = mesh(new THREE.CircleGeometry(0.27, 20), new THREE.MeshBasicMaterial({ map: tex, transparent: true, alphaTest: 0.4 }), -0.15, 0.62, s * (b.wid / 2 + 0.006), body);
        r.rotation.y = s > 0 ? 0 : Math.PI;
      });
    }
    if (kitId === 'clean') {
      onBoot(0.5, 0.12, rear + 0.2, deckY, TILT);                                                                  // a ducktail
      const strip = box(0.06, 0.13, b.wid * 0.74, 0x0b0e15, cabFront - A.tf * 0.82, A.hood(cabFront) + A.cabH * 0.86, 0, body);       // a sun strip across the windscreen
      strip.rotation.z = Math.atan2(A.tf, A.cabH);
    }
    if (kit >= 2) {
      const out = late === 'widebody' ? 0.32 : late === 'kaido' ? 0.28 : kit >= 3 ? 0.2 : 0.13;                   // wide arches
      if (!shaped) [1, -1].forEach((fx) => [-1, 1].forEach((s) => {   // a shaped body has flares that follow its arches built in
        if (late === 'kaido') pbox(1.1, 0.34, out, fx * archX, 0.78, s * (b.wid / 2 + out / 2 - 0.01));   // boxy flares
        else if (kitId === 'boosted') box(1.0, 0.16, out, 0xe5484d, fx * archX, 0.8, s * (b.wid / 2 + out / 2 - 0.01), body);   // red arch flares
        else pbox(1.0, 0.16, out, fx * archX, 0.8, s * (b.wid / 2 + out / 2 - 0.01));
        if (late === 'widebody') for (let k = -1; k <= 1; k++) box(0.06, 0.06, 0.04, 0xd7dde8, fx * archX + k * 0.4, 0.86, s * (b.wid / 2 + out + 0.01), body);   // bolts
      }));
      if (kitId === 'twinturbo') for (let k = 0; k < 3; k++) box(0.05, 0.05, b.wid * 0.62, 0x0b0e15, front + 0.02, 0.4 + k * 0.09, 0, body);   // a vented bumper
      else if (!shaped) box(0.1, 0.2, b.wid * 0.6, 0xcfd6e2, front + 0.08, 0.38, 0, body);                                      // front-mount intercooler
    }
    /* A turbo poking up through the bonnet: the snail-shaped housing across the car, and a chrome intake trumpet on top. */
    const turbo = (x, z, r) => {
      box(r * 2.6, 0.03, r * 2.6, 0x0b0e15, x, hoodY + 0.005, z, body);                                                    // the hole in the bonnet
      const housing = mesh(new THREE.CylinderGeometry(r, r, r * 1.1, 14), metal, x, hoodY + r * 0.45, z, body);
      housing.rotation.x = Math.PI / 2;
      mesh(new THREE.CylinderGeometry(r * 0.55, r * 0.55, r * 0.4, 12), metal, x, hoodY + r * 0.45, z + r * 0.7, body).rotation.x = Math.PI / 2;
      mesh(new THREE.CylinderGeometry(r * 0.78, r * 0.5, r * 0.9, 14), chrome, x, hoodY + r * 1.45 + r * 0.45, z, body);   // the trumpet, flaring out at the top
      mesh(new THREE.TorusGeometry(r * 0.74, r * 0.08, 6, 16), chrome, x, hoodY + r * 1.9 + r * 0.45, z, body).rotation.x = Math.PI / 2;
    };
    if (kitId === 'twinturbo') {
      [-1, 1].forEach((s) => turbo(bonnetX, s * b.wid * 0.2, 0.17));
      [-1, 1].forEach((s) => {   // side-exit exhausts, ahead of the rear wheels
        const tip = mesh(new THREE.CylinderGeometry(0.07, 0.06, 0.22, 10), chrome, -archX + 0.62, 0.32, s * (b.wid / 2 + 0.06), body);
        tip.rotation.x = Math.PI / 2;
      });
    }
    /* A scoop on the bonnet: a raised hood, its open mouth facing forward, and a slope down to the bonnet behind it. */
    const hoodScoop = (len, wide, high, painted) => {
      const x = bonnetX + 0.05, y = hoodY + high / 2, part = (w, h, d, px, py, pz) => (painted ? pbox(w, h, d, px, py, pz) : box(w, h, d, dark, px, py, pz, body));
      part(len, high, wide, x, y, 0);
      box(0.03, high * 0.62, wide * 0.84, 0x0b0e15, x + len / 2 + 0.006, y - high * 0.08, 0, body);              // the mouth
      const back = part(0.3, 0.05, wide, x - len / 2 - 0.13, hoodY + high * 0.45, 0);                               // sloping down behind
      back.rotation.z = Math.atan2(high, 0.3) * 0.9;
    };
    if (kitId === 'pro') hoodScoop(0.55, b.wid * 0.38, 0.12, true);                                                // a low, wide scoop
    if (late === 'widebody') hoodScoop(0.5, b.wid * 0.3, 0.16, false);                                            // a carbon one, a little taller
    if (late === 'kaido') hoodScoop(0.7, b.wid * 0.46, 0.24, true);                                               // a big boxy one, kaido style
    if (kitId === 'boosted') {   // a big supercharger through the bonnet: a ribbed blower case, its drive pulley and belt, a scoop on top
      const L = Math.min(0.8, (front - cabFront) * 0.62), x = bonnetX, top = hoodY;
      box(L + 0.14, 0.03, 0.62, 0x0b0e15, x, top + 0.005, 0, body);                                              // the hole in the bonnet
      box(L, 0.1, 0.5, dark, x, top + 0.05, 0, body);                                                             // the manifold under it
      mesh(new THREE.BoxGeometry(L, 0.26, 0.42), metal, x, top + 0.23, 0, body);                                  // the blower case
      for (let k = 0; k < 5; k++) box(0.04, 0.04, 0.46, 0xcfd6e2, x - L / 2 + 0.08 + k * (L - 0.16) / 4, top + 0.37, 0, body);   // ribs across the top
      [-1, 1].forEach((sd) => box(L * 0.9, 0.04, 0.03, 0xcfd6e2, x, top + 0.23, sd * 0.225, body));               // a rib down each side
      const pulley = mesh(new THREE.CylinderGeometry(0.12, 0.12, 0.08, 14), flat, x + L / 2 + 0.05, top + 0.2, 0.08, body);   // the drive pulley
      pulley.rotation.z = Math.PI / 2;
      box(0.05, 0.3, 0.1, 0x15181f, x + L / 2 + 0.06, top + 0.06, 0.08, body);                                  // its belt, down to the engine
      mesh(new THREE.BoxGeometry(L * 0.5, 0.2, 0.36), chrome, x + L * 0.08, top + 0.46, 0, body);                 // the scoop on top
      box(0.03, 0.14, 0.3, 0x0b0e15, x + L * 0.08 + L * 0.25 + 0.005, top + 0.46, 0, body);                       // its mouth, facing forward
    }
    if (kit >= 3 && late !== 'kaido') {
      [-1, 1].forEach((s) => { const m = box(0.34, 0.05, 0.3, dark, front - 0.05, 0.52, s * (b.wid / 2 + 0.1), body); m.rotation.z = -0.3; });   // canards
      if (!late) box(0.5, 0.13, 0.42, dark, roofX + 0.1, roofY + 0.12, 0, body);                                  // roof scoop
      [-0.5, 0, 0.5].forEach((z) => box(0.4, 0.2, 0.05, dark, rear - 0.08, 0.26, z * b.wid * 0.6, body));        // diffuser fins
    }
    if (late === 'widebody') {
      box(0.5, 0.06, b.wid + 0.5, dark, front + 0.22, 0.14, 0, body);                                              // deep splitter
      [-1, 1].forEach((s) => [-0.3, 0.3].forEach((x) => box(0.05, 0.16, 0.12, dark, x * b.len, 0.3, s * (b.wid / 2 + 0.1), body)));   // skirt fins
      onBoot(0.5, 0.12, rear + 0.2, deckY, TILT).scale.z = 0.94 / 0.92;                                            // ducktail
    }
    if (late === 'timeattack') {
      const wy = 2.05, wx = rear + 0.1;                                                                             // two-element wing on tall end plates
      const main = box(0.85, 0.08, b.wid + 0.5, dark, wx, wy, 0, body, true), flap = box(0.5, 0.06, b.wid + 0.5, dark, -0.25, 0.22, 0, main);
      main.rotation.z = -0.14;                                                                                      // about 8 degrees
      flap.rotation.z = -(0.44 - 0.14);                                                                             // the flap about 25 degrees, above and behind
      [-1, 1].forEach((s) => { pbox(1.2, 0.8, 0.06, wx, wy, s * (b.wid / 2 + 0.25)); box(0.1, wy - postY, 0.08, dark, wx + 0.1, (wy + postY) / 2, s * b.wid * 0.25, body); });
      [-1, 1].forEach((s) => { const m = box(0.3, 0.05, 0.26, dark, front - 0.25, 0.4, s * (b.wid / 2 + 0.12), body); m.rotation.z = -0.35; });   // second canards
      [-0.25, 0.25].forEach((z) => box(0.6, 0.04, 0.14, 0x15181f, front - 0.7, A.hood(front - 0.7) + 0.01, z * b.wid, body));          // bonnet vents
      [-0.75, -0.25, 0.25, 0.75].forEach((z) => box(0.6, 0.3, 0.05, dark, rear - 0.2, 0.3, z * b.wid * 0.5, body));   // big diffuser
    }
    if (late === 'kaido') {
      box(0.9, 0.06, b.wid * 0.9, dark, front + 0.4, 0.2, 0, body);                                                // long chin spoiler
      [-1, 1].forEach((s) => {                                                                                     // pipes up past the roof, leaning back
        const lean = 0.52, len = 2, base = { x: rear - 0.14, y: 0.42 };                                           // out of the bumper, 30 degrees back
        const top = { x: base.x - Math.sin(lean) * len, y: base.y + Math.cos(lean) * len };
        const p = mesh(new THREE.CylinderGeometry(0.08, 0.08, len, 8), mat(0xcfd6e2), (base.x + top.x) / 2, (base.y + top.y) / 2, s * 0.32, body);
        p.rotation.z = lean;                                                                                       // the top swings back, away from the wing
        box(0.16, 0.12, 0.16, dark, rear - 0.07, 0.42, s * 0.32, body);                                            // a bracket on the bumper
        const tip = mesh(new THREE.CylinderGeometry(0.11, 0.09, 0.3, 8), mat(0xeef2f8), top.x - 0.06, top.y + 0.08, s * 0.32, body);
        tip.rotation.z = lean + 0.35;                                                                              // a chrome tip, turned out a little more
      });
      const wy = 2.45, wx = rear + 0.4;                                                                            // a tall wing on long posts
      const blade = box(0.8, 0.08, b.wid + 0.3, dark, wx, wy, 0, body, true);
      blade.rotation.z = -0.21;                                                                                    // about 12 degrees, front edge down
      [-1, 1].forEach((s) => {
        box(0.12, wy - postY, 0.08, dark, wx + 0.05, (wy + postY) / 2, s * b.wid * 0.3, body);                      // posts
        pbox(0.95, 0.42, 0.06, wx, wy + 0.04, s * (b.wid / 2 + 0.18));                                            // end plates, in the body colour
      });
    }
    const flame = mesh(new THREE.ConeGeometry(0.2, 0.9, 6), new THREE.MeshBasicMaterial({ color: 0xffa21f }),
      -b.len / 2 - 0.5, 0.36, -b.wid * 0.25, body);
    flame.rotation.z = Math.PI / 2;
    flame.visible = false;

    // wheels: a plain disc, or a dark barrel with spokes in the rim colour on the outside face
    const rimDef = D.RIMS.find((r) => r.id === c.rims) || D.RIMS[0], track = A.track;
    const tireGeo = new THREE.CylinderGeometry(0.4, 0.4, 0.3, 12), rimGeo = new THREE.CylinderGeometry(rimDef.r, rimDef.r, 0.32, 10);
    const spokeGeo = new THREE.BoxGeometry(rimDef.r, 0.075, 0.04), hubGeo = new THREE.CylinderGeometry(0.08, 0.08, 0.36, 8);
    const wheels = [], rimCol = new THREE.Color(rimDef.color), light = rimCol.r * 0.3 + rimCol.g * 0.59 + rimCol.b * 0.11 > 0.55;
    const shapedGeo = shaped ? shapedWheel(rimDef, A.wheelR) : null;
    [1, -1].forEach((fx) => [1, -1].forEach((side) => {
      const pivot = new THREE.Group(), camber = new THREE.Group(), spin = new THREE.Group();   // steer, camber, then the wheel turning on its axle
      pivot.position.set(fx * archX, A.wheelY, side * (A.wheelZ + track));
      pivot.add(camber); camber.add(spin);
      g.add(pivot);
      wheels.push({ pivot, camber, spin, front: fx > 0, side });
      if (shaped) { mesh(shapedGeo[side > 0 ? 0 : 1], SOLID, 0, 0, 0, spin); return; }   // one piece: tyre, rim and all
      const tire = mesh(tireGeo, mat(0x15181f), 0, 0, 0, spin);
      const rim = mesh(rimGeo, mat(rimDef.spokes ? 0x1e222b : rimDef.color), 0, 0, 0, spin);
      tire.rotation.x = rim.rotation.x = Math.PI / 2;
      if (rimDef.spokes) {
        mesh(hubGeo, mat(rimDef.color), 0, 0, 0, spin).rotation.x = Math.PI / 2;
        for (let k = 0; k < rimDef.spokes; k++) {
          const a = k / rimDef.spokes * Math.PI * 2;
          mesh(spokeGeo, mat(rimDef.color), Math.cos(a) * rimDef.r / 2, Math.sin(a) * rimDef.r / 2, side * 0.17, spin).rotation.z = a;
        }
      }
      // five lug nuts (and on plain steel wheels a ring of holes), one batch per wheel, so the turning shows on every rim
      const lugs = new Batch(), face = side * (rimDef.spokes ? 0.19 : 0.17);
      for (let k = 0; k < 5; k++) {
        const a = k / 5 * Math.PI * 2 + 0.3;
        lugs.add(0.05, 0.05, 0.04, light ? 0x3a4050 : 0xd7dde8, Math.cos(a) * 0.11, Math.sin(a) * 0.11, face);
        if (rimDef.id === 'steel') lugs.add(0.06, 0.06, 0.02, 0x2a3142, Math.cos(a + 0.63) * 0.17, Math.sin(a + 0.63) * 0.17, side * 0.162);
      }
      lugs.build(spin, false);
    }));
    // underglow: a soft coloured light on the ground under the car
    const gdef = D.GLOWS.find((x) => x.id === c.glow);
    if (gdef && gdef.cost > 0) {
      const gm = new THREE.MeshBasicMaterial({ color: gdef.color, vertexColors: true, transparent: true, depthWrite: false, blending: THREE.AdditiveBlending });
      mesh(lightPool((b.len + 1.6) / 2, (b.wid + 1.4) / 2), gm, 0, 0.06, 0, g).renderOrder = 2;
      [-1, 1].forEach((s) => mesh(new THREE.BoxGeometry(b.len * 0.8, 0.05, 0.08), new THREE.MeshBasicMaterial({ color: gdef.color }), 0, 0.2, s * (b.wid / 2 - 0.1), body));
      if (gdef.rainbow) anim.push((t) => gm.color.setHSL((t * 0.12) % 1, 1, 0.55));
    }
    return { g, body, wheels, flame, anim, len: b.len, wid: b.wid, setLamps: (on) => { if (pods) pods.visible = !!on; } };
  }
  /* Light on the ground, drawn additively with brightness in the vertex colours (black adds nothing).
     No textures: some browsers add noise to canvas pixels, which showed up as coloured spots in the light. */
  function lightMesh(rows, cols, at) {   // at(u, v) -> [x, z, brightness], u and v from 0 to 1
    const pos = [], col = [], idx = [];
    for (let r = 0; r <= rows; r++) for (let c = 0; c <= cols; c++) {
      const p = at(r / rows, c / cols);
      pos.push(p[0], 0, p[1]); col.push(p[2], p[2], p[2]);
    }
    for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
      const a = r * (cols + 1) + c, b2 = a + cols + 1;
      idx.push(a, a + 1, b2, a + 1, b2 + 1, b2);
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
    g.setAttribute('color', new THREE.Float32BufferAttribute(col, 3));
    g.setIndex(idx);
    return g;
  }
  /* A soft oval pool of light with half-sizes hx and hz: bright in the middle, gone at the edge. */
  const lightPool = (hx, hz) => lightMesh(6, 28, (u, v) => { const a = v * Math.PI * 2; return [Math.cos(a) * hx * u, Math.sin(a) * hz * u, Math.pow(1 - u, 1.4) * 0.9]; });
  /* One headlight's beam on the road, starting at the lamp (the origin) and pointing along +x:
     narrow and bright at the car, wider and fainter with distance, soft at the sides. */
  const headlightBeam = (len, w0, w1) => lightMesh(14, 8, (u, v) => {
    const side = v * 2 - 1, w = w0 + (w1 - w0) * u;
    return [u * len, side * w, Math.min(1, u * 9) * Math.pow(1 - u, 1.5) * Math.pow(1 - side * side, 1.3) * 0.55];
  });
  /* ---------- The Aircraft Carrier "Adrift" ----------
     A giant carrier built round a flight-deck rectangle [x0, x1] x [z0, z1] that holds the venue (the bow points to -z):
     the deck runs on forward into a bow and back to a square stern, with an angled landing deck jutting out to port.
     Under it the hull flares in to a red waterline. Then the island on the starboard side, catapults and jets at the
     bow, deck-edge lifts, nets, gun mounts, lifeboats, anchors, "08" and "ADRIFT", a bow wave and a wake.
     o: { x0, x1, z0, z1, top (deck height), sea (sea level), island: { z, s (size) }, jet (jet size) }.
     Returns { group, update(t) }: update scrolls the wake. Sizes of the fittings follow the deck's width. */
  function makeCarrier(o) {
    const { x0, x1, z0, z1, top, sea } = o, W = x1 - x0, cx = (x0 + x1) / 2, k = W / 116;
    const group = new THREE.Group(), b = new Batch(), glass = new Batch(), isl = new Batch();   // isl: the island, which casts a shadow
    group.name = 'carrier';
    // the deck's outline (x, z), clockwise from the stern's port corner; `base` leaves out the angled landing deck
    const bowAt = z0 - 0.35 * W, tip = z0 - 1.43 * W;
    const side = (sgn) => [[cx + sgn * W / 2, bowAt], [cx + sgn * (W / 2 - 0.08 * W), z0 - 0.82 * W], [cx + sgn * (W / 2 - 0.25 * W), z0 - 1.2 * W], [cx + sgn * 0.06 * W, tip]];
    const stern = z1 + 0.05 * W;
    const port = side(-1), star = side(1).reverse();
    const sponson = [[x0, z0 + 0.94 * W], [x0 - 0.16 * W, z0 + 0.68 * W], [x0 - 0.16 * W, z0 + 0.2 * W], [x0, z0 - 0.14 * W]];
    const base = [[x0, stern]].concat(port, star, [[x1, stern]]);
    const deck = [[x0, stern]].concat(sponson, port, star, [[x1, stern]]);
    // a polygon moved in by d (each corner along the bisector of its two edges)
    const area = (pts) => pts.reduce((t, p, i) => { const q = pts[(i + 1) % pts.length]; return t + p[0] * q[1] - q[0] * p[1]; }, 0);
    const inset = (pts, d) => {
      const sg = area(pts) > 0 ? 1 : -1, n = pts.length;
      return pts.map((p, i) => {
        const a = pts[(i + n - 1) % n], c = pts[(i + 1) % n];
        const e1 = [p[0] - a[0], p[1] - a[1]], e2 = [c[0] - p[0], c[1] - p[1]], l1 = Math.hypot(e1[0], e1[1]) || 1, l2 = Math.hypot(e2[0], e2[1]) || 1;
        const n1 = [-e1[1] / l1 * sg, e1[0] / l1 * sg], n2 = [-e2[1] / l2 * sg, e2[0] / l2 * sg];
        let bx = n1[0] + n2[0], bz = n1[1] + n2[1]; const bl = Math.hypot(bx, bz) || 1; bx /= bl; bz /= bl;
        const m = Math.max(0.3, bx * n1[0] + bz * n1[1]);
        return [p[0] + bx * d / m, p[1] + bz * d / m];
      });
    };
    /* The sides of a block with this outline, from y0 up to y1. Only the sides: the tops of the hull's blocks are
       hidden under the deck, and drawing them anyway cost frame rate. No shadows of their own. */
    const walls = (pts, y0, y1, color) => {
      const pos = [], n = pts.length;
      for (let i = 0; i < n; i++) {
        const p = pts[i], q = pts[(i + 1) % n];
        pos.push(p[0], y0, p[1], q[0], y0, q[1], q[0], y1, q[1], p[0], y0, p[1], q[0], y1, q[1], p[0], y1, p[1]);
      }
      const geo = new THREE.BufferGeometry();
      geo.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
      geo.computeVertexNormals();
      return mesh(geo, new THREE.MeshLambertMaterial({ color, side: THREE.DoubleSide }), 0, 0, 0, group);
    };
    const slab = (pts, y0, y1, color) => {   // the deck: its sides, and a flat top that receives the venue's shadows
      walls(pts, y0, y1, color);
      const geo = new THREE.ShapeGeometry(new THREE.Shape(pts.map((p) => new THREE.Vector2(p[0], -p[1]))));
      geo.rotateX(-Math.PI / 2);
      const m = mesh(geo, mat(color), 0, y1, 0, group);
      m.receiveShadow = true;
      return m;
    };
    const H = top - sea, deckT = 2.6 * k;
    slab(deck, top - deckT, top, 0x5a606c);                                         // the flight deck
    const upper = inset(base, 0.03 * W), lower = inset(base, 0.075 * W);
    walls(upper, sea + 0.3 * H, top - deckT, 0x4f5562);                            // the hull, flaring in towards the sea
    walls(lower, sea - 2, sea + 0.3 * H, 0x474d59);
    walls(inset(base, 0.073 * W), sea - 0.4, sea + 0.9 * k, 0x9e3a35);             // red at the waterline
    walls(upper, top - deckT - 0.05, top - deckT, 0x4f5562);
    // along every edge of the deck: a dark lip, and safety nets hanging out over the side
    const edges = (pts, fn) => pts.forEach((p, i) => { const q = pts[(i + 1) % pts.length]; fn(p, q); });
    const sgDeck = area(deck) > 0 ? 1 : -1;
    edges(deck, (p, q) => {
      const dx = q[0] - p[0], dz = q[1] - p[1], L = Math.hypot(dx, dz), ry = Math.atan2(-dz, dx), nx = dz / L * sgDeck, nz = -dx / L * sgDeck;
      b.add(L, 0.5 * k, 0.6 * k, 0x2a3142, (p[0] + q[0]) / 2, top + 0.1 * k, (p[1] + q[1]) / 2, ry);
      for (let t = 2 * k; t < L - 2 * k; t += 4 * k) {
        const x = p[0] + dx * t / L - nx * 1.3 * k, z = p[1] + dz * t / L - nz * 1.3 * k;
        b.add(3.6 * k, 0.08 * k, 2.4 * k, 0x3a3f4a, x, top - 0.25 * k, z, ry);
      }
    });
    // down the hull sides: hangar openings, lifeboats, small gun mounts on the corners
    const sx = x1 - 0.03 * W, px = x0 + 0.03 * W, midY = (sea + 0.3 * H + top - deckT) / 2, hullH = top - deckT - (sea + 0.3 * H);
    [-1, 1].forEach((sg) => {
      const x = sg > 0 ? sx : px;
      [0.15, 0.45, 0.75].forEach((f) => b.add(0.4 * k, hullH * 0.45, 12 * k, 0x1b2130, x + sg * 0.15 * k, midY, z0 + f * (z1 - z0)));
      for (let f = 0.05; f < 0.95; f += 0.09) b.add(1.2 * k, 1 * k, 3 * k, 0xff6b2c, x + sg * 0.7 * k, top - deckT - 1.4 * k, z0 + f * (z1 - z0));
    });
    const gun = (x, z) => {
      b.add(3 * k, 1.6 * k, 3 * k, 0x8d949f, x, top + 0.8 * k, z).add(1.6 * k, 2.4 * k, 1.6 * k, 0xf1f3f6, x, top + 2.6 * k, z).add(0.4 * k, 0.4 * k, 2.6 * k, 0x2a3142, x, top + 1.6 * k, z - 1.8 * k);
    };
    gun(x0 + 3 * k, stern - 3 * k); gun(x1 - 3 * k, stern - 3 * k); gun(port[0][0] + 3 * k, bowAt - 4 * k); gun(star[3][0] - 3 * k, bowAt - 4 * k);
    // anchors at the bow, and its hawse pipes
    [-1, 1].forEach((sg) => {
      const p = side(sg)[1], x = p[0] - sg * 0.06 * W, z = p[1] + 0.03 * W;
      b.add(1.4 * k, 4 * k, 3 * k, 0x2a3142, x, top - deckT - 3 * k, z).add(1.6 * k, 1.6 * k, 1.6 * k, 0x15181f, x, top - deckT - 0.8 * k, z);
    });
    // the bow: catapult tracks, a dashed centre line and the foul lines along the edges
    [-0.12, 0.1].forEach((f) => b.add(0.35 * k, 0.04, z0 - 0.1 * W - (z0 - 1.12 * W), 0x2a3142, cx + f * W, top + 0.04, (z0 - 0.1 * W + z0 - 1.12 * W) / 2));
    for (let z = z0 - 0.05 * W; z > tip + 0.1 * W; z -= 8 * k) b.add(0.3 * k, 0.04, 4 * k, 0xf4f6fa, cx, top + 0.04, z);
    [-1, 1].forEach((sg) => b.add(0.3 * k, 0.04, 0.5 * W, 0xffcf33, cx + sg * 0.4 * W, top + 0.04, bowAt + 0.2 * W));
    // jets on the catapults, a blast shield raised behind each
    const js = o.jet || 1;
    const jet = (x, z) => {   // nose to -z, wings folded
      b.add(1.8 * js, 1.6 * js, 12 * js, 0x8d949f, x, top + 1.5 * js, z).add(7 * js, 0.25 * js, 4 * js, 0x8d949f, x, top + 1.7 * js, z + 1 * js);
      b.add(0.25 * js, 2.6 * js, 2 * js, 0x8d949f, x, top + 3 * js, z + 5.2 * js).add(4 * js, 0.2 * js, 1.6 * js, 0x8d949f, x, top + 1.8 * js, z + 5.2 * js);
      b.add(1.2 * js, 0.9 * js, 2.4 * js, 0x2a3142, x, top + 2.5 * js, z - 3 * js);
      const shield = mesh(new THREE.BoxGeometry(7 * js, 0.3 * js, 3.4 * js), mat(0x6c7380), x, top + 1.3 * js, z + 9.5 * js, group);
      shield.rotation.x = 0.95;
    };
    jet(cx - 0.12 * W, z0 - 0.42 * W); jet(cx + 0.1 * W, z0 - 0.55 * W);
    // deck-edge lifts: one level with the deck behind the island, one lowered on the port side near the stern
    const lz = (o.island ? o.island.z : z0) - 0.32 * W;
    b.add(14 * k, deckT, 16 * k, 0x63697a, x1 + 7 * k, top - deckT / 2, lz).add(14 * k, 0.04, 0.3 * k, 0xffcf33, x1 + 7 * k, top + 0.03, lz - 8 * k).add(14 * k, 0.04, 0.3 * k, 0xffcf33, x1 + 7 * k, top + 0.03, lz + 8 * k);
    b.add(14 * k, 1.2 * k, 16 * k, 0x63697a, x0 - 7 * k, top - deckT - 6 * k, z1 - 0.3 * W).add(0.6 * k, 6 * k, 16 * k, 0x2a3142, x0 - 13.7 * k, top - deckT - 3 * k, z1 - 0.3 * W);
    // the island
    const words = [];
    const word = (text, w, h, x, y, z, ry) => {   // white lettering painted on
      const tex = textTexture(text, 'rgba(0,0,0,0)', '#f4f6fa', 512, Math.round(512 * h / w), Math.round(512 * h / w * 0.78));
      const m = mesh(new THREE.PlaneGeometry(w, h), new THREE.MeshBasicMaterial({ map: tex, transparent: true, alphaTest: 0.4 }), x, y, z, group);
      m.rotation.y = ry; words.push(m);
    };
    if (o.island) {
      const s = o.island.s || 1, iz = o.island.z, ix = x1 - 4.5 * s - 2.5 * k, grey = 0x6c7380;
      isl.add(9 * s, 14 * s, 26 * s, grey, ix, top + 7 * s, iz);
      isl.add(8.4 * s, 5 * s, 20 * s, grey, ix, top + 16.5 * s, iz + 1 * s);
      isl.add(8 * s, 3 * s, 14 * s, grey, ix, top + 20.5 * s, iz + 2 * s);
      isl.add(6 * s, 2 * s, 9 * s, 0x2a3142, ix, top + 23 * s, iz + 2 * s);
      glass.add(8.6 * s, 1.3 * s, 20.2 * s, 0x2b5d8f, ix, top + 17.4 * s, iz + 1 * s).add(8.2 * s, 1.2 * s, 14.2 * s, 0x2b5d8f, ix, top + 21 * s, iz + 2 * s);   // bridge windows
      isl.add(3.2 * s, 5 * s, 4 * s, 0x5a606c, ix, top + 24 * s, iz - 6 * s).add(3.4 * s, 0.6 * s, 4.2 * s, 0x15181f, ix, top + 26.6 * s, iz - 6 * s);   // the exhaust stack
      isl.add(0.9 * s, 16 * s, 0.9 * s, 0x2a3142, ix, top + 32 * s, iz + 2 * s);   // the mast, its yards and aerials
      isl.add(7 * s, 0.4 * s, 0.4 * s, 0x2a3142, ix, top + 33 * s, iz + 2 * s).add(5 * s, 0.4 * s, 0.4 * s, 0x2a3142, ix, top + 37 * s, iz + 2 * s);
      isl.add(0.3 * s, 6 * s, 0.3 * s, 0x2a3142, ix + 2.5 * s, top + 36 * s, iz + 2 * s).add(0.3 * s, 5 * s, 0.3 * s, 0x2a3142, ix - 2.5 * s, top + 35.5 * s, iz + 2 * s);
      isl.add(4 * s, 3 * s, 0.6 * s, 0xdfe4ec, ix, top + 27.5 * s, iz + 7.5 * s).add(3 * s, 3 * s, 0.6 * s, 0xdfe4ec, ix, top + 27.5 * s, iz - 2 * s);   // radar panels
      const radar = mesh(new THREE.BoxGeometry(5 * s, 0.8 * s, 1 * s), mat(0xdfe4ec), ix, top + 40.5 * s, iz + 2 * s, group);
      o.radar = radar;
      [-1, 1].forEach((sg) => {
        word('08', 7 * s, 5 * s, ix + sg * (4.5 * s + 0.06), top + 10 * s, iz + 4 * s, sg * Math.PI / 2);
        word('ADRIFT', 16 * s, 2.6 * s, ix + sg * (4.5 * s + 0.06), top + 4.4 * s, iz + 2 * s, sg * Math.PI / 2);
      });
    }
    // "08" on both sides of the bow, "ADRIFT" across the stern
    const bowZ = bowAt + 0.06 * W, upTop = top - deckT, upMid = (upTop + sea + 0.3 * H) / 2;
    word('08', 0.2 * W, 0.12 * W, sx + 0.1, upMid, bowZ, Math.PI / 2);
    word('08', 0.2 * W, 0.12 * W, px - 0.1, upMid, bowZ, -Math.PI / 2);
    word('ADRIFT', 0.5 * W, 0.08 * W, cx, upMid, stern - 0.03 * W + 0.1, 0);
    b.build(group, false); glass.build(group, false); isl.build(group, true);
    // the sea round her: a bow wave and a long wake, the wake's foam drifting back
    const foam = new THREE.MeshBasicMaterial({ color: 0xf4fbff, transparent: true, opacity: 0.55, depthWrite: false });
    [-1, 1].forEach((sg) => {
      [[0.8, 0.9, 3], [0.62, 0.6, 2]].forEach(([ang, f, wd]) => {   // two lines of foam spreading out from the bow, clear of its flare
        const len = f * W, a = sg * ang, wx = cx + Math.sin(a) * len / 2, wz = tip - 3 * k + Math.cos(a) * len / 2;
        const w = mesh(new THREE.BoxGeometry(wd * k, 0.05, len), foam, wx, sea + 0.05, wz, group);
        w.rotation.y = a;
      });
    });
    const c = document.createElement('canvas'); c.width = 128; c.height = 512;
    const g = c.getContext('2d');
    for (let i = 0; i < 900; i++) {   // streaks of foam, thick down the middle, thinning out to the sides
      const u = (Math.random() - 0.5) * Math.random() * 2;
      g.fillStyle = 'rgba(244,251,255,' + (0.12 + Math.random() * 0.35) * (1 - Math.abs(u)) + ')';
      g.fillRect(64 + u * 62, Math.random() * 512, 1 + Math.random() * 2.5, 6 + Math.random() * 26);
    }
    const wakeTex = new THREE.CanvasTexture(c);
    wakeTex.wrapT = THREE.RepeatWrapping; wakeTex.repeat.set(1, 5);
    // the wake fades into the sea with distance: its colour runs from white to the sea's, along its length
    const wakeLen = 6 * W, wakeGeo = new THREE.PlaneGeometry(0.55 * W, wakeLen, 1, 24), wp = wakeGeo.attributes.position, wc = [];
    const seaCol = new THREE.Color(o.seaColor || 0x2a76b8), white = new THREE.Color(0xffffff), tmpC = new THREE.Color();
    for (let i = 0; i < wp.count; i++) { const f = 0.5 - wp.getY(i) / wakeLen; tmpC.copy(white).lerp(seaCol, Math.min(1, Math.pow(Math.max(0, f), 0.8))); wc.push(tmpC.r, tmpC.g, tmpC.b); }
    wakeGeo.setAttribute('color', new THREE.Float32BufferAttribute(wc, 3));
    const wake = mesh(wakeGeo, new THREE.MeshBasicMaterial({ map: wakeTex, vertexColors: true, transparent: true, opacity: 0.9, depthWrite: false }),
      cx, sea + 0.06, stern + wakeLen / 2 - 0.02 * W, group);
    wake.rotation.x = -Math.PI / 2;
    [-1, 1].forEach((sg) => {   // the wake's edges, spreading out behind
      const a = sg * 0.12, len = 5 * W, w = mesh(new THREE.BoxGeometry(2 * k, 0.05, len), foam, cx + sg * 0.28 * W + Math.sin(a) * len / 2, sea + 0.05, stern + Math.cos(a) * len / 2, group);
      w.rotation.y = a;
    });
    const radar = o.radar;
    return {
      group, bounds: { x0: x0 - 0.16 * W - 14 * k, x1: x1 + 14 * k, z0: tip, z1: stern + wakeLen },
      update: (t) => { wakeTex.offset.y = t * 0.06; if (radar) radar.rotation.y = t * 1.4; },   // + moves the foam away from the stern
    };
  }
  /* An escort ship: a grey hull with a pointed bow, a superstructure and a mast, and a short wake. */
  function makeEscort(len, sea) {
    const g = new THREE.Group(), w = len * 0.13, b = new Batch();
    const shape = new THREE.Shape([[-w / 2, len / 2], [w / 2, len / 2], [w / 2, -len * 0.2], [0, -len / 2], [-w / 2, -len * 0.2]].map((p) => new THREE.Vector2(p[0], -p[1])));
    const geo = new THREE.ExtrudeGeometry(shape, { depth: len * 0.09, bevelEnabled: false });
    geo.rotateX(-Math.PI / 2);
    mesh(geo, mat(0x5a606c), 0, sea - 1, 0, g, true);
    const deckY = sea - 1 + len * 0.09;
    b.add(w * 0.7, len * 0.06, len * 0.28, 0x6c7380, 0, deckY + len * 0.03, len * 0.02).add(w * 0.5, len * 0.05, len * 0.12, 0x6c7380, 0, deckY + len * 0.08, -len * 0.02);
    b.add(w * 0.66, len * 0.012, len * 0.1, 0x2b5d8f, 0, deckY + len * 0.095, -len * 0.04);
    b.add(len * 0.012, len * 0.16, len * 0.012, 0x2a3142, 0, deckY + len * 0.18, len * 0.02).add(w * 0.5, len * 0.008, len * 0.008, 0x2a3142, 0, deckY + len * 0.22, len * 0.02);
    b.add(w * 0.3, len * 0.03, len * 0.06, 0x8d949f, 0, deckY + len * 0.015, -len * 0.3).add(len * 0.006, len * 0.006, len * 0.06, 0x2a3142, 0, deckY + len * 0.03, -len * 0.34);
    b.build(g);
    const wake = mesh(new THREE.BoxGeometry(w * 1.2, 0.05, len * 1.4), new THREE.MeshBasicMaterial({ color: 0xf4fbff, transparent: true, opacity: 0.28, depthWrite: false }), 0, sea + 0.05, len * 1.2, g);
    wake.renderOrder = 1;
    return g;
  }

  /* Move a car's moving looks (a shifting paint, a rainbow underglow) along to time t. */
  const animateCar = (m, t) => { for (let i = 0; i < m.anim.length; i++) m.anim[i](t); };
  /* Turn a car's wheels for the distance it moved this frame (negative = backwards). The turn shown is capped at
     WHEEL_CAP turns a second, so spokes never strobe. While the car slides sideways
     (slip, radians) the rear wheels spin faster than the road: wheelspin. */
  const WHEEL_R = 0.4, WHEEL_CAP = 3 * Math.PI * 2;
  function spinWheels(m, dist, slip, dt) {
    if (!(dt > 0) || Math.abs(dist) > 8) dist = 0;   // a jump (placed, reset), not driving
    const roll = dist / WHEEL_R, spinUp = 1 + Math.min(2, Math.abs(slip || 0) * 3.5);
    for (let i = 0; i < m.wheels.length; i++) {
      const w = m.wheels[i], want = roll * (w.front ? 1 : spinUp), most = WHEEL_CAP * dt;
      w.spin.rotation.z = (w.spin.rotation.z - clamp(want, -most, most)) % (Math.PI * 2);   // +x is forward, so rolling forward is -z
    }
  }

  function makeMechanic(color) {
    const g = new THREE.Group();
    box(0.5, 0.5, 0.36, 0x2a3142, 0, 0.25, 0, g);
    box(0.64, 0.72, 0.44, color, 0, 0.86, 0, g, true);
    mesh(new THREE.SphereGeometry(0.27, 8, 6), mat(0xf2c9a0), 0, 1.46, 0, g);
    box(0.5, 0.14, 0.56, color, 0.04, 1.68, 0, g);
    g.scale.setScalar(2);
    return g;
  }

  /* ---------- The world ---------- */

  function World(canvas, state, hooks) {
    hooks = hooks || {};
    let theme = themeOf(state), themeId = G.place(state).id;
    setFootprint(themeId);
    let P = buildPath(trackPoints(themeId)), corners = findCorners(P);
    const tmp = { x: 0, z: 0, ang: 0, kap: 0 }, tmp2 = { x: 0, z: 0, ang: 0, kap: 0 };
    const v = new V3();

    const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' });
    const small = Math.min(root.innerWidth, root.innerHeight) < 700;
    renderer.setPixelRatio(Math.min(root.devicePixelRatio || 1, 2));
    renderer.shadowMap.enabled = true;
    renderer.shadowMap.type = THREE.PCFSoftShadowMap;
    const scene = new THREE.Scene();
    scene.background = new THREE.Color(theme.sky);
    scene.fog = new THREE.Fog(theme.sky, 200, 700);
    const camera = new THREE.PerspectiveCamera(30, 1, 5, 2500);

    const hemi = new THREE.HemisphereLight(0xffffff, 0x9bb07a, 0.72);
    scene.add(hemi);
    const sun = new THREE.DirectionalLight(0xfff1d8, 0.62);
    sun.position.set(-55, 90, 40);
    sun.castShadow = true;
    sun.shadow.mapSize.set(small ? 1024 : 2048, small ? 1024 : 2048);
    function fitShadows() {
      Object.assign(sun.shadow.camera, { left: -70 * FS, right: 70 * FS, top: 80 * FS, bottom: -80 * FS, near: 10, far: 260 * FS });
      sun.shadow.camera.updateProjectionMatrix();
    }
    fitShadows();
    sun.shadow.bias = -0.0006;
    sun.shadow.normalBias = 0.03;
    scene.add(sun);

    /* ----- Camera: fit the venue into the part of the screen the UI leaves free ----- */
    /* The normal framing is the whole venue; on a bigger footprint it is the track's middle (VIEW_FRAME of the lot),
       so cars stay a good size on screen, and the player pinches out for the rest. */
    let FIT = [], FIT_VENUE = [];
    const VENUE_TARGET = new V3();
    function framings() {
      const k = 0.72;   // share of the lot the normal view fits: the track's middle, with the pits
      const fx0 = -LOT.hx * k - 8.5, fx1 = LOT.hx + 11, fz0 = -LOT.hz * k - 9, fz1 = LOT.hz * k + 1.5;
      FIT = [[fx0, 0, fz0], [fx1, 0, fz0], [fx0, 0, fz1], [fx1, 0, fz1]].map((p) => new V3(p[0], p[1], p[2]));
      /* The Venue menu's framing: the track and the ground just around it, so new upgrades are easy to see. */
      const VZ = VENUE_FRAME_Z, vx = 0.62;
      FIT_VENUE = [[-LOT.hx * vx - 5, 0, VZ[0] * vx], [LOT.hx * vx + 7, 0, VZ[0] * vx], [-LOT.hx * vx - 5, 0, VZ[1] * vx], [LOT.hx * vx + 7, 0, VZ[1] * vx]].map((p) => new V3(p[0], p[1], p[2]));
      VENUE_TARGET.set(1, 0, (VZ[0] + VZ[1]) / 2 * vx);
      VIEW.zoomMin = 0.4;
      VIEW.x = [-48 * FS, 48 * FS]; VIEW.z = [-62 * FS, 46 * FS];
    }
    let frameMode = 'normal';
    const camDir = new V3(Math.sin(YAW) * Math.cos(EL), Math.sin(EL), Math.cos(YAW) * Math.cos(EL));
    const target = new V3(1, 0, -3);
    const inset = { top: 0, bottom: 0, topT: 0, bottomT: 0 };
    let size = { w: 1, h: 1 }, needFit = true;

    function placeCamera(dist) {
      const t = frameMode === 'venue' ? VENUE_TARGET : target;
      camera.position.copy(t).addScaledVector(camDir, dist);
      camera.lookAt(t);
      camera.updateMatrixWorld();
    }
    function fit() {
      framings();
      const w = size.w, h = size.h;
      const uw = w, uh = Math.max(140, h - inset.top - inset.bottom);
      camera.aspect = uw / uh;
      camera.clearViewOffset();
      let lo = 30, hi = 1200, x0 = 0, x1 = 0, y0 = 0, y1 = 0;
      const fits = (dist) => {
        placeCamera(dist);
        x0 = y0 = Infinity; x1 = y1 = -Infinity;
        let ok = true;
        for (const p of (frameMode === 'venue' ? FIT_VENUE : FIT)) {
          v.copy(p).project(camera);
          if (Math.abs(v.z) > 1) ok = false;
          x0 = Math.min(x0, v.x); x1 = Math.max(x1, v.x);
          y0 = Math.min(y0, v.y); y1 = Math.max(y1, v.y);
        }
        return ok && x1 - x0 <= 1.94 && y1 - y0 <= 1.92;   // only the spans matter: the picture is re-centred below
      };
      for (let i = 0; i < 24; i++) { const mid = (lo + hi) / 2; if (fits(mid)) hi = mid; else lo = mid; }
      fits(hi);
      const cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;   // slide the picture so it sits in the middle of the free area
      camera.setViewOffset(uw, uh, cx * uw / 2, -inset.top - cy * uh / 2, w, h);
      scene.fog.near = hi + 90; scene.fog.far = hi + 560;
      baseDist = hi;
      placeView();
      needFit = false;
    }

    /* ----- The player's own view: pinch or wheel to zoom, drag to scroll. The angle never changes; the normal
       framing above is zoom 1 with no scroll, and the view comes back to it with resetView(). ----- */
    const VIEW = { zoomMin: 0.75, zoomMax: 3.5, x: [-48, 48], z: [-62, 46] };   // framings() sets these per footprint
    const view = { px: 0, pz: 0, zoom: 1 };
    let baseDist = 100, viewLocked = false;
    const viewTarget = new V3(), ray = new THREE.Raycaster(), ndc = new THREE.Vector2(), ground = new THREE.Plane(new V3(0, 1, 0), 0);
    function placeView() {
      view.zoom = clamp(view.zoom, VIEW.zoomMin, VIEW.zoomMax);
      const t0 = frameMode === 'venue' ? VENUE_TARGET : target;
      view.px = clamp(view.px, VIEW.x[0] - t0.x, VIEW.x[1] - t0.x);
      const zMin = themeId === 'carrier' ? Math.min(VIEW.z[0], -LOT.hz - 200) : VIEW.z[0];   // the carrier: room to scroll up to the bow
      view.pz = clamp(view.pz, zMin - t0.z, VIEW.z[1] - t0.z);
      const t = frameMode === 'venue' ? VENUE_TARGET : target;
      viewTarget.set(t.x + view.px, 0, t.z + view.pz);
      camera.position.copy(viewTarget).addScaledVector(camDir, baseDist / view.zoom);
      camera.lookAt(viewTarget);
      camera.updateMatrixWorld();
      scene.fog.near = baseDist / view.zoom + 90 * FS; scene.fog.far = baseDist / view.zoom + 560 * FS;   // the fog keeps its distance from the camera
    }
    /* The point on the ground under a screen position (canvas pixels). */
    function groundAt(sx, sy, out) {
      ndc.set(sx / size.w * 2 - 1, 1 - sy / size.h * 2);
      ray.setFromCamera(ndc, camera);
      return ray.ray.intersectPlane(ground, out);
    }
    /* Move the view so the ground point `grab` sits under screen position (sx, sy) again. */
    const nowPt = new V3();
    function pin(grab, sx, sy) {
      if (!grab || !groundAt(sx, sy, nowPt)) return;
      view.px += grab.x - nowPt.x; view.pz += grab.z - nowPt.z;
      placeView();
    }
    const viewMoved = () => Math.abs(view.zoom - 1) > 0.01 || Math.abs(view.px) > 0.3 || Math.abs(view.pz) > 0.3;
    function resetView() { glide = null; view.px = 0; view.pz = 0; view.zoom = 1; placeView(); }
    /* 'normal' frames the whole venue; 'venue' the track close up (the Venue menu). Each starts from its own default. */
    function setFrame(mode) {
      if (mode === frameMode) return;
      frameMode = mode;
      fit();
      resetView();
    }

    /* A smooth move of the view to a spot (used to show an upgrade just bought). Any touch stops it. */
    let glide = null;
    function glideTo(px, pz, zoom, dur) {
      glide = { from: { px: view.px, pz: view.pz, zoom: view.zoom }, to: { px, pz, zoom }, t: 0, dur: dur || 0.9 };
    }
    function stepGlide(dt) {
      if (!glide) return;
      glide.t += dt;
      const k = ease(Math.min(1, glide.t / glide.dur)), f = glide.from, g = glide.to;
      view.px = lerp(f.px, g.px, k); view.pz = lerp(f.pz, g.pz, k);
      view.zoom = Math.exp(lerp(Math.log(f.zoom), Math.log(g.zoom), k));
      placeView();
      if (k >= 1) glide = null;
    }

    /* Where the venue's pieces are: every box and mesh, as rounded positions. */
    const vp = new V3();
    function venuePoints() {
      venueGroup.updateMatrixWorld(true);
      const out = [];
      const put = (x, y, z) => out.push(Math.round(x * 2) / 2 + ',' + Math.round(y * 2) / 2 + ',' + Math.round(z * 2) / 2);
      const inst = (o, n) => {
        const a = o.instanceMatrix.array;
        for (let i = 0; i < n; i++) {
          const q = i * 16;
          if (!a[q] && !a[q + 5] && !a[q + 10]) continue;   // hidden (particle pools, unused slots)
          vp.set(a[q + 12], a[q + 13], a[q + 14]).applyMatrix4(o.matrixWorld); put(vp.x, vp.y, vp.z);
        }
      };
      venueGroup.traverse((o) => {
        if (!o.isMesh) return;
        if (o.isInstancedMesh) inst(o, o.count);
        else { o.getWorldPosition(vp); put(vp.x, vp.y, vp.z); }
      });
      return out;   // the crowd is left out: fans are seated at random on every build
    }
    /* Find what a venue upgrade added (the venue built one level lower, against now) and glide there.
       Not used for now: the glide after each purchase was taken out (see README, Ideas for later). */
    function showUpgrade(lineId) {
      const lv = state.venue[lineId];
      if (!lv) return false;
      state.venue[lineId] = lv - 1; buildVenue();
      const before = new Map();
      venuePoints().forEach((k) => before.set(k, (before.get(k) || 0) + 1));
      state.venue[lineId] = lv; buildVenue(); venueSig = venueSignature();
      const added = [];
      venuePoints().forEach((k) => { const n = before.get(k) || 0; if (n) before.set(k, n - 1); else added.push(k.split(',').map(Number)); });
      if (!added.length) return false;
      // a tall piece shows up higher on screen: aim at the ground point that sits behind it in the picture
      const onGround = added.map((p) => [p[0] - camDir.x * p[1] / camDir.y, p[2] - camDir.z * p[1] / camDir.y]);
      const xs = onGround.map((p) => p[0]).sort((a, b) => a - b), zs = onGround.map((p) => p[1]).sort((a, b) => a - b);
      const pick = (arr, f) => arr[Math.min(arr.length - 1, Math.floor(arr.length * f))];
      const cx = pick(xs, 0.5), cz = pick(zs, 0.5);
      const tall = added.reduce((m, p) => Math.max(m, p[1]), 0);   // tall pieces need room above them
      const ext = Math.max(pick(xs, 0.9) - pick(xs, 0.1), pick(zs, 0.9) - pick(zs, 0.1), tall * 2, 20);
      // where the view must sit for (cx, cz) to land in the middle of the free strip: try it there, then correct
      const keep = { px: view.px, pz: view.pz, zoom: view.zoom }, zoom = clamp(36 / ext, 1, 1.6);
      const t = frameMode === 'venue' ? VENUE_TARGET : target;
      view.px = cx - t.x; view.pz = cz - t.z; view.zoom = zoom; placeView();
      const mid = groundAt(size.w / 2, inset.top + (size.h - inset.top - inset.bottom) / 2, new V3());
      const goal = { px: view.px + (mid ? cx - mid.x : 0), pz: view.pz + (mid ? cz - mid.z : 0) };
      Object.assign(view, keep); placeView();
      glideTo(goal.px, goal.pz, zoom);
      return { x: cx, z: cz, ext, pieces: added.length };
    }
    function setViewLocked(on) { viewLocked = !!on; if (on) { pointers.clear(); grab0 = null; } }

    const pointers = new Map();
    let grab0 = null, pinch0 = 0;
    const local = (e) => { const r = canvas.getBoundingClientRect(); return { x: e.clientX - r.left, y: e.clientY - r.top }; };
    function gesture() {   // the centre of the fingers, and their spread
      const ps = [...pointers.values()];
      const c = ps.reduce((a, p) => ({ x: a.x + p.x / ps.length, y: a.y + p.y / ps.length }), { x: 0, y: 0 });
      return { c, spread: ps.length > 1 ? Math.hypot(ps[0].x - ps[1].x, ps[0].y - ps[1].y) : 0 };
    }
    function regrab() {
      const g = gesture();
      grab0 = pointers.size ? groundAt(g.c.x, g.c.y, new V3()) : null;
      pinch0 = g.spread;
    }
    canvas.style.touchAction = 'none';
    canvas.addEventListener('pointerdown', (e) => {
      if (viewLocked || pointers.size >= 2) return;
      glide = null;
      try { canvas.setPointerCapture(e.pointerId); } catch (err) { /* older browsers */ }
      pointers.set(e.pointerId, local(e));
      regrab();
    });
    canvas.addEventListener('pointermove', (e) => {
      if (!pointers.has(e.pointerId)) return;
      pointers.set(e.pointerId, local(e));
      const g = gesture();
      if (pointers.size > 1 && pinch0 > 0) { view.zoom *= g.spread / pinch0; pinch0 = g.spread; placeView(); }
      pin(grab0, g.c.x, g.c.y);   // pinning the grabbed point after a zoom zooms about the fingers
    });
    const lift = (e) => { if (pointers.delete(e.pointerId)) regrab(); };
    canvas.addEventListener('pointerup', lift);
    canvas.addEventListener('pointercancel', lift);
    canvas.addEventListener('wheel', (e) => {
      if (viewLocked) return;
      e.preventDefault();
      glide = null;
      const p = local(e), grab = groundAt(p.x, p.y, new V3());
      view.zoom *= Math.exp(-e.deltaY * 0.0015);
      placeView();
      pin(grab, p.x, p.y);
    }, { passive: false });
    function resize() {
      const w = canvas.clientWidth || 1, h = canvas.clientHeight || 1;
      if (w === size.w && h === size.h) return;
      size = { w, h };
      renderer.setSize(w, h, false);
      needFit = true;
    }
    function setInsets(top, bottom, instant) {
      inset.topT = top; inset.bottomT = bottom;
      if (instant) { inset.top = top; inset.bottom = bottom; needFit = true; }
    }
    function toScreen(x, y, z) {
      v.set(x, y, z).project(camera);
      return { x: (v.x + 1) / 2 * size.w, y: (1 - v.y) / 2 * size.h };
    }

    /* ----- Scenery that belongs to the venue: ground, the lot's surface, everything around it ----- */
    const staticGroup = new THREE.Group();
    scene.add(staticGroup);
    let staticMover = null;   // something in the static scenery that moves (the carrier's wake and radar)
    function buildStatic() {
      disposeGroup(staticGroup);
      staticMover = null;
      const kind = themeId, li = theme.light || DAY_LIGHT;
      hemi.color.set(li[0]); hemi.groundColor.set(li[1]); hemi.intensity = li[2]; sun.color.set(li[3]); sun.intensity = li[4];
      const ground = mesh(new THREE.PlaneGeometry(2600, 2600), mat(theme.ground), 0, kind === 'docks' ? -1.2 : kind === 'carrier' ? -16 : -0.05, 0, staticGroup);
      ground.rotation.x = -Math.PI / 2;
      ground.receiveShadow = true;
      const rim = box(LOT.hx * 2 + 2.4, 0.3, LOT.hz * 2 + 2.4, theme.rim, 0, -0.15, 0, staticGroup);
      rim.receiveShadow = true;
      const lot = mesh(new THREE.PlaneGeometry(LOT.hx * 2, LOT.hz * 2), new THREE.MeshLambertMaterial({ map: asphaltTexture(P, theme, kind) }),
        0, 0.03, 0, staticGroup);
      lot.rotation.x = -Math.PI / 2;
      lot.receiveShadow = true;
      const pad = box(10.4, 0.3, LOT.hz * 2 - 2, theme.pad, PIT_X + 0.2, -0.12, 0, staticGroup);   // pit lane
      pad.receiveShadow = true;
      {   // the pit lane: a dashed line between it and the lot, and arrows at the entry and the exit
        const lines = new Batch();
        for (let z = -LOT.hz + 2; z < LOT.hz - 2; z += 4) lines.add(0.25, 0.04, 2.2, 0xf4f6fa, PIT_X - 5, 0.05, z);
        [-LOT.hz + 8, LOT.hz - 8].forEach((z) => { lines.add(0.5, 0.04, 3, 0xffcf33, LANE_X(), 0.05, z).add(1.6, 0.04, 0.5, 0xffcf33, LANE_X(), 0.05, z + 1.4); });
        lines.build(staticGroup, false);
      }

      const b = new Batch();
      for (let i = 0, x = -LOT.hx + 1.5; x < LOT.hx; x += 3, i++) b.add(2.9, 1, 0.6, i % 2 ? 0xe5484d : 0xf1f3f6, x, 0.5, -LOT.hz - 0.7);
      for (let i = 0, z = -LOT.hz + 1.5; z < LOT.hz; z += 3, i++) b.add(0.6, 1, 2.9, i % 2 ? 0xf1f3f6 : 0xe5484d, -LOT.hx - 0.7, 0.5, z);
      b.add(0.5, 0.8, LOT.hz * 2 - 2, 0xdfe4ec, PIT_X + 5.6, 0.4, 0);   // wall behind the pits
      const hqz = -LOT.hz - 22;
      const building = (x, z, w, h, d, wall, band, roof) => {
        b.add(w, h, d, wall, x, h / 2, z).add(w + 0.6, 0.6, d + 0.6, roof, x, h + 0.3, z).add(w + 0.1, 1.2, d + 0.1, band, x, h - 1.8, z);
      };
      const signOn = (text, bg, fg, x, y, z, w) => {
        mesh(new THREE.PlaneGeometry(w, 2), new THREE.MeshBasicMaterial({ map: textTexture(text, bg, fg, 512, 96, 64) }), x, y, z, staticGroup).renderOrder = 1;
      };

      if (kind === 'lot') {
        // team HQ behind the top stands, a road on the left, trees all round
        building(2, hqz, 30, 8, 11, 0xeef1f6, 0xff6b2c, 0x2a3142);
        [-8, 2, 12].forEach((x) => b.add(7, 4.6, 0.3, 0x39445a, x, 2.3, hqz + 5.6));
        signOn('DRIFT HQ', '#2a3142', '#ffcf33', 2, 6.2, hqz + 5.65, 12);
        const roadX = -LOT.hx - 26;
        b.add(9, 0.06, 700, 0x4b5366, roadX, -0.01, -60);
        for (let z = -400; z < 280; z += 9) b.add(0.3, 0.07, 3.4, 0xf1f3f6, roadX, 0, z);
        const crowns = new Batch(new THREE.IcosahedronGeometry(1, 0), WHITE);
        const greens = [0x3fa84f, 0x4dbb5e, 0x2f9146, 0x66c35a];
        let placed = 0;
        for (let tries = 0; tries < 900 * FS && placed < 90 * FS; tries++) {
          const x = rand(-150, 130) * FS, z = rand(-230, 110) * FS;
          if (x > -LOT.hx - 17 && x < LOT.hx + 16 && z > -LOT.hz - 34 && z < LOT.hz + 6) continue;
          if (Math.abs(x - roadX) < 8) continue;
          const sc = rand(2.2, 3.8);
          b.add(0.7, sc * 1.1, 0.7, 0x8a5a3c, x, sc * 0.55, z);
          crowns.add(sc, sc * 1.15, sc, greens[placed % 4], x, sc * 1.6, z, rand(0, 3));
          if (placed % 3 === 0) crowns.add(1.3, 1, 1.3, greens[(placed + 1) % 4], x + rand(-6, 6), 0.6, z + rand(-6, 6), rand(0, 3));
          placed++;
        }
        crowns.build(staticGroup);
        // the car park beside the lot: rows of parked cars between the stands and the road
        const parked = [0xe5484d, 0x2f8fff, 0xf1f3f6, 0x2a3142, 0xffcf33, 0x7ed957, 0x9aa4b6, 0xff9f1c];
        for (let r = 0; r < 2; r++) for (let z = -LOT.hz + 4, k = r * 3; z < LOT.hz - 4; z += 4.2, k++) {
          if ((k * 7 + r * 3) % 5 === 0) continue;   // a few empty bays
          const x = -LOT.hx - 14 - r * 6.4, col = parked[(k * 3 + r) % parked.length];
          b.add(4.2, 1, 1.9, col, x, 0.7, z).add(2.2, 0.75, 1.7, col, x - 0.3, 1.55, z).add(2.1, 0.55, 1.75, 0x9fd3ff, x - 0.3, 1.5, z);
        }
        b.add(13, 0.04, LOT.hz * 2 - 4, 0x5b6476, -LOT.hx - 17.2, 0.01, 0);   // the car park's tarmac
      } else if (kind === 'docks') {
        // a concrete quay with water on the near sides, container stacks, gantry cranes, a warehouse and a ship
        const qx0 = -LOT.hx - 190 * FS, qx1 = PIT_X + 23, qz0 = -LOT.hz - 175 * FS, qz1 = LOT.hz + 19;   // the quay the lot stands on, with room below it for the fan zone
        const quay = box(qx1 - qx0, 1.4, qz1 - qz0, 0x99a2ae, (qx0 + qx1) / 2, -0.76, (qz0 + qz1) / 2, staticGroup);
        quay.receiveShadow = true;
        for (let z = -LOT.hz + 2; z <= LOT.hz + 18; z += 8) b.add(0.9, 0.9, 0.9, 0xffc233, PIT_X + 21.8, 0.4, z);   // bollards along the water
        for (let x = -LOT.hx + 5; x <= PIT_X + 18; x += 8) b.add(0.9, 0.9, 0.9, 0xffc233, x, 0.4, LOT.hz + 18.2);
        const crate = [0xe5484d, 0x2f8fff, 0x22b573, 0xff9f1c, 0xf1f3f6, 0x8a4dff, 0x19b3f5];
        let n = 0;
        const stack = (x, z, along) => {
          const high = 1 + Math.floor(Math.random() * 3);
          for (let k = 0; k < high; k++) b.add(along ? 12 : 2.5, 2.6, along ? 2.5 : 12, crate[n++ % crate.length], x, 1.3 + k * 2.62, z);
        };
        for (let x = -LOT.hx - 53; x <= -LOT.hx - 19; x += 3.4) for (let z = S(-52); z <= S(34); z += 13.5) if (Math.random() < 0.85) stack(x, z, false);   // the yard on the left
        for (let z = hqz - 46; z <= hqz - 22; z += 3.4) for (let x = -LOT.hx - 45; x <= PIT_X + 18; x += 13.5) if (Math.random() < 0.8) stack(x, z, true);    // and behind the warehouse
        building(2, hqz, 34, 9, 12, 0x7f8da3, 0xffc233, 0x2a3142);
        [-9, 2, 13].forEach((x) => b.add(8, 5.6, 0.3, 0x39445a, x, 2.8, hqz + 6.1));
        signOn('PIER 9', '#2a3142', '#ffc233', 2, 7.2, hqz + 6.15, 12);
        const crane = (x, z) => {   // a gantry crane straddling the stacks
          [[-7, -5], [7, -5], [-7, 5], [7, 5]].forEach((l) => b.add(1, 24, 1, 0xff9f1c, x + l[0], 12, z + l[1]));
          b.add(16, 1.6, 12, 0xff9f1c, x, 24.6, z).add(3, 2, 46, 0xff9f1c, x, 26.6, z + 6).add(4, 3, 4, 0x2a3142, x, 23, z + 14);
          b.add(0.3, 9, 0.3, 0x2a3142, x, 18.6, z + 22).add(2.6, 2.6, 6, crate[n++ % crate.length], x, 13, z + 22);
        };
        crane(-LOT.hx - 35, S(-30)); crane(-LOT.hx - 35, S(16));
        // a container ship moored off the quay
        const sx = PIT_X + 56, sz = S(-46);
        b.add(18, 7, 96, 0x2a3142, sx, 1.6, sz).add(18.4, 1.6, 96.4, 0xb3262b, sx, -0.6, sz).add(14, 12, 12, 0xf1f3f6, sx, 11, sz - 40).add(4, 5, 4, 0xff6b2c, sx, 19, sz - 42);
        for (let z = sz - 24; z <= sz + 40; z += 13) for (let x = sx - 6; x <= sx + 6; x += 6) b.add(5.4, 2.6, 12, crate[n++ % crate.length], x, 6.4, z).add(5.4, 2.6, 12, crate[n++ % crate.length], x, 9.02, z);
        // the extra touch: a truck park, lorries waiting to load, between the yard and the stands
        const trucks = [0xe5484d, 0x2f8fff, 0xf1f3f6, 0x22b573, 0xff9f1c];
        for (let k = 0, z = S(-48); z <= S(30); z += 11, k++) {
          const x = -LOT.hx - 14.5;
          b.add(2.6, 2.8, 3, trucks[k % trucks.length], x, 1.6, z - 5.6).add(2.6, 0.9, 3, 0x2a3142, x, 0.45, z - 5.6)   // cab
            .add(2.6, 2.6, 12, crate[(k + 2) % crate.length], x, 1.9, z + 2).add(2.4, 0.6, 12, 0x2a3142, x, 0.5, z + 2);  // trailer
        }
      } else if (kind === 'pro') {
        // the pit building and race control behind the top, a main grandstand behind that, a timing tower,
        // and the circuit itself running past on the left with kerbs, gravel and tire walls
        building(2, hqz, 46, 7, 12, 0xeef1f6, 0x2f8fff, 0x2a3142);
        for (let i = 0; i < 8; i++) b.add(4.2, 3.6, 0.3, 0x39445a, -17.5 + i * 5.5, 1.8, hqz + 6.1);   // garage doors
        b.add(46.2, 1.4, 0.3, 0x9fd3ff, 2, 5.2, hqz + 6.1);                                          // race control glass
        signOn('PRO CIRCUIT', '#2a3142', '#ffffff', 2, 8.8, hqz + 6.2, 14);
        for (let k = 0; k < 6; k++) b.add(56, 2.2 + k * 2.2, 3, k % 2 ? 0xcfd5df : 0xe1e6ee, 2, 1.1 + k * 1.1, hqz - 9 - k * 3);   // main grandstand
        b.add(58, 0.5, 20, 0x2a3142, 2, 16, hqz - 16);
        for (let i = 0; i < 6; i++) b.add(0.4, 16, 0.4, 0xdfe4ec, -24 + i * 10.4, 8, hqz - 6);
        for (let k = 0; k < 6; k++) for (let x = -25; x <= 29; x += 1.25) if (Math.random() < 0.7) b.add(0.6, 0.9, 0.6, CROWD_COLORS[(x * 7 + k) & 7], x, 2.6 + k * 2.2, hqz - 9 - k * 3);
        const ttx = PIT_X + 11.8;
        b.add(2.2, 18, 2.2, 0x2a3142, ttx, 9, hqz + 4);                                                // timing tower
        for (let r = 0; r < 6; r++) b.add(2.4, 1.6, 0.4, [0xff6b2c, 0xffcf33, 0x19b3f5, 0xffffff, 0x7ed957, 0xe5484d][r], ttx, 9 + r * 1.9, hqz + 5.2);
        // the extra touch: the paddock behind the pit garages, team trucks with awnings out
        const teams = [0xe5484d, 0x2f8fff, 0xffcf33, 0x22b573, 0x8a4dff, 0xff9f1c];
        for (let k = 0, z = -LOT.hz + 22; z < LOT.hz - 10; z += 19, k++) {
          const x = PIT_X + 17, col = teams[k % teams.length];
          b.add(3, 3.6, 14, col, x, 2.1, z).add(3, 0.9, 14, 0x2a3142, x, 0.45, z)                                      // trailer
            .add(3, 3, 3.6, col, x, 1.8, z - 9).add(3.1, 1.2, 3.7, 0x9fd3ff, x, 2.6, z - 9)                              // cab
            .add(4.6, 0.2, 10, 0xf4f6fa, x - 3.9, 3.3, z + 1).add(0.15, 3.2, 0.15, 0x8d99ad, x - 6, 1.6, z - 3.5).add(0.15, 3.2, 0.15, 0x8d99ad, x - 6, 1.6, z + 5.5);   // awning
          b.add(1.4, 0.9, 0.9, 0x2a3142, x - 4, 0.45, z + 1);   // a workbench under it
        }
        const cx = -LOT.hx - 30;                                                                       // the circuit
        b.add(13, 0.06, 800, 0x3a404e, cx, -0.01, -80);
        for (let z = -460; z < 320; z += 3) {
          const c = Math.floor(z / 3) % 2 ? 0xe5484d : 0xf4f6fa;
          b.add(1.2, 0.12, 3, c, cx - 7, 0.02, z + 1.5).add(1.2, 0.12, 3, c, cx + 7, 0.02, z + 1.5);
        }
        b.add(10, 0.05, 800, 0xd9c48f, cx - 13, -0.02, -80).add(6, 0.05, 800, 0xd9c48f, cx + 10.5, -0.02, -80);   // gravel traps
        for (let z = -300; z < 200; z += 2.2) b.add(1.4, 0.8, 1.4, 0x15181f, cx - 18.5, 0.4, z).add(1.4, 0.8, 1.4, 0x15181f, cx + 14, 0.4, z);   // tire walls
        b.add(0.8, 9, 0.8, 0x2a3142, cx - 10, 4.5, S(-22)).add(0.8, 9, 0.8, 0x2a3142, cx + 10, 4.5, S(-22)).add(22, 2.4, 1.2, 0x2a3142, cx, 9.5, S(-22));   // a gantry
        signOn('TURN 1', '#2a3142', '#ffcf33', cx, 9.5, S(-22) + 0.7, 10);
        const crowns = new Batch(new THREE.IcosahedronGeometry(1, 0), WHITE);
        for (let i = 0, placed = 0; i < 700 * FS && placed < 60 * FS; i++) {
          const x = rand(-170, 150) * FS, z = rand(-240, 110) * FS;
          if (x > PIT_X + 6 && x < PIT_X + 24 && Math.abs(z) < LOT.hz) continue;   // the paddock
          if (x > cx - 24 && x < LOT.hx + 20 && z > hqz - 40) continue;
          if (x > cx - 24 && x < cx + 18) continue;
          const sc = rand(2.4, 4);
          b.add(0.7, sc * 1.1, 0.7, 0x8a5a3c, x, sc * 0.55, z);
          crowns.add(sc, sc * 1.15, sc, [0x3fa84f, 0x4dbb5e, 0x2f9146][placed % 3], x, sc * 1.6, z, rand(0, 3));
          placed++;
        }
        crowns.build(staticGroup);
      } else if (kind === 'neon') {
        // downtown at night: towers on every block with lit windows, neon signs, street lamps and glowing streets
        const glow = new Batch(null, new THREE.MeshBasicMaterial({ color: 0xffffff }));
        const NEON = [0xff4fd8, 0x3cf0ff, 0xa06bff, 0xffe14d, 0xff6b2c, 0x5dff8f];
        const tower = (x, z, w, d, h) => {
          b.add(w, h, d, [0x232a44, 0x2b2f4a, 0x1f2540][Math.floor(Math.random() * 3)], x, h / 2, z);
          b.add(w + 0.4, 0.6, d + 0.4, 0x151a2c, x, h + 0.3, z);
          for (let y = 3; y < h - 1.5; y += 2.4) {                                           // windows on the faces the camera sees
            for (let u = -w / 2 + 1.2; u < w / 2 - 0.8; u += 1.8) if (Math.random() < 0.55) glow.add(1, 1.1, 0.12, Math.random() < 0.7 ? 0xffd98a : 0x9fe6ff, x + u, y, z + d / 2 + 0.07);
            for (let u = -d / 2 + 1.2; u < d / 2 - 0.8; u += 1.8) if (Math.random() < 0.45) glow.add(0.12, 1.1, 1, Math.random() < 0.7 ? 0xffd98a : 0x9fe6ff, x + w / 2 + 0.07, y, z + u);
          }
          if (Math.random() < 0.6) glow.add(w * 0.8, 0.5, 0.15, NEON[Math.floor(Math.random() * NEON.length)], x, Math.min(h - 2, rand(6, 14)), z + d / 2 + 0.12);   // a neon strip
          if (h > 30 && Math.random() < 0.7) glow.add(0.4, 0.4, 0.4, 0xff3a3a, x, h + 1.4, z);   // aircraft light
        };
        const ex = LOT.hx - 17, ez = LOT.hz - 36;   // how much bigger the lot is than the old one
        for (let gx = -200 - ex; gx <= 170 + ex; gx += 26) {
          for (let gz = -260 - ez; gz <= 120 + ez; gz += 26) {
            if (gx > -LOT.hx - 26 && gx < PIT_X + 18 && gz > -LOT.hz - 34 && gz < LOT.hz + 18) continue;   // the closed-off streets round the lot
            const near = Math.abs(gx) < 80 + ex && gz > -140 - ez;
            tower(gx + rand(-2, 2), gz + rand(-2, 2), rand(12, 18), rand(12, 18), near ? rand(10, 26) : rand(18, 70));
          }
        }
        for (let z = -300 - ez; z < 160 + ez; z += 26) for (let x = -213 - ex; x < 190 + ex; x += 26) {   // streets between the blocks, with glowing centre lines
          if (x > -LOT.hx - 39 && x < PIT_X + 5 && z > -LOT.hz - 47 && z < LOT.hz + 5) continue;
          glow.add(0.3, 0.04, 6, 0x3cf0ff, x, 0.02, z);
        }
        building(2, hqz, 40, 10, 12, 0x2b2f4a, 0xff4fd8, 0x151a2c);                                         // the club behind the top stands
        signOn('NEON CITY', '#1b1440', '#ff4fd8', 2, 7.8, hqz + 6.2, 16);
        for (let i = 0; i < 5; i++) glow.add(6, 0.4, 0.2, NEON[i], -14 + i * 8, 3, hqz + 6.2);
        const parked = [0xff4fd8, 0x3cf0ff, 0xf1f3f6, 0x232a44, 0xffe14d, 0xa06bff];
        for (let z = -LOT.hz + 3, k = 0; z < LOT.hz - 3; z += 5, k++) if ((k * 7) % 5 !== 0) {
          const x = -LOT.hx - 12.6, col = parked[k % parked.length];
          b.add(1.9, 1, 4.2, col, x, 0.7, z).add(1.7, 0.75, 2.2, col, x, 1.55, z + 0.3).add(1.75, 0.55, 2.1, 0x9fd3ff, x, 1.5, z + 0.3);
          glow.add(1.5, 0.25, 0.1, 0xff3a3a, x, 0.9, z + 2.12);   // tail lights
        }
        for (let z = -LOT.hz; z <= LOT.hz; z += 12) {                                                       // street lamps round the lot
          b.add(0.3, 7, 0.3, 0x39405a, -LOT.hx - 10, 3.5, z);
          glow.add(1.2, 0.4, 0.6, 0xfff0c2, -LOT.hx - 9.5, 7, z);
        }
        glow.build(staticGroup, false);
      } else if (kind === 'carrier') {
        // the "Adrift": the flight deck holds the venue and runs on into a bow, with the island behind the pits, the
        // hull flaring down to the sea, a bow wave and a wake; parked jets, deck crew, and escort ships round her
        const deck = { x0: -LOT.hx - 23, x1: PIT_X + 20, z0: -LOT.hz - 62, z1: LOT.hz + 10 };
        const ship = makeCarrier(Object.assign({ top: -0.08, sea: -16, island: { z: hqz + 6, s: 1 }, jet: 1 }, deck));
        staticGroup.add(ship.group);
        staticMover = ship.update;
        const jet = (x, z, ry) => {   // a parked jet, folded wings
          const c = Math.cos(ry), sn = Math.sin(ry), at = (lx, lz) => [x + lx * c + lz * sn, z - lx * sn + lz * c];
          let q = at(0, 0); b.add(12, 1.6, 1.8, 0x8d949f, q[0], 1.5, q[1], ry);
          q = at(-1, 0); b.add(4, 0.25, 7, 0x8d949f, q[0], 1.7, q[1], ry);
          q = at(-5.2, 0); b.add(2, 2.6, 0.25, 0x8d949f, q[0], 3, q[1], ry).add(1.6, 0.2, 4, 0x8d949f, q[0], 1.8, q[1], ry);
          q = at(3, 0); b.add(2.4, 0.9, 1.2, 0x2a3142, q[0], 2.5, q[1], ry);
        };
        for (let i = 0; i < 4; i++) jet(-LOT.hx - 18, -LOT.hz + 6 + S(i * 16), 0.4);
        for (let i = 0; i < 3; i++) jet(S(-14 + i * 14), hqz - 12, Math.PI / 2 - 0.3);
        // the extra touch: a row of jets parked by the island behind the pits, and deck crew in coloured shirts round them
        const crew = [0xffcf33, 0xe5484d, 0x22b573, 0x2f8fff, 0x8a4dff, 0xf1f3f6];
        for (let k = 0, z = -LOT.hz + 26; z < LOT.hz - 14; z += 17, k++) {
          jet(PIT_X + 15.5, z, Math.PI / 2);
          [[-3.2, -3], [3.4, 2.6]].forEach((o, n) => b.add(0.8, 1.5, 0.6, crew[(k * 2 + n) % crew.length], PIT_X + 15.5 + o[0], 0.75, z + o[1]));
        }
        [[190, -170, 80, 0], [-300, -560, 70, 0.05]].forEach(([x, z, len, ry]) => { const e = makeEscort(len, -16); e.position.set(x, 0, z); e.rotation.y = ry; staticGroup.add(e); });
        const sb = ship.bounds;
        for (let i = 0; i < 140; i++) {                                                                     // white caps on the sea
          const x = rand(-400, 400), z = rand(-500, 250);
          if (x > sb.x0 - 10 && x < sb.x1 + 10 && z > sb.z0 - 10 && z < sb.z1 + 10) continue;
          b.add(rand(2, 5), 0.1, 0.6, 0xe8f4ff, x, -15.9, z, rand(0, 3));
        }
      } else if (kind === 'stadium') {
        // the pitch, mown in stripes, and a bowl of stands round it under a roof, with floodlights and a big screen
        const tiers = 9, seat = [0x2f6fb5, 0x26579a], bowl = { left: -LOT.hx - 15, top: -LOT.hz - 16, right: PIT_X + 11 };
        for (let z = -LOT.hz - 12, k = 0; z < LOT.hz + 30; z += 6, k++) {
          if (k % 2) b.add(bowl.right - bowl.left + 60, 0.04, 6, 0x4b9f50, (bowl.left + bowl.right) / 2, -0.03, z + 3);
        }
        const sideZ0 = bowl.top - tiers * 3 - 30, sideZ1 = LOT.hz + 44, sideLen = sideZ1 - sideZ0, sideZ = (sideZ0 + sideZ1) / 2;   // the long stands' reach
        for (let k = 0; k < tiers; k++) {
          const h = 1.2 + k * 1.5, y = h / 2, c = seat[k % 2];
          b.add(3, h, sideLen, c, bowl.left - k * 3, y, sideZ);                // left
          b.add(3, h, sideLen, c, bowl.right + k * 3, y, sideZ);               // right, behind the pits
          b.add(bowl.right - bowl.left + k * 6 + 3, h, 3, c, (bowl.left + bowl.right) / 2, y, bowl.top - k * 3);   // top
          for (let i = 0; i < 90 * FS; i++) {                                    // a full house
            const f = i / (90 * FS), z = sideZ0 + 10 + f * (sideLen - 20) + rand(-0.3, 0.3), x = bowl.left - k * 3 + 2 + f * (bowl.right - bowl.left + k * 6 - 4);
            if (Math.random() < 0.75) b.add(0.6, 0.9, 0.6, CROWD_COLORS[(i + k) % 9], bowl.left - k * 3, h + 0.45, z);
            if (Math.random() < 0.75) b.add(0.6, 0.9, 0.6, CROWD_COLORS[(i * 3 + k) % 9], bowl.right + k * 3, h + 0.45, z);
            if (Math.random() < 0.75) b.add(0.6, 0.9, 0.6, CROWD_COLORS[(i * 5 + k) % 9], x, h + 0.45, bowl.top - k * 3);
          }
        }
        const back = tiers * 3, roofY = 1.2 + tiers * 1.5 + 6;
        b.add(5, roofY + 2, sideLen, 0x2a3142, bowl.left - back - 1, (roofY + 2) / 2, sideZ).add(5, roofY + 2, sideLen, 0x2a3142, bowl.right + back + 1, (roofY + 2) / 2, sideZ);
        // the extra touch: a car park and a coach park outside the bowl, on the left
        const pc = [0xe5484d, 0x2f8fff, 0xf1f3f6, 0x2a3142, 0xffcf33, 0x7ed957, 0x9aa4b6];
        const px0 = bowl.left - back - 12;
        b.add(40, 0.04, sideLen - 40, 0x5b6476, px0 - 16, 0.01, sideZ);
        for (let r = 0; r < 3; r++) for (let z = sideZ0 + 26, k = r; z < sideZ1 - 20; z += 4.2, k++) {
          if ((k * 5 + r) % 6 === 0) continue;
          const x = px0 - 4 - r * 6.4, col = pc[(k * 3 + r) % pc.length];
          b.add(4.2, 1, 1.9, col, x, 0.7, z).add(2.2, 0.75, 1.7, col, x - 0.3, 1.55, z).add(2.1, 0.55, 1.75, 0x9fd3ff, x - 0.3, 1.5, z);
        }
        for (let z = sideZ0 + 30, k = 0; z < sideZ1 - 30; z += 16, k++) {   // coaches, nose out
          const x = px0 - 30;
          b.add(12, 3.4, 2.6, [0xf1f3f6, 0xff9f1c, 0x2f8fff][k % 3], x, 1.9, z).add(11.6, 0.9, 2.7, 0x9fd3ff, x, 2.6, z).add(12, 0.6, 2.6, 0x2a3142, x, 0.3, z);
        }
        b.add(bowl.right - bowl.left + back * 2 + 12, roofY + 2, 5, 0x2a3142, (bowl.left + bowl.right) / 2, (roofY + 2) / 2, bowl.top - back - 1);
        const lights = new Batch(null, new THREE.MeshBasicMaterial({ color: 0xffffff }));
        [[bowl.left - back + 2, bowl.top - back + 2], [bowl.right + back - 2, bowl.top - back + 2]].forEach((q) => {   // floodlight banks on the back corners
          b.add(1.4, 6, 1.4, 0x2a3142, q[0], roofY + 3, q[1]);
          for (let r = 0; r < 2; r++) for (let c = -2; c <= 2; c++) lights.add(1.6, 1.2, 0.5, 0xfff6d8, q[0] + c * 1.8, roofY + 5 + r * 1.5, q[1] + 1);
        });
        lights.build(staticGroup, false);
        b.add(24, 8, 1, 0x15181f, 2, roofY - 4, bowl.top - back + 2);   // the big screen, on the back wall above the top tiers
        signOn('DRIFT NIGHT LIVE', '#1d2433', '#ffcf33', 2, roofY - 4, bowl.top - back + 2.6, 20);
      } else {
        // a runway and taxiway on the left, hangars and a control tower behind, parked planes, a windsock
        const rx = -LOT.hx - 46;
        b.add(34, 0.06, 900, 0x3a3d47, rx, -0.01, -80);
        for (let z = -500; z < 340; z += 16) b.add(0.7, 0.07, 8, 0xf1f3f6, rx, 0, z);
        for (let k = -3; k <= 3; k++) b.add(1.6, 0.07, 12, 0xf1f3f6, rx + k * 4, 0, LOT.hz + 24);              // threshold bars
        b.add(30, 0.06, 12, 0x3a3d47, -LOT.hx - 16, -0.01, S(-20)).add(30, 0.07, 0.4, 0xffcf33, -LOT.hx - 16, 0, S(-20));   // taxiway to the apron
        [[S(-12), 0x9aa894], [S(20), 0xa7a08c]].forEach((hg) => {   // hangars
          building(hg[0], hqz - 2, 26, 9, 16, hg[1], 0xf1f3f6, 0x6f7a6c);
          b.add(20, 7, 0.3, 0x39445a, hg[0], 3.5, hqz + 6.1);
        });
        signOn('HANGAR 3', '#6f7a6c', '#ffffff', S(-12), 7.6, hqz + 6.15, 10);
        const twx = PIT_X + 21.8;
        b.add(4.4, 18, 4.4, 0xdfe4ec, twx, 9, hqz + 8).add(7.4, 3, 7.4, 0x22304a, twx, 19.5, hqz + 8).add(8.2, 0.6, 8.2, 0xe5484d, twx, 21.3, hqz + 8);   // control tower
        const plane = (x, z, ry, col) => {
          const c = Math.cos(ry), sn = Math.sin(ry), at = (lx, lz) => [x + lx * c + lz * sn, z - lx * sn + lz * c];
          let q = at(0, 0); b.add(10, 1.5, 1.5, 0xf1f3f6, q[0], 1.9, q[1], ry);
          q = at(1, 0); b.add(2, 0.22, 12, col, q[0], 2.2, q[1], ry);
          q = at(-4.4, 0); b.add(1.2, 0.2, 4.4, col, q[0], 2.3, q[1], ry).add(1.4, 2, 0.2, col, q[0], 3.4, q[1], ry);
          q = at(5.3, 0); b.add(0.3, 2.6, 0.2, 0x2a3142, q[0], 1.9, q[1], ry);
          q = at(1.5, 0); b.add(0.2, 1.2, 0.2, 0x2a3142, q[0], 0.6, q[1], ry);
        };
        plane(-LOT.hx - 20, S(-44), 0.5, 0xe5484d); plane(-LOT.hx - 24, S(6), -0.3, 0x2f8fff); plane(-LOT.hx - 18, S(34), 0.9, 0xffc233); plane(S(30), hqz - 26, 1.6, 0x22b573);
        // the extra touch: a row of light aircraft parked along the apron, nose to the lot
        const lights = [0xf1f3f6, 0xe5484d, 0x2f8fff, 0xffcf33, 0x7ed957, 0xff9f1c];
        const taken = [S(-44), S(6), S(34)];   // the bigger planes already parked there
        for (let k = 0, z = S(-30); z <= S(24); z += 9, k++) if (k % 4 !== 2 && taken.every((t) => Math.abs(t - z) > 9)) plane(-LOT.hx - 15, z, Math.PI, lights[k % lights.length]);
        b.add(0.25, 7, 0.25, 0xf1f3f6, PIT_X + 9, 3.5, -LOT.hz + 2);                                           // windsock
        const sock = mesh(new THREE.ConeGeometry(0.7, 3.4, 8), mat(0xff6b2c), PIT_X + 10.8, 6.8, -LOT.hz + 2, staticGroup);
        sock.rotation.z = -Math.PI / 2;
        const tufts = new Batch(new THREE.IcosahedronGeometry(1, 0), WHITE);                                    // scrub and a few far trees
        for (let i = 0; i < 70 * FS; i++) {
          const x = rand(-170, 150) * FS, z = rand(-240, 110) * FS;
          if (x > rx - 22 && x < LOT.hx + 20 && z > -LOT.hz - 44 && z < LOT.hz + 6) continue;
          if (Math.abs(x - rx) < 22) continue;
          const sc = rand(0.8, 2);
          tufts.add(sc * 1.4, sc * 0.7, sc * 1.4, i % 2 ? 0x8f9a55 : 0xa3a862, x, sc * 0.3, z, rand(0, 3));
        }
        tufts.build(staticGroup);
      }
      b.build(staticGroup);
    }
    buildStatic();

    /* ----- Venue pieces that change with upgrades ----- */
    const venueGroup = new THREE.Group();
    scene.add(venueGroup);
    let venueSig = '', movers = [];   // movers: things on the venue that move, run every frame
    let poppedFrom = null;            // { place, slots } the pits were last built for: newer pits pop up
    const crowd = { mesh: null, n: 0, baseY: null, phase: null };
    const CROWD_MAX = 320;
    crowd.mesh = new THREE.InstancedMesh(UNIT_BOX, WHITE, CROWD_MAX);
    crowd.mesh.frustumCulled = false;
    crowd.mesh.castShadow = true;
    crowd.baseY = new Float32Array(CROWD_MAX);
    crowd.phase = new Float32Array(CROWD_MAX);
    for (let i = 0; i < CROWD_MAX; i++) crowd.mesh.setColorAt(i, tmpCol.set(CROWD_COLORS[i % CROWD_COLORS.length]));
    crowd.mesh.count = 0;
    scene.add(crowd.mesh);

    const tentZ = (i) => -LOT.hz + 30 + i * 18;   // the garages along the pit lane, starting a little way down it
    const STAND_MODULES = [['L', -6.5], ['L', 6.5], ['T', -6.5], ['L', -19.5], ['L', 19.5], ['T', 6.5], ['L', -32.5], ['L', 32.5]];
    const standAt = (mod) => S(mod[1]);

    function addPerson(x, y, z, ry) {
      if (crowd.n >= CROWD_MAX) return;
      tmpObj.position.set(x, y + 0.75, z);
      tmpObj.rotation.set(0, ry, 0);
      tmpObj.scale.set(0.8, 1.5, 0.6);
      tmpObj.updateMatrix();
      crowd.mesh.setMatrixAt(crowd.n, tmpObj.matrix);
      crowd.baseY[crowd.n] = y + 0.75;
      crowd.phase[crowd.n] = rand(0, TAU);
      crowd.n++;
    }

    function buildVenue() {
      disposeGroup(venueGroup);
      movers = [];
      crowd.n = 0;
      const b = new Batch();
      const lvl = state.venue;

      // Pits: a garage for each pit the team has opened, along the pit lane (pits not opened yet aren't there). A pit
      // opened since the last build pops up out of the ground.
      {
        const fresh = poppedFrom != null && poppedFrom.place === state.place ? poppedFrom.slots : state.slots;
        poppedFrom = { place: state.place, slots: state.slots };
        for (let i = 0; i < state.slots; i++) {
          const z = tentZ(i), car = state.cars[i], open = true, x0 = PIT_X - 0.6;
          const band = car ? car.color : 0xb9c0cc;
          const gw = (theme.garage || [])[0] || 0xeef1f6, gr = (theme.garage || [])[1] || 0x2a3142;
          const pop = i >= fresh ? new THREE.Group() : null;   // a new pit: built in its own group, which grows up out of the ground
          const pb = pop ? new Batch() : b, signParent = pop || venueGroup;
          if (pop) {
            pop.position.set(0, 0, 0); venueGroup.add(pop);
            let t = 0;
            pop.scale.set(1, 0.001, 1);
            movers.push((time, dt) => { if (t >= 1) return; t = Math.min(1, t + (dt || 0) / 0.5); const e = 1 - Math.pow(1 - t, 3); pop.scale.set(1, Math.max(0.001, e * (1 + 0.12 * Math.sin(t * Math.PI))), 1); });
          }
          pb.add(7.6, 0.5, 9.4, gr, x0 + 3.6, 4.55, z)                                // roof
            .add(7.8, 0.7, 0.3, band, x0 + 3.6, 4.05, z - 4.6).add(7.8, 0.7, 0.3, band, x0 + 3.6, 4.05, z + 4.6)
            .add(0.4, 4.3, 9.4, gw, x0 + 7.2, 2.15, z)                                // back wall
            .add(7.2, 4.3, 0.4, gw, x0 + 3.6, 2.15, z - 4.5).add(7.2, 4.3, 0.4, gw, x0 + 3.6, 2.15, z + 4.5)
            .add(0.3, 0.8, 9, band, x0 - 0.15, 4.05, z);                               // a stripe in the car's colour over the door
          if (open) {
            pb.add(0.9, 1.2, 1.4, 0xe5484d, x0 + 6.4, 0.6, z - 3.4)                    // tool chest and tire stacks inside
              .add(1.1, 0.6, 1.1, 0x15181f, x0 + 6.3, 0.3, z + 3.3).add(1.1, 0.6, 1.1, 0x15181f, x0 + 6.3, 0.92, z + 3.3);
            mesh(new THREE.PlaneGeometry(4.6, 1), new THREE.MeshBasicMaterial({ map: textTexture('PIT ' + (i + 1), '#2a3142', '#ffffff', 256, 56, 40) }), x0 - 0.32, 4.05, z, signParent).rotation.y = -Math.PI / 2;
          }
          if (pop) pb.build(pop);
        }
      }

      // Every upgrade level adds something you can see. Things that move are kept in `movers`.
      const glow = new Batch(null, new THREE.MeshBasicMaterial({ color: 0xffffff }));
      const add = (m) => { venueGroup.add(m); return m; };
      /* A pool of small particles (smoke, champagne, confetti), drawn in one call. */
      const particles = (n, size, basic) => {
        const m = new THREE.InstancedMesh(new THREE.BoxGeometry(size, size, size), basic ? new THREE.MeshBasicMaterial({ color: 0xffffff }) : new THREE.MeshLambertMaterial({ color: 0xffffff }), n);
        const pp = new Float32Array(n * 8);
        m.frustumCulled = false;
        for (let k = 0; k < n; k++) { m.setColorAt(k, tmpCol.set(0xffffff)); pp[k * 8 + 7] = 0; pp[k * 8 + 6] = 1; }
        m.instanceMatrix.array.fill(0);
        add(m);
        let next = 0;
        return {
          emit(x, y, z, vx, vy, vz, life, color) {
            pp.set([x, y, z, vx, vy, vz, 0, life], next * 8);
            m.setColorAt(next, tmpCol.set(color)); m.instanceColor.needsUpdate = true;
            next = (next + 1) % n;
          },
          step(dt, gravity, drag, grow) {
            const a = m.instanceMatrix.array;
            for (let k = 0; k < n; k++) {
              const o = k * 8, q = k * 16;
              let sc = 0;
              if (pp[o + 6] < pp[o + 7]) {
                pp[o + 6] += dt; pp[o + 4] -= gravity * dt;
                const d = Math.exp(-(drag || 0) * dt); pp[o + 3] *= d; pp[o + 5] *= d;
                pp[o] += pp[o + 3] * dt; pp[o + 1] += pp[o + 4] * dt; pp[o + 2] += pp[o + 5] * dt;
                const f = pp[o + 6] / pp[o + 7];
                sc = grow ? 1 + f * grow : 1 - f * 0.6;
                if (f > 0.85) sc *= (1 - f) / 0.15;
              }
              a[q] = sc; a[q + 5] = sc; a[q + 10] = sc; a[q + 12] = pp[o]; a[q + 13] = pp[o + 1]; a[q + 14] = pp[o + 2]; a[q + 15] = 1;
            }
            m.instanceMatrix.needsUpdate = true;
          },
        };
      };
      /* Point a flying model (nose along +x) the way it is moving: it turns smoothly to face its path, dips its nose
         a little with speed and banks into the turns, like a helicopter. Call the returned function every frame. */
      const flyForward = (obj) => {
        obj.rotation.order = 'YZX';   // heading, then pitch, then roll, each about the model's own axes
        let px = null, pz = null, last = null, yaw = 0, bank = 0, pitch = 0;
        return (t) => {
          const p = obj.position, dt = last == null ? 0 : Math.min(0.1, t - last);
          last = t;
          if (px != null && dt > 0) {
            const vx = (p.x - px) / dt, vz = (p.z - pz) / dt, sp = Math.hypot(vx, vz);
            if (sp > 0.3) {
              const want = Math.atan2(-vz, vx), turn = wrapPi(want - yaw);
              yaw += turn * Math.min(1, dt * 3);
              bank += (clamp(-turn * 2.2, -0.4, 0.4) - bank) * Math.min(1, dt * 2.5);   // roll into the turn
              pitch += (-Math.min(0.2, sp * 0.008) - pitch) * Math.min(1, dt * 2);       // nose down with speed
            }
          } else if (px == null) yaw = obj.rotation.y;
          px = p.x; pz = p.z;
          obj.rotation.set(bank, yaw, pitch);
        };
      };
      const leadCar = () => { let lead = null; cars.forEach((c) => { if (!lead && c.state === 'run' && c.m) lead = c; }); return lead; };
      const beamCone = (len, r, color, opacity) => {
        const g = new THREE.ConeGeometry(r, len, 16, 1, true);
        g.rotateX(Math.PI); g.translate(0, len / 2, 0);
        const m = new THREE.Mesh(g, new THREE.MeshBasicMaterial({ color, transparent: true, opacity: opacity || 0.2, depthWrite: false, blending: THREE.AdditiveBlending, side: THREE.DoubleSide }));
        m.renderOrder = 4;
        return m;
      };
      const plane = (color) => {   // a small plane, nose along +x
        const g = new THREE.Group();
        box(5, 1, 1, color, 0, 0, 0, g); box(1.4, 0.15, 7, color, 0.3, 0, 0, g); box(0.8, 1.4, 0.15, color, -2.3, 0.7, 0, g); box(0.8, 0.12, 2.4, color, -2.3, 0.2, 0, g);
        box(0.9, 0.5, 0.8, 0x9fd3ff, 1.2, 0.55, 0, g);
        return g;
      };

      /* The unique top pieces: three lines at every venue have one of their own instead of the shared top
         piece (Grandstands keep their roofs and add theirs). Returns true when the line has one here. */
      const UNIQUE = {
        lot: {
          sponsors() {   // wacky waving tube men round the lot
            [[-LOT.hx - 6, LOT.hz + 3, 0xe5484d], [PIT_X + 9, LOT.hz + 2, 0xffcf33], [LOT.hx + 1.5, -LOT.hz - 3, 0x19b3f5]].forEach((q, k) => {
              b.add(1.4, 1, 1.4, 0x2a3142, q[0], 0.5, q[1]);
              let parent = add(new THREE.Group()); parent.position.set(q[0], 1, q[1]);
              const segs = [];
              for (let i = 0; i < 4; i++) {
                const seg = new THREE.Group(); seg.position.y = i ? 1.7 : 0;
                mesh(new THREE.CylinderGeometry(0.42, 0.48, 1.8, 8), mat(q[2]), 0, 0.9, 0, seg, true);
                if (i === 2) [-1, 1].forEach((sd) => { const arm = mesh(new THREE.CylinderGeometry(0.2, 0.2, 1.6, 6), mat(q[2]), sd * 0.8, 1, 0, seg); arm.rotation.z = sd * 1.1; });
                if (i === 3) mesh(new THREE.SphereGeometry(0.5, 8, 6), mat(q[2]), 0, 1.9, 0, seg);
                parent.add(seg); segs.push(seg); parent = seg;
              }
              movers.push((t) => segs.forEach((sg, i) => { sg.rotation.z = Math.sin(t * 4 + k + i * 0.9) * (0.25 + i * 0.12); sg.rotation.x = Math.cos(t * 3 + k * 2 + i) * 0.15; }));
            });
          },
          fans() {   // a ferris wheel by the road
            const wx = -LOT.hx - 18, wz = -LOT.hz - 2, r = 9;
            [-1.4, 1.4].forEach((dz) => { const leg = (sx) => { const m = box(0.5, r + 3, 0.5, 0xdfe4ec, wx + sx * 2.6, (r + 3) / 2, wz + dz); m.rotation.z = -sx * 0.28; venueGroup.add(m); }; leg(-1); leg(1); });
            const wheel = add(new THREE.Group()); wheel.position.set(wx, r + 2.5, wz);
            const ring = mesh(new THREE.TorusGeometry(r, 0.25, 6, 32), mat(0xff6b2c), 0, 0, 0, wheel); ring.rotation.y = Math.PI / 2;
            const cabins = [];
            for (let i = 0; i < 10; i++) {
              const a = i / 10 * TAU;
              const spoke = box(0.15, r, 0.15, 0xdfe4ec, 0, 0, 0, wheel); spoke.position.set(0, Math.sin(a) * r / 2, Math.cos(a) * r / 2); spoke.rotation.x = -a;
              const cab = box(1.4, 1.3, 1.4, CROWD_COLORS[i % 6], 0, 0, 0, wheel); cabins.push([cab, a]);
            }
            movers.push((t) => { const sp = t * 0.25; cabins.forEach(([c, a]) => c.position.set(0, Math.sin(a + sp) * r - 0.9, Math.cos(a + sp) * r)); });
          },
          media() {   // a TV news van with its dish turning
            const vx = PIT_X + 11, vz = LOT.hz - 1;
            b.add(5.6, 2.6, 2.4, 0xf4f6fa, vx, 1.6, vz).add(1.6, 1.8, 2.3, 0x9fd3ff, vx + 3.2, 1.2, vz).add(5.7, 0.4, 2.5, 0x2f8fff, vx, 1.2, vz);
            [-1.6, 1.6].forEach((dx) => [-1.1, 1.1].forEach((dz) => b.add(0.9, 0.9, 0.3, 0x15181f, vx + dx, 0.45, vz + dz)));
            b.add(0.25, 2.4, 0.25, 0x8d99ad, vx - 1, 4.1, vz);
            const dish = add(new THREE.Group()); dish.position.set(vx - 1, 5.4, vz);
            const d = mesh(new THREE.CylinderGeometry(1.3, 0.3, 0.5, 14), mat(0xeef1f6), 0, 0, 0, dish); d.rotation.z = 1;
            glow.add(1, 0.5, 0.1, 0xe5484d, vx, 2.4, vz + 1.26);
            movers.push((t) => { dish.rotation.y = Math.sin(t * 0.4) * 1.2; });
          },
        },
        docks: {
          sponsors() {   // a giant crane swinging a sponsor banner over the far side
            const tx = PIT_X + 12, tz = -LOT.hz - 16;
            b.add(2.4, 34, 2.4, 0xffc233, tx, 17, tz).add(36, 2, 2, 0xffc233, tx - 14, 34, tz).add(4, 4, 4, 0x2a3142, tx + 3, 33, tz);
            const hang = add(new THREE.Group()); hang.position.set(tx - 24, 33, tz);
            box(0.12, 9, 0.12, 0x2a3142, 0, -4.5, 0, hang); box(15, 0.4, 0.4, 0x2a3142, 0, -9, 0, hang);
            mesh(new THREE.PlaneGeometry(14, 4.4), new THREE.MeshBasicMaterial({ map: textTexture('APEX OIL', '#1877d4', '#ffffff', 512, 160, 96), side: THREE.DoubleSide }), 0, -11.4, 0.3, hang);
            movers.push((t) => { hang.rotation.z = Math.sin(t * 0.7) * 0.06; hang.rotation.y = Math.sin(t * 0.3) * 0.3; });
          },
          stands() {   // a grandstand of stacked containers by the near corner, fans on every level
            const cols = [0xe5484d, 0x2f8fff, 0x22b573, 0xff9f1c, 0x8a4dff];
            for (let lv = 0; lv < 3; lv++) for (let i = 0; i < 5 - lv; i++) {
              const x = -LOT.hx - 12.5 - lv * 2.6, z = S(-24) + i * 6.4 + lv * 3.2;
              b.add(2.6, 2.6 * (lv + 1), 6.2, cols[(i + lv) % cols.length], x, 1.3 * (lv + 1), z);
              for (let n = -2; n <= 2; n++) addPerson(x, 2.6 * (lv + 1), z + n * 1.1, Math.PI / 2);
            }
          },
          lights() {   // searchlights sweeping up from the moored ship, deck lights along her side
            [[PIT_X + 13, -LOT.hz - 6], [PIT_X + 13, LOT.hz - 6], [-LOT.hx - 10, LOT.hz + 4]].forEach((q, k) => {
              b.add(1.6, 1.4, 1.6, 0x2a3142, q[0], 0.7, q[1]);
              const beam = add(beamCone(70, 3.2, 0xfff6d8, 0.17)); beam.position.set(q[0], 1.4, q[1]);
              movers.push((t) => beam.rotation.set(Math.sin(t * 0.5 + k * 2) * 0.5, 0, (q[0] > 0 ? 0.4 : -0.4) + Math.cos(t * 0.4 + k) * 0.25));
            });
            for (let k = 0, z = S(-46) - 46; z <= S(-46) + 46; z += 4, k++) glow.add(0.4, 0.4, 0.4, k % 2 ? 0xffcf33 : 0xffffff, PIT_X + 46.4, 5.2, z);
          },
        },
        airfield: {
          sponsors() {   // a plane towing a sponsor banner round the field
            const g = add(new THREE.Group()), pl = plane(0xe5484d);
            g.add(pl);
            box(14, 0.06, 0.06, 0x2a3142, -9.5, 0, 0, g);
            mesh(new THREE.PlaneGeometry(18, 3), new THREE.MeshBasicMaterial({ map: textTexture('TOFU EXPRESS', '#22b573', '#ffffff', 512, 96, 64), side: THREE.DoubleSide }), -25.5, 0, 0, g);
            movers.push((t) => { const a = t * 0.12; g.position.set(S(Math.cos(a) * 55), 28, S(Math.sin(a) * 40 - 30)); g.rotation.y = -a - Math.PI / 2; });
          },
          media() {   // a stunt biplane looping and trailing smoke
            const g = add(new THREE.Group()), pl = plane(0xffcf33);
            box(1.4, 0.15, 7, 0xffcf33, 0.3, 1.1, 0, pl);
            g.add(pl);
            const smoke = particles(160, 1.1);
            let last = null, puff = 0;
            movers.push((t) => {
              const dt = last == null ? 0 : Math.min(0.05, t - last); last = t;
              const a = t * 0.55, x = S(-4) + Math.cos(a) * 12, y = 24 + Math.sin(a) * 10, z = -LOT.hz - 30 + Math.sin(t * 0.13) * 10;
              g.position.set(x, y, z);
              g.rotation.set(0, Math.PI / 2, -a - Math.PI / 2);
              if ((puff -= dt) <= 0) { puff = 0.05; smoke.emit(x, y, z, 0, 0.3, 0, 3, 0xffffff); }
              smoke.step(dt, 0, 0, 1.5);
            });
          },
          lights() {   // approach lights down the runway, flashing towards the threshold in a chase
            const rx = -LOT.hx - 46, bulbs = [];
            for (let i = 0; i < 18; i++) {
              const z = S(30 - i * 9);
              [-6, 0, 6].forEach((dx) => { const m = mesh(new THREE.BoxGeometry(0.9, 0.4, 0.9), new THREE.MeshBasicMaterial({ color: 0xffffff }), rx + dx, 0.3, z, venueGroup); bulbs.push([m, i]); });
            }
            movers.push((t) => { const lead = Math.floor(t * 9) % 18; bulbs.forEach(([m, i]) => { const on = i === lead || i === (lead + 17) % 18; m.material.color.set(on ? 0xffffff : 0x5a5f6b); m.scale.setScalar(on ? 1.8 : 1); }); });
          },
        },
        pro: {
          sponsors() {   // a sponsor bridge across the lot
            const z = -LOT.hz + 10, w = LOT.hx * 2 + 4;
            b.add(1.4, 8, 1.4, 0xeef1f6, -w / 2, 4, z).add(1.4, 8, 1.4, 0xeef1f6, w / 2, 4, z).add(w + 1.4, 2.4, 1.6, 0xeef1f6, 0, 8.8, z);
            [-1, 1].forEach((sd) => { const m = mesh(new THREE.PlaneGeometry(w - 1, 1.8), new THREE.MeshBasicMaterial({ map: textTexture('KUMO TIRES  ·  APEX OIL', '#ffffff', '#e5484d', 1024, 128, 80) }), 0, 8.8, z + sd * 0.82, venueGroup); m.rotation.y = sd > 0 ? 0 : Math.PI; });
          },
          prep() {   // the winners' podium by the pit lane, champagne spraying
            const px = S(15), pz = -LOT.hz - 12;
            [[0, 2.2, 0xffcf33], [-2.6, 1.5, 0xc9d2e0], [2.6, 1, 0xd9651a]].forEach((q) => b.add(2.4, q[1], 2.4, 0xeef1f6, px + q[0], q[1] / 2, pz).add(2.5, 0.3, 2.5, q[2], px + q[0], q[1] - 0.15, pz));
            [[0, 2.2], [-2.6, 1.5], [2.6, 1]].forEach((q) => addPerson(px + q[0], q[1], pz, 0));
            b.add(0.5, 0.9, 0.5, 0xffcf33, px, 4.6, pz + 0.3);
            const fizz = particles(120, 0.3, true);
            let last = null;
            movers.push((t) => {
              const dt = last == null ? 0 : Math.min(0.05, t - last); last = t;
              if (Math.sin(t * 1.5) > 0.2) for (const dx of [-2.6, 2.6]) fizz.emit(px + dx, 3.4, pz, rand(-1, 1) - dx * 0.6, rand(4, 6), rand(-1, 1), 1, 0xfff2c4);
              fizz.step(dt, 9, 0.5);
            });
          },
          media() {   // a cable cam on wires from four masts, hanging over the leading car
            const m = [[-LOT.hx - 4, -LOT.hz - 4], [LOT.hx + 4, -LOT.hz - 4], [-LOT.hx - 4, LOT.hz + 4], [LOT.hx + 4, LOT.hz + 4]];
            m.forEach((q) => b.add(0.5, 18, 0.5, 0x8d99ad, q[0], 9, q[1]));
            const cam = add(new THREE.Group());
            box(1.2, 0.9, 1.2, 0x2a3142, 0, 0, 0, cam); box(0.5, 0.5, 0.7, 0x15181f, 0, -0.6, 0.3, cam);
            const wires = m.map(() => add(new THREE.Mesh(new THREE.BoxGeometry(1, 0.05, 0.05), mat(0x2a3142))));
            movers.push((t, dt) => {
              const lead = leadCar(), w = lead ? lead.m.g.position : { x: 0, z: 0 };
              cam.position.x += (w.x - cam.position.x) * Math.min(1, dt * 1.2); cam.position.z += (w.z - cam.position.z) * Math.min(1, dt * 1.2); cam.position.y = 11;
              wires.forEach((wr, k) => {
                const a = new V3(m[k][0], 18, m[k][1]), c = cam.position, len = a.distanceTo(c);
                wr.position.set((a.x + c.x) / 2, (a.y + c.y) / 2, (a.z + c.z) / 2); wr.scale.x = len;
                wr.lookAt(a); wr.rotateY(Math.PI / 2);
              });
            });
          },
        },
        stadium: {
          stands() {   // a giant fans' flag spread over the left stands
            const m = mesh(new THREE.PlaneGeometry(52, 15), new THREE.MeshBasicMaterial({ map: textTexture('GO  SIDEWAYS', '#ff6b2c', '#ffffff', 1024, 296, 150), side: THREE.DoubleSide }), 2, 10.4, -LOT.hz - 16 - 12, venueGroup);
            m.rotation.x = -Math.atan2(3, 1.5);   // lies along the rake of the far stands
            movers.push((t) => { m.position.y = 10.4 + Math.sin(t * 1.4) * 0.2; });
          },
          lights() {   // strobes flashing along the roof
            const strobes = [];
            for (let i = 0; i < 10; i++) { const m = mesh(new THREE.BoxGeometry(1.6, 1.4, 1), new THREE.MeshBasicMaterial({ color: 0xffffff }), S(-30 + i * 7), 2.6, -LOT.hz - 16 + 1.6, venueGroup); strobes.push(m); }
            for (let i = 0; i < 8; i++) { const m = mesh(new THREE.BoxGeometry(1, 1.4, 1.6), new THREE.MeshBasicMaterial({ color: 0xffffff }), -LOT.hx - 15 + 1.6, 2.6, S(-40 + i * 10), venueGroup); strobes.push(m); }
            movers.push((t) => strobes.forEach((m, k) => { m.visible = Math.sin(t * 13 + k * 2.3) > 0.6; }));
          },
          fans() {   // confetti cannons in the lot's corners
            const conf = particles(260, 0.45, true), spots = [[-LOT.hx - 2, -LOT.hz - 2], [LOT.hx + 2, -LOT.hz - 2], [-LOT.hx - 2, LOT.hz + 2], [LOT.hx + 2, LOT.hz + 2]];
            spots.forEach((q) => b.add(1.2, 1.6, 1.2, 0x2a3142, q[0], 0.8, q[1]));
            let last = null, next = 0;
            movers.push((t) => {
              const dt = last == null ? 0 : Math.min(0.05, t - last); last = t;
              if (t > next) {
                next = t + rand(2.5, 4.5);
                spots.forEach((q) => { for (let k = 0; k < 18; k++) conf.emit(q[0], 1.8, q[1], -q[0] * 0.12 + rand(-2, 2), rand(9, 14), -q[1] * 0.05 + rand(-2, 2), rand(3, 4.5), CROWD_COLORS[k % 6]); });
              }
              conf.step(dt, 5, 1.6);
            });
          },
        },
        neon: {
          lights() {   // lasers from the rooftops, sweeping over the lot
            [[S(-30), 24, S(-50), 0xff4fd8], [S(34), 26, S(-52), 0x3cf0ff], [S(-34), 20, S(26), 0x5dff8f], [S(36), 22, S(30), 0xa06bff]].forEach((q, k) => {
              const g = new THREE.CylinderGeometry(0.3, 0.3, 120, 6); g.translate(0, 60, 0);
              const laser = mesh(g, new THREE.MeshBasicMaterial({ color: q[3], transparent: true, opacity: 0.85, blending: THREE.AdditiveBlending, depthWrite: false }), q[0], q[1], q[2], venueGroup);
              glow.add(1.2, 1.2, 1.2, q[3], q[0], q[1], q[2]);
              movers.push((t) => laser.rotation.set(Math.sin(t * 0.8 + k) * 0.9 + 0.6 * Math.sign(q[2]) * -1, 0, Math.cos(t * 0.6 + k * 1.3) * 0.9 - Math.sign(q[0]) * 0.6));
            });
          },
          sponsors() {   // a turning hologram billboard over the club
            const g = add(new THREE.Group()); g.position.set(2, 24, -LOT.hz - 26);
            const ring = mesh(new THREE.TorusGeometry(7, 0.2, 6, 40), new THREE.MeshBasicMaterial({ color: 0x3cf0ff }), 0, 0, 0, g); ring.rotation.x = Math.PI / 2;
            const tex = textTexture('NEON  DRIFT', 'rgba(0,0,0,0)', '#3cf0ff', 512, 128, 84);
            const panel = mesh(new THREE.PlaneGeometry(12, 3), new THREE.MeshBasicMaterial({ map: tex, transparent: true, opacity: 0.9, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, depthWrite: false }), 0, 1.5, 0, g);
            const ring2 = mesh(new THREE.TorusGeometry(7, 0.2, 6, 40), new THREE.MeshBasicMaterial({ color: 0xff4fd8 }), 0, 3, 0, g); ring2.rotation.x = Math.PI / 2;
            b.add(0.6, 10, 0.6, 0x39405a, 2, 13, -LOT.hz - 26);
            movers.push((t) => { panel.rotation.y = t * 0.8; g.position.y = 24 + Math.sin(t * 1.2) * 0.4; });
          },
          media() {   // a news helicopter holding its spotlight on the leading car
            const heli = add(new THREE.Group());
            box(3.2, 1.6, 1.6, 0x2a3142, 0, 0, 0, heli); box(4, 0.4, 0.4, 0x2a3142, -3.4, 0.3, 0, heli); box(1.6, 0.8, 1.5, 0x9fd3ff, 1.3, 0.2, 0, heli);
            const blade = box(9, 0.08, 0.4, 0x15181f, 0, 1.1, 0, heli);
            glow.add(0.1, 0.1, 0.1, 0xffffff, 0, -100, 0);
            const spot = add(beamCone(1, 1, 0xfff6d8, 0.22));   // narrow at the tip, wide at the far end
            const face = flyForward(heli);
            movers.push((t) => {
              const a = t * 0.18, lead = leadCar(), w = lead ? lead.m.g.position : { x: 0, y: 0, z: 0 };
              heli.position.set(w.x * 0.3 + Math.cos(a) * 16 * FS, 26, w.z * 0.3 + Math.sin(a) * 16 * FS - 6);
              face(t); blade.rotation.y = t * 25;
              const h = heli.position, len = Math.hypot(w.x - h.x, h.y - 1, w.z - h.z);
              spot.position.set(h.x, h.y - 1, h.z);   // the tip at the helicopter...
              spot.scale.set(3, len, 3);
              spot.lookAt(w.x, 0.1, w.z); spot.rotateX(Math.PI / 2);   // ...the wide end on the car
            });
          },
        },
        carrier: {
          media() {   // a formation of jets roaring over the deck every so often
            const jets = add(new THREE.Group());
            [[0, 0], [-6, -5], [-6, 5]].forEach((q) => { const j = plane(0x8d949f); j.position.set(q[0], 0, q[1]); j.scale.setScalar(1.3); jets.add(j); glow.add(0.1, 0.1, 0.1, 0xffffff, 0, -100, 0); });
            movers.push((t) => { const c = (t % 14) / 14; jets.position.set(S(-160 + c * 320), 22, S(-20 + c * 30)); jets.rotation.y = -0.09; jets.visible = c < 0.6; });
          },
          lights() {   // landing lights chasing down the angled deck, red and green at its ends
            const bulbs = [];
            for (let i = 0; i < 16; i++) {
              const f = i / 15, x = -LOT.hx + 1 + f * (LOT.hx * 2 - 8), z = LOT.hz - 1 - f * (LOT.hz * 2 - 2);
              const m = mesh(new THREE.BoxGeometry(0.8, 0.3, 0.8), new THREE.MeshBasicMaterial({ color: 0xffffff }), x, 0.12, z, venueGroup);
              bulbs.push(m);
            }
            [[-LOT.hx + 1, LOT.hz - 1, 0xe5484d], [LOT.hx - 7, -LOT.hz + 1, 0x22b573]].forEach((q) => glow.add(1.4, 1.2, 1.4, q[2], q[0], 0.6, q[1]));
            movers.push((t) => { const lead = Math.floor(t * 10) % 16; bulbs.forEach((m, i) => { const on = i === lead || i === (lead + 15) % 16; m.material.color.set(on ? 0xfff2a8 : 0x6c7380); m.scale.setScalar(on ? 1.6 : 1); }); });
          },
          fans() {   // the ship dressed overall: lines of signal flags from the island to the deck
            const top = [PIT_X + 13, 30, -LOT.hz - 16];
            [[-LOT.hx - 20, 0, -LOT.hz - 40], [-LOT.hx - 20, 0, LOT.hz + 4], [PIT_X + 18, 0, LOT.hz + 8]].forEach((end, k) => {
              for (let i = 1; i < 30; i++) {
                const f = i / 30, x = top[0] + (end[0] - top[0]) * f, z = top[2] + (end[2] - top[2]) * f, y = top[1] + (end[1] + 1 - top[1]) * f - Math.sin(f * Math.PI) * 4;
                b.add(0.9, 0.9, 0.08, CROWD_COLORS[(i + k) % 9], x, y - 0.5, z, Math.atan2(end[0] - top[0], end[2] - top[2]));
              }
            });
          },
        },
      };
      const unique = (line) => { const u = UNIQUE[themeId] && UNIQUE[themeId][line]; if (u) u(); return !!u; };
      if (themeId === 'neon') {   // city traffic: cars with their lights on, up and down the street beside the lot and along the far one
        const cols = [0xf1f3f6, 0xffe14d, 0x232a44, 0xff6b2c, 0x3cf0ff];
        const routes = [
          { a: [-LOT.hx - 19.5, -LOT.hz - 60], b: [-LOT.hx - 19.5, LOT.hz + 40] }, { a: [-LOT.hx - 16.5, LOT.hz + 40], b: [-LOT.hx - 16.5, -LOT.hz - 60] },
          { a: [-LOT.hx - 60, -LOT.hz - 39], b: [PIT_X + 60, -LOT.hz - 39] }, { a: [PIT_X + 60, -LOT.hz - 36], b: [-LOT.hx - 60, -LOT.hz - 36] },
        ];
        routes.forEach((r, k) => {
          const len = Math.hypot(r.b[0] - r.a[0], r.b[1] - r.a[1]), ang = Math.atan2(-(r.b[1] - r.a[1]), r.b[0] - r.a[0]);
          for (let n = 0; n < 3; n++) {
            const g = add(new THREE.Group()), col = cols[(k + n) % cols.length];
            box(4.2, 1, 1.9, col, 0, 0.7, 0, g); box(2.2, 0.75, 1.7, col, -0.3, 1.55, 0, g);
            box(0.1, 0.3, 1.4, 0xfff6d8, 2.12, 0.85, 0, g).material = new THREE.MeshBasicMaterial({ color: 0xfff6d8 });
            box(0.1, 0.25, 1.5, 0xff3a3a, -2.12, 0.9, 0, g).material = new THREE.MeshBasicMaterial({ color: 0xff3a3a });
            g.rotation.y = ang;
            const off = n / 3, speed = 9 + k;
            movers.push((t) => { const f = ((t * speed / len) + off) % 1; g.position.set(r.a[0] + (r.b[0] - r.a[0]) * f, 0, r.a[1] + (r.b[1] - r.a[1]) * f); });
          }
        });
      }
      const clearOf = (x, z, r) => !P.pts.some((t) => Math.hypot(t.x - x, t.z - z) < r);   // away from the drift line
      const flat = (text, bg, fg, w, h, x, z, ry, alpha) => {   // a sign painted flat on the ground
        const m = mesh(new THREE.PlaneGeometry(w, h), new THREE.MeshBasicMaterial({ map: textTexture(text, bg, fg, 512, 128, 64), transparent: alpha < 1, opacity: alpha }), x, 0.045, z, venueGroup);
        m.rotation.set(-Math.PI / 2, 0, ry || 0);
        return m;
      };
      const person = (x, z, ry) => addPerson(x, 0, z, ry || 0);

      // Grandstands (10): a stand module for each of the first eight levels, then roofs on half, then on all
      const standsShown = Math.min(STAND_MODULES.length, lvl.stands);
      if (lvl.stands === 0) {
        for (let i = 0; i < 10; i++) addPerson(-LOT.hx - 2.2 + rand(-0.5, 0.5), 0, -16 + i * 3.4 + rand(-0.8, 0.8), Math.PI / 2);
      }
      const roofs = lvl.stands >= 10 ? STAND_MODULES.length : lvl.stands >= 9 ? 4 : 0;
      if (lvl.stands >= 10) unique('stands');
      STAND_MODULES.forEach((mod, j) => {
        if (standsShown <= j) return;
        const left = mod[0] === 'L', ry = left ? Math.PI / 2 : 0;
        const place = (lx, lz) => (left ? [-LOT.hx - 2.4 + lz, standAt(mod) - lx] : [standAt(mod) + lx, -LOT.hz - 2.4 + lz]);
        for (let k = 0; k < 3; k++) {
          const p = place(0, -k * 1.8 - 0.9);
          b.add(12, 0.9 * (k + 1), 1.8, k % 2 ? 0xcfd5df : 0xe1e6ee, p[0], 0.45 * (k + 1), p[1], ry);
          for (let n = -4; n <= 4; n++) {
            const q = place(n * 1.3 + rand(-0.15, 0.15), -k * 1.8 - 0.9);
            addPerson(q[0], 0.9 * (k + 1), q[1], ry);
          }
        }
        if (j < roofs) {
          const r = place(0, -2.8), c = j % 2 ? 0x19b3f5 : 0xff6b2c;
          b.add(12.6, 0.3, 6.2, c, r[0], 6.2, r[1], ry);
          [-5.8, 5.8].forEach((lx) => { const q = place(lx, -5.6); b.add(0.3, 6.2, 0.3, 0xdfe4ec, q[0], 3.1, q[1], ry); });
        }
      });

      // Sponsors (10): banners on the far fence, the start arch, banners on the near fence, flags, a pylon, the blimp, a balloon
      for (let i = 0; i < Math.min(4, lvl.sponsors); i++) {
        const tex = textTexture(BANNERS[i][0], BANNERS[i][1], '#ffffff', 512, 96, 58);
        mesh(new THREE.PlaneGeometry(7.8, 1.5), new THREE.MeshBasicMaterial({ map: tex }), -12.3 + i * 8.2, 1.9, -LOT.hz - 0.35, venueGroup);
      }
      if (lvl.sponsors >= 5) {
        const tube = mat(0xff6b2c);
        const az = S(-12.5), ax = S(11.2);
        [ax - 5.6, ax + 5.6].forEach((x) => mesh(new THREE.CylinderGeometry(0.75, 0.9, 7.4, 10), tube, x, 3.7, az, venueGroup, true));
        const beam = mesh(new THREE.CylinderGeometry(0.8, 0.8, 12.6, 10), tube, ax, 7.6, az, venueGroup, true);
        beam.rotation.z = Math.PI / 2;
        mesh(new THREE.PlaneGeometry(7, 1.1), new THREE.MeshBasicMaterial({ map: textTexture('SEND IT', '#ffffff', '#ff6b2c', 384, 64, 48) }),
          ax, 7.6, az + 0.85, venueGroup);
      }
      if (lvl.sponsors >= 6) {
        for (let i = 0; i < 4; i++) {
          const k = (i + 2) % BANNERS.length;
          b.add(7.9, 1.7, 0.2, 0xdfe4ec, -12.3 + i * 8.2, 1.15, LOT.hz + 0.45);
          mesh(new THREE.PlaneGeometry(7.8, 1.5), new THREE.MeshBasicMaterial({ map: textTexture(BANNERS[k][0], BANNERS[k][1], '#ffffff', 512, 96, 58) }),
            -12.3 + i * 8.2, 1.15, LOT.hz + 0.57, venueGroup);
        }
      }
      if (lvl.sponsors >= 7) {
        for (let i = 0; i < 7; i++) {
          const z = -LOT.hz + 4 + S(i * 11), x = PIT_X + 6;
          b.add(0.16, 7, 0.16, 0xdfe4ec, x, 3.5, z).add(0.1, 3.8, 1.4, CROWD_COLORS[i % 6], x, 5, z + 0.75);
        }
      }
      if (lvl.sponsors >= 8) {   // a sponsor pylon by the far corner, its sign turning
        const px = -LOT.hx - 9, pz = -LOT.hz - 12;
        b.add(1.2, 16, 1.2, 0x2a3142, px, 8, pz);
        const sign = new THREE.Group();
        sign.position.set(px, 17.5, pz);
        [0, Math.PI / 2].forEach((r, k) => {
          const m = mesh(new THREE.PlaneGeometry(7, 2.2), new THREE.MeshBasicMaterial({ map: textTexture(BANNERS[k][0], BANNERS[k][1], '#ffffff', 512, 160, 64), side: THREE.DoubleSide }), 0, 0, 0, sign);
          m.rotation.y = r;
        });
        venueGroup.add(sign);
        movers.push((t) => { sign.rotation.y = t * 0.6; });
      }
      if (lvl.sponsors >= 9) {
        const blimp = new THREE.Group();
        const hull = mesh(new THREE.SphereGeometry(1, 14, 10), mat(0xf6f8fc), 0, 0, 0, blimp, true);
        hull.scale.set(8, 2.8, 2.8);
        const band = mesh(new THREE.SphereGeometry(1, 14, 10), mat(0xff6b2c), 0, 0, 0, blimp);
        band.scale.set(3, 2.86, 2.86);
        box(2.6, 0.9, 1.1, 0x2a3142, 0, -3, 0, blimp);
        box(2.2, 2.6, 0.2, 0xff6b2c, -7, 1, 0, blimp);
        box(2.2, 0.2, 2.6, 0xff6b2c, -7, 0, 0, blimp);
        blimp.scale.setScalar(0.6);
        venueGroup.add(blimp);
        movers.push((t) => {
          const a = t * 0.07;
          blimp.position.set(S(Math.cos(a) * 30 - 4), 24, S(Math.sin(a) * 30 - 22));
          blimp.rotation.y = -a - Math.PI / 2;
        });
      }
      if (lvl.sponsors >= 10 && !unique('sponsors')) {   // a hot-air balloon drifting over the far side
        const bal = new THREE.Group();
        const env = mesh(new THREE.SphereGeometry(3, 12, 10), mat(0xffcf33), 0, 0, 0, bal, true);
        env.scale.set(1, 1.2, 1);
        for (let k = 0; k < 4; k++) { const st = mesh(new THREE.SphereGeometry(3.04, 12, 10, k * Math.PI / 2, Math.PI / 6), mat(0xe5484d), 0, 0, 0, bal); st.scale.set(1, 1.2, 1); }
        box(1.4, 1, 1.4, 0x8a5a3c, 0, -5, 0, bal);
        [-0.6, 0.6].forEach((x) => [-0.6, 0.6].forEach((z) => box(0.06, 2.2, 0.06, 0x2a3142, x, -3.6, z, bal)));
        venueGroup.add(bal);
        movers.push((t) => bal.position.set(S(-20 + Math.sin(t * 0.05) * 18), 30 + Math.sin(t * 0.3) * 1.2, S(-60 + Math.cos(t * 0.05) * 8)));
      }

      // Track prep (10): cones always, then tire walls, towers, kerbs, a board, more towers, barriers, marshals,
      // catch fencing, apex flags and a race control tower
      const cones = new Batch(new THREE.ConeGeometry(0.5, 1, 8), WHITE);
      corners.forEach((ci, n) => {
        const p = P.pts[ci], a = P.ang[ci], sg = Math.sign(P.kap[ci]);
        const ix = -Math.sin(a) * sg, iz = -Math.cos(a) * sg;   // towards the inside of the corner
        cones.add(1.1, 1.5, 1.1, 0xff7a1a, p.x + ix * 4.2, 0.78, p.z + iz * 4.2);
        b.add(1.2, 0.12, 1.2, 0xff7a1a, p.x + ix * 4.2, 0.08, p.z + iz * 4.2);
        if (lvl.prep >= 1) {
          for (let k = -2; k <= 2; k++) {
            const q = P.pts[(ci + k * 9 + P.N) % P.N], qa = P.ang[(ci + k * 9 + P.N) % P.N];
            const ox = Math.sin(qa) * sg, oz = Math.cos(qa) * sg;
            const wx = clamp(q.x + ox * 7.4, -LOT.hx + 1, LOT.hx - 1), wz = clamp(q.z + oz * 7.4, -LOT.hz + 1, LOT.hz - 1);
            if (!clearOf(wx, wz, 6)) continue;   // never on another part of the drift line
            b.add(1.4, 0.6, 1.4, 0x15181f, wx, 0.33, wz, qa).add(1.4, 0.6, 1.4, (k + n) % 2 ? 0xf1f3f6 : 0xe5484d, wx, 0.95, wz, qa);
          }
        }
        if (lvl.prep >= 3) {
          for (let k = -5; k <= 5; k++) {
            const idx = (ci + k * 5 + P.N) % P.N, q = P.pts[idx], qa = P.ang[idx];
            b.add(1.5, 0.1, 0.9, k % 2 ? 0xf1f3f6 : 0xe5484d, q.x - Math.sin(qa) * sg * 3.5, 0.08, q.z - Math.cos(qa) * sg * 3.5, qa);
          }
        }
        if (lvl.prep >= 9) {   // a flag on a pole at each apex
          const fx = p.x + ix * 5.6, fz = p.z + iz * 5.6;
          if (clearOf(fx, fz, 3)) b.add(0.12, 4, 0.12, 0xdfe4ec, fx, 2, fz).add(0.06, 1, 1.4, n % 2 ? 0xffcf33 : 0x2f8fff, fx, 3.4, fz + 0.7);
        }
      });
      cones.build(venueGroup);
      const tx = LOT.hx - 0.9, tz = LOT.hz - 0.9;
      const towers = lvl.prep >= 5 ? [[-tx, -tz], [tx, -tz], [-tx, tz], [tx, tz], [-tx, 0], [tx, 0]]
        : lvl.prep >= 2 ? [[-tx, -tz], [tx, -tz], [-tx, tz], [tx, tz]] : [];
      towers.forEach((t) => {
        b.add(0.4, 12, 0.4, 0x8d99ad, t[0], 6, t[1]);
        mesh(new THREE.BoxGeometry(2.6, 1, 0.7), mat(0xfff6c9, { emissive: 0xbfb27a }), t[0], 12.3, t[1], venueGroup).rotation.y = t[0] < 0 ? 0.6 : -0.6;
      });
      if (lvl.prep >= 4) {
        const bx = -LOT.hx + 5, bzz = -LOT.hz + 1.6;
        b.add(0.3, 5, 0.3, 0x8d99ad, bx - 3, 2.5, bzz).add(0.3, 5, 0.3, 0x8d99ad, bx + 3, 2.5, bzz).add(7.4, 3.4, 0.4, 0x15181f, bx, 6.4, bzz);
        mesh(new THREE.PlaneGeometry(7, 3), new THREE.MeshBasicMaterial({ map: textTexture('BIG ANGLE', '#15181f', '#ffcf33', 384, 160, 62) }),
          bx, 6.4, bzz + 0.22, venueGroup);
      }
      if (lvl.prep >= 6) {   // steel barriers inside the lot's edge, wherever the drift line is not close
        const rail = (x, z, along) => { if (clearOf(x, z, 4.2)) b.add(along ? 3 : 0.25, 0.5, along ? 0.25 : 3, 0xc9d1dd, x, 0.55, z).add(0.18, 0.7, 0.18, 0x7d8696, x, 0.35, z); };
        for (let x = -LOT.hx + 2; x < LOT.hx - 1; x += 3) { rail(x, -LOT.hz + 1.2, true); rail(x, LOT.hz - 1.2, true); }
        for (let z = -LOT.hz + 2; z < LOT.hz - 1; z += 3) { rail(-LOT.hx + 1.2, z, false); rail(LOT.hx - 1.2, z, false); }
      }
      if (lvl.prep >= 7) {   // marshal posts in the lot's corners, a marshal with a flag in each
        [[-LOT.hx + 2.6, -LOT.hz + 4.5], [LOT.hx - 2.6, -LOT.hz + 4.5], [-LOT.hx + 2.6, LOT.hz - 4.5], [LOT.hx - 2.6, LOT.hz - 4.5]].forEach((q, k) => {
          if (!clearOf(q[0], q[1], 3)) return;
          b.add(2, 2.2, 2, 0xff7a1a, q[0], 1.1, q[1]).add(2.3, 0.2, 2.3, 0xf1f3f6, q[0], 2.3, q[1]);
          person(q[0] + 1.6, q[1], 0);
          b.add(0.05, 1.2, 0.05, 0x2a3142, q[0] + 2.1, 2.2, q[1]).add(0.04, 0.6, 0.8, k % 2 ? 0xffcf33 : 0x22b573, q[0] + 2.1, 2.6, q[1] + 0.4);
        });
      }
      if (lvl.prep >= 8) {   // catch fencing round the far and left edges
        for (let x = -LOT.hx; x <= LOT.hx; x += 4) b.add(0.12, 3.6, 0.12, 0x8d99ad, x, 1.8, -LOT.hz - 1.1);
        b.add(LOT.hx * 2, 2.6, 0.04, 0x9aa4b6, 0, 2.2, -LOT.hz - 1.1).add(LOT.hx * 2, 0.08, 0.08, 0x8d99ad, 0, 3.55, -LOT.hz - 1.1);
      }
      if (lvl.prep >= 10 && !unique('prep')) {   // race control: a tall tower with glass all round, by the near corner
        const rx = -LOT.hx - 6, rz = LOT.hz - 2;
        b.add(3.4, 12, 3.4, 0xeef1f6, rx, 6, rz).add(4.6, 2.4, 4.6, 0x2a3142, rx, 13.2, rz).add(5, 0.4, 5, 0xff6b2c, rx, 14.6, rz);
        glow.add(4.7, 1.2, 4.7, 0x9fd3ff, rx, 13.2, rz);
      }

      // Lighting (5): lamp posts, string lights over the pit lane, floodlight towers, glowing kerbs, a light show
      if (lvl.lights >= 1) {
        const lamp = (x, z) => { b.add(0.25, 6, 0.25, 0x5a6478, x, 3, z).add(1.2, 0.15, 0.25, 0x5a6478, x + 0.5, 6, z); glow.add(0.6, 0.3, 0.6, 0xfff0c2, x + 1, 5.85, z); };
        [-12, 0, 12].forEach((x) => lamp(S(x), LOT.hz + 1.6));
        if (lvl.lights >= 2) [-26, -8, 8, 26].forEach((z) => lamp(PIT_X + 6.9, S(z)));
      }
      if (lvl.lights >= 2) {
        const lx = PIT_X - 4.4, cols = [0xffcf33, 0xff6b2c, 0x3cf0ff, 0xff4fd8, 0x7ed957];
        [-LOT.hz + 1, LOT.hz - 1].forEach((z) => b.add(0.2, 5.6, 0.2, 0x5a6478, lx, 2.8, z));
        for (let z = -LOT.hz + 2, k = 0; z < LOT.hz - 1; z += 1.5, k++) glow.add(0.3, 0.3, 0.3, cols[k % cols.length], lx, 5.2 - Math.abs(Math.sin(z * 0.2)) * 0.5, z);
      }
      if (lvl.lights >= 3) {
        [[-LOT.hx - 12, -LOT.hz - 10], [PIT_X + 10, -LOT.hz - 10], [-LOT.hx - 12, LOT.hz + 3], [PIT_X + 10, LOT.hz + 3]].forEach((q) => {
          b.add(0.8, 20, 0.8, 0x5a6478, q[0], 10, q[1]).add(5, 0.4, 1, 0x2a3142, q[0], 20, q[1]);
          for (let r = 0; r < 2; r++) for (let c = -1; c <= 1; c++) glow.add(1.3, 1, 0.3, 0xfff6d8, q[0] + c * 1.5, 21 + r * 1.2, q[1] + (q[1] < 0 ? 0.6 : -0.6));
        });
      }
      if (lvl.lights >= 4) {
        corners.forEach((ci) => {
          const sg = Math.sign(P.kap[ci]);
          for (let k = -5; k <= 5; k++) {
            const idx = (ci + k * 5 + P.N) % P.N, q = P.pts[idx], qa = P.ang[idx];
            glow.add(1.2, 0.06, 0.25, k % 2 ? 0x3cf0ff : 0xffffff, q.x + Math.sin(qa) * sg * 3.6, 0.1, q.z + Math.cos(qa) * sg * 3.6, qa);
          }
        });
      }
      if (lvl.lights >= 5 && !unique('lights')) {   // four coloured beams sweeping the sky from the corners
        const cone = new THREE.ConeGeometry(2.6, 46, 16, 1, true);
        cone.rotateX(Math.PI); cone.translate(0, 23, 0);
        [[-LOT.hx - 4, -LOT.hz - 4, 0xff4fd8], [LOT.hx + 4, -LOT.hz - 4, 0x3cf0ff], [-LOT.hx - 4, LOT.hz + 2, 0xffcf33], [LOT.hx + 4, LOT.hz + 2, 0x7ed957]].forEach((q, k) => {
          const beam = mesh(cone, new THREE.MeshBasicMaterial({ color: q[2], transparent: true, opacity: 0.18, depthWrite: false, blending: THREE.AdditiveBlending, side: THREE.DoubleSide }), q[0], 0.2, q[1], venueGroup);
          beam.renderOrder = 4;
          b.add(1.4, 0.8, 1.4, 0x2a3142, q[0], 0.4, q[1]);
          movers.push((t) => { beam.rotation.set(Math.sin(t * 0.7 + k * 1.7) * 0.45, 0, Math.cos(t * 0.55 + k) * 0.45); });
        });
      }

      // Track surface (5): fresh tarmac, painted run-off, drift-line markings, logos on the track, clipping points
      if (lvl.surface >= 1) {
        const fresh = mesh(new THREE.PlaneGeometry(LOT.hx * 2 - 1.2, LOT.hz * 2 - 1.2), new THREE.MeshBasicMaterial({ color: 0x000000, transparent: true, opacity: 0.16, depthWrite: false }), 0, 0.04, 0, venueGroup);
        fresh.rotation.x = -Math.PI / 2;
      }
      if (lvl.surface >= 2) {
        corners.forEach((ci) => {
          const sg = Math.sign(P.kap[ci]);
          for (let k = -4; k <= 4; k++) {
            const idx = (ci + k * 5 + P.N) % P.N, q = P.pts[idx], qa = P.ang[idx];
            const x = q.x + Math.sin(qa) * sg * 5.4, z = q.z + Math.cos(qa) * sg * 5.4;
            if (Math.abs(x) < LOT.hx - 0.8 && Math.abs(z) < LOT.hz - 0.8 && clearOf(x, z, 4.4)) b.add(1.6, 0.03, 2.2, k % 2 ? 0xe5484d : 0xf4f6fa, x, 0.05, z, qa);
          }
        });
      }
      if (lvl.surface >= 3) {
        for (let i = 0; i < P.N; i += 6) {
          const q = P.pts[i], qa = P.ang[i];
          [-1, 1].forEach((sd) => b.add(1.3, 0.03, 0.16, 0xf4f6fa, q.x + Math.sin(qa) * sd * 2.5, 0.05, q.z + Math.cos(qa) * sd * 2.5, qa));
        }
      }
      if (lvl.surface >= 4) {   // sponsor logos painted on the open tarmac
        const spots = [];
        for (let z = -LOT.hz + 6; z < LOT.hz - 6 && spots.length < 3; z += 3) for (let x = -LOT.hx + 6; x < LOT.hx - 6 && spots.length < 3; x += 3) {
          if (clearOf(x, z, 5.6) && spots.every((q) => Math.hypot(q[0] - x, q[1] - z) > 14)) spots.push([x, z]);
        }
        spots.forEach((q, k) => flat(BANNERS[k][0], 'rgba(0,0,0,0)', BANNERS[k][1], 8, 2, q[0], q[1], 0, 0.75));
      }
      if (lvl.surface >= 5 && !unique('surface')) {   // clipping points: a glowing marker at each apex
        corners.forEach((ci) => {
          const p = P.pts[ci], a = P.ang[ci], sg = Math.sign(P.kap[ci]);
          const x = p.x - Math.sin(a) * sg * 2.6, z = p.z - Math.cos(a) * sg * 2.6;
          const disc = mesh(new THREE.CircleGeometry(1, 20), new THREE.MeshBasicMaterial({ color: 0xffcf33, transparent: true, opacity: 0.85 }), x, 0.06, z, venueGroup);
          disc.rotation.x = -Math.PI / 2;
          glow.add(0.18, 1.6, 0.18, 0xffcf33, x, 0.8, z);
        });
      }

      // Fan zone (5), along the near edge: food stalls, merch tents, a big screen, a stage, fireworks
      const fz = LOT.hz + 6;
      if (lvl.fans >= 1) {
        [-14, -9, -4].map((x) => x + S(-14) + 14).forEach((x, k) => {
          b.add(3.4, 2.2, 2.4, 0xeef1f6, x, 1.1, fz).add(3.6, 0.2, 2.8, 0x2a3142, x, 2.3, fz);
          for (let c = 0; c < 4; c++) b.add(0.9, 0.5, 3, c % 2 ? 0xf4f6fa : CROWD_COLORS[k], x - 1.35 + c * 0.9, 2.7, fz + 0.2);
          person(x - 0.8, fz + 2, Math.PI); person(x + 0.9, fz + 2.6, Math.PI);
        });
      }
      if (lvl.fans >= 2) {
        const tent = new Batch(new THREE.ConeGeometry(1, 1, 4), WHITE);
        [13, 17.5, 22].map((x) => x + S(13) - 13).forEach((x, k) => {
          tent.add(3.2, 2.8, 3.2, [0xb56bff, 0x19b3f5, 0xff6fb5][k], x, 1.4, fz, Math.PI / 4);
          b.add(2, 0.8, 0.8, 0xdfe4ec, x, 0.4, fz + 2);
          person(x + 1, fz + 3, Math.PI);
        });
        tent.build(venueGroup);
      }
      if (lvl.fans >= 3) {
        const sx = S(-21), sz = fz + 2;
        b.add(0.4, 6, 0.4, 0x2a3142, sx - 3.2, 3, sz).add(0.4, 6, 0.4, 0x2a3142, sx + 3.2, 3, sz).add(7.4, 4.4, 0.5, 0x15181f, sx, 7.2, sz);
        mesh(new THREE.PlaneGeometry(6.8, 3.8), new THREE.MeshBasicMaterial({ map: textTexture('LIVE', '#e5484d', '#ffffff', 256, 144, 80) }), sx, 7.2, sz + 0.27, venueGroup);
      }
      if (lvl.fans >= 4) {   // a stage with a truss, speakers and lights
        const st = S(4);
        b.add(9, 1, 4.4, 0x2a3142, st, 0.5, fz + 1).add(9.4, 0.3, 0.3, 0x8d99ad, st, 5.2, fz - 1);
        [-4.6, 4.6].forEach((dx) => b.add(0.3, 5.2, 0.3, 0x8d99ad, st + dx, 2.6, fz - 1).add(1.2, 2.4, 1, 0x15181f, st + dx, 2.2, fz + 2));
        for (let k = 0; k < 6; k++) glow.add(0.5, 0.4, 0.4, CROWD_COLORS[k], st - 3.5 + k * 1.4, 4.9, fz - 0.8);
        for (let k = 0; k < 8; k++) person(st - 4 + k * 1.1 + rand(-0.2, 0.2), fz + 4.2 + rand(0, 1.2), Math.PI);
      }
      if (lvl.fans >= 5 && !unique('fans')) {   // fireworks over the far side, a burst every few seconds
        const N = 180, fw = new THREE.InstancedMesh(new THREE.SphereGeometry(0.9, 6, 4), new THREE.MeshBasicMaterial({ color: 0xffffff }), N);
        const pp = new Float32Array(N * 8);   // x y z vx vy vz age life
        fw.frustumCulled = false;
        for (let k = 0; k < N; k++) { fw.setColorAt(k, tmpCol.set(0xffffff)); pp[k * 8 + 6] = 1; pp[k * 8 + 7] = 0; }
        fw.instanceMatrix.array.fill(0);
        venueGroup.add(fw);
        let next = 0, nextBurst = 0, last = null;
        movers.push((t) => {
          const dt = last == null ? 0 : Math.min(0.05, t - last); last = t;
          if (t >= nextBurst) {
            nextBurst = t + rand(1.1, 2.2);
            const cx = S(rand(-16, 16)), cy = rand(16, 22), cz = S(rand(-46, -30)), col = CROWD_COLORS[Math.floor(rand(0, 6))];
            for (let k = 0; k < 30; k++) {
              const o = next * 8, th = rand(0, TAU), ph = Math.acos(rand(-1, 1)), sp = rand(7, 11);
              pp.set([cx, cy, cz, Math.sin(ph) * Math.cos(th) * sp, Math.cos(ph) * sp, Math.sin(ph) * Math.sin(th) * sp, 0, rand(1, 1.6)], o);
              fw.setColorAt(next, tmpCol.set(col));
              next = (next + 1) % N;
            }
            fw.instanceColor.needsUpdate = true;
          }
          const a = fw.instanceMatrix.array;
          for (let k = 0; k < N; k++) {
            const o = k * 8, m = k * 16;
            let sc = 0;
            if (pp[o + 6] < pp[o + 7]) {
              pp[o + 6] += dt; pp[o + 4] -= 6 * dt;
              pp[o] += pp[o + 3] * dt; pp[o + 1] += pp[o + 4] * dt; pp[o + 2] += pp[o + 5] * dt;
              sc = 1 - pp[o + 6] / pp[o + 7];
            }
            a[m] = sc; a[m + 5] = sc; a[m + 10] = sc; a[m + 12] = pp[o]; a[m + 13] = pp[o + 1]; a[m + 14] = pp[o + 2]; a[m + 15] = 1;
          }
          fw.instanceMatrix.needsUpdate = true;
        });
      }

      // Media (5): camera towers, a cameraman, a commentary box, a drone over the leader, a helicopter
      const camTower = (x, z, face) => {
        [[-1, -1], [1, -1], [-1, 1], [1, 1]].forEach((q) => b.add(0.16, 6, 0.16, 0x8d99ad, x + q[0], 3, z + q[1]));
        b.add(2.6, 0.2, 2.6, 0x8d99ad, x, 6, z).add(0.8, 0.7, 1.3, 0x2a3142, x, 6.6, z, face);
        person(x + 0.6, z, face);
        crowd.baseY[crowd.n - 1] += 6.1; tmpObj.position.set(x + 0.6, 6.85, z); tmpObj.rotation.set(0, face, 0); tmpObj.scale.set(0.8, 1.5, 0.6); tmpObj.updateMatrix(); crowd.mesh.setMatrixAt(crowd.n - 1, tmpObj.matrix);
      };
      if (lvl.media >= 1) camTower(-LOT.hx - 4, LOT.hz + 1, -0.5);
      if (lvl.media >= 2) {
        camTower(PIT_X + 9, -LOT.hz - 4, 2.4);
        b.add(0.6, 0.5, 0.9, 0x2a3142, S(9), 1.6, LOT.hz + 1.6);
        person(S(9) + 0.5, LOT.hz + 1.6, Math.PI);
      }
      if (lvl.media >= 3) {   // the commentary box, up on legs at the far corner
        const cx = -LOT.hx - 10, cz = -LOT.hz - 10;
        [[-2, -1.5], [2, -1.5], [-2, 1.5], [2, 1.5]].forEach((q) => b.add(0.3, 8, 0.3, 0x5a6478, cx + q[0], 4, cz + q[1]));
        b.add(5, 3, 3.6, 0xeef1f6, cx, 9.5, cz).add(5.4, 0.3, 4, 0x2a3142, cx, 11.15, cz);
        glow.add(4.6, 1.4, 0.1, 0x9fd3ff, cx, 9.7, cz + 1.82);
        mesh(new THREE.PlaneGeometry(2.4, 0.8), new THREE.MeshBasicMaterial({ map: textTexture('ON AIR', '#e5484d', '#ffffff', 256, 80, 52) }), cx, 11.9, cz + 1.9, venueGroup);
      }
      if (lvl.media >= 4) {   // a drone that follows the leading car
        const drone = new THREE.Group();
        box(0.9, 0.3, 0.9, 0x2a3142, 0, 0, 0, drone);
        const props = [];
        [[-0.8, -0.8], [0.8, -0.8], [-0.8, 0.8], [0.8, 0.8]].forEach((q) => { box(0.5, 0.06, 0.08, 0x2a3142, q[0] / 2, 0, q[1] / 2, drone); props.push(box(0.9, 0.03, 0.12, 0xdfe4ec, q[0], 0.12, q[1], drone)); });
        drone.position.set(0, 9, 0);
        venueGroup.add(drone);
        movers.push((t, dt) => {
          let lead = null;
          cars.forEach((c) => { if (!lead && c.state === 'run' && c.m) lead = c; });
          const want = lead ? lead.m.g.position : { x: 0, z: 0 };
          drone.position.x += (want.x - drone.position.x) * Math.min(1, dt * 1.5);
          drone.position.z += (want.z + 4 - drone.position.z) * Math.min(1, dt * 1.5);
          drone.position.y = 9 + Math.sin(t * 2) * 0.3;
          props.forEach((pr, k) => { pr.rotation.y = t * 30 + k; });
        });
      }
      if (lvl.media >= 5 && !unique('media')) {   // a TV helicopter circling high above
        const heli = new THREE.Group();
        box(3.2, 1.6, 1.6, 0x2f8fff, 0, 0, 0, heli);
        box(4, 0.4, 0.4, 0x2f8fff, -3.4, 0.3, 0, heli).add(box(0.2, 1.4, 0.8, 0x2f8fff, -1.9, 0.5, 0));
        glow.add(0.1, 0.1, 0.1, 0xffffff, 0, -100, 0);
        const blade = box(9, 0.08, 0.4, 0x2a3142, 0, 1.1, 0, heli), tail = box(0.1, 1.6, 0.2, 0x2a3142, -5.4, 0.7, 0.3, heli);
        box(1.6, 0.8, 1.5, 0x9fd3ff, 1.3, 0.2, 0, heli);
        heli.scale.setScalar(0.9);
        venueGroup.add(heli);
        const face = flyForward(heli);
        movers.push((t) => {
          const a = t * 0.12;
          heli.position.set(S(Math.cos(a) * 42), 34, S(Math.sin(a) * 42 - 10));
          face(t);
          blade.rotation.y = t * 25; tail.rotation.x = t * 30;
        });
      }
      glow.build(venueGroup, false);
      crowd.mesh.count = crowd.n;
      crowd.mesh.instanceMatrix.needsUpdate = true;
      b.build(venueGroup);
    }

    /* ----- Smoke and tire marks ----- */
    const SMOKE_N = 560;
    const smoke = {
      mesh: new THREE.InstancedMesh(new THREE.IcosahedronGeometry(1, 0),
        new THREE.MeshLambertMaterial({ color: 0xffffff, emissive: 0x666666, transparent: true, opacity: 0.72, depthWrite: false }), SMOKE_N),
      p: new Float32Array(SMOKE_N * 9), next: 0,   // x y z vx vy vz age life size
    };
    smoke.mesh.frustumCulled = false;
    smoke.mesh.renderOrder = 3;
    for (let i = 0; i < SMOKE_N; i++) { smoke.mesh.setColorAt(i, tmpCol.set(0xffffff)); smoke.p[i * 9 + 6] = 1; smoke.p[i * 9 + 7] = 0; }
    smoke.mesh.instanceMatrix.array.fill(0);
    scene.add(smoke.mesh);
    function puff(x, y, z, vx, vy, vz, sizeV, life, color) {
      const i = smoke.next; smoke.next = (i + 1) % SMOKE_N;
      const o = i * 9, p = smoke.p;
      p[o] = x; p[o + 1] = y; p[o + 2] = z; p[o + 3] = vx; p[o + 4] = vy; p[o + 5] = vz; p[o + 6] = 0; p[o + 7] = life; p[o + 8] = sizeV;
      smoke.mesh.setColorAt(i, tmpCol.set(color));
      smoke.mesh.instanceColor.needsUpdate = true;
    }
    function updateSmoke(dt) {
      const p = smoke.p, a = smoke.mesh.instanceMatrix.array, damp = Math.exp(-1.8 * dt);
      for (let i = 0; i < SMOKE_N; i++) {
        const o = i * 9, m = i * 16;
        let sc = 0;
        if (p[o + 6] < p[o + 7]) {
          p[o + 6] += dt;
          p[o] += p[o + 3] * dt; p[o + 1] += p[o + 4] * dt; p[o + 2] += p[o + 5] * dt;
          p[o + 3] *= damp; p[o + 5] *= damp;
          const t = p[o + 6] / p[o + 7];
          sc = t >= 1 ? 0 : p[o + 8] * (0.45 + 1.5 * t) * (t > 0.6 ? (1 - t) / 0.4 : 1);
        }
        a[m] = sc; a[m + 5] = sc; a[m + 10] = sc; a[m + 12] = p[o]; a[m + 13] = p[o + 1]; a[m + 14] = p[o + 2]; a[m + 15] = 1;
      }
      smoke.mesh.instanceMatrix.needsUpdate = true;
    }

    const MARK_N = 1300;
    const markGeo = new THREE.PlaneGeometry(1, 1);
    markGeo.rotateX(-Math.PI / 2);
    const marks = {
      mesh: new THREE.InstancedMesh(markGeo,
        new THREE.MeshBasicMaterial({ color: 0x10131a, transparent: true, opacity: 0.4, depthWrite: false }), MARK_N),
      next: 0,
    };
    marks.mesh.frustumCulled = false;
    marks.mesh.renderOrder = 1;
    marks.mesh.instanceMatrix.array.fill(0);
    scene.add(marks.mesh);
    function mark(x, z, ang, len) {
      tmpObj.position.set(x, 0.06, z);
      tmpObj.rotation.set(0, ang, 0);
      tmpObj.scale.set(len, 1, 0.46);
      tmpObj.updateMatrix();
      marks.mesh.setMatrixAt(marks.next, tmpObj.matrix);
      marks.next = (marks.next + 1) % MARK_N;
      marks.mesh.instanceMatrix.needsUpdate = true;
    }

    /* ----- Cars ----- */
    const cars = new Map();
    let time = 0, speed0 = 15, spread = 0;

    /* A car stops nose-in at its garage. */
    function tentSpot(i) { return { x: PIT_X, z: tentZ(i), h: 0 }; }

    function ensureCar(sc, index) {
      let c = cars.get(sc.id);
      const sig = carSignature(sc);
      if (!c) {
        const spot = tentSpot(index);
        c = { id: sc.id, state: 'parked', s: 0, slip: 0, x: spot.x, z: spot.z, heading: spot.h, vx: 0, vz: 0, spin: 0, t: 0,
          accrued: 0, popT: rand(0.6, 1.6), grace: 4, markD: 0, flameT: 0, lastSign: 0, repairT: 0, repairDur: 1, mech: null,
          pit: false, pitIn: nextPit(),
          from: null, to: null, dur: 1, m: null, sig: '' };
        cars.set(sc.id, c);
      }
      if (c.sig !== sig) {
        if (c.m) { scene.remove(c.m.g); disposeGroup(c.m.g); }
        c.m = makeCarMesh(sc);
        c.m.g.scale.setScalar(CAR_SCALE);
        c.m.len *= CAR_SCALE; c.m.wid *= CAR_SCALE;
        scene.add(c.m.g);
        c.sig = sig;
      }
      c.m.setLamps(!!theme.light);   // lamps on at a night venue
      c.sc = sc;
      c.index = index;
      c.lane = ((index % 3) - 1) * 1.1;
      return c;
    }

    /* Seconds of drifting until a car's next pit stop: each car rolls its own. */
    function nextPit() { return rand(D.PIT_EVERY[0], D.PIT_EVERY[1]); }
    /* Leave the line and drive into this car's own pit to be worked on. */
    /* Pit stops: the car turns off the track at the top of the lane, drives down it to its garage and later on to
       the lane's far end, where it waits for a gap like any car rejoining. */
    let sEntry = nearestS(P, LANE_X(), -LOT.hz + 4);
    const laneEntry = () => ({ x: LANE_X(), z: -LOT.hz + 8 });
    function laneRoute(c, pts, then) {
      c.state = 'pitdrive'; c.route = pts; c.rIdx = 0; c.then = then; c.t = 0;
    }
    function startLanePit(c) {
      const g = tentSpot(c.index), e = laneEntry();
      c.pit = true;
      laneRoute(c, [{ x: e.x, z: Math.max(e.z, c.z + 3) }, { x: LANE_X(), z: g.z - 5 }, { x: g.x, z: g.z }], 'wait');
    }
    function startLaneOut(c) {
      const g = tentSpot(c.index);
      laneRoute(c, [{ x: LANE_X(), z: g.z + 5 }, { x: LANE_X(), z: LOT.hz - 6 }], 'queue');
    }
    function driveRoute(c, dt) {
      const q = c.route[c.rIdx], dx = q.x - c.x, dz = q.z - c.z, d = Math.hypot(dx, dz);
      const last = c.rIdx === c.route.length - 1, v = (last && c.then === 'wait' ? 6 : 11) * BIG_SPEED;
      if (d > 0.05) {
        const step = Math.min(d, v * dt);
        c.x += dx / d * step; c.z += dz / d * step;
        c.heading += wrapPi(Math.atan2(-dz, dx) - c.heading) * (1 - Math.exp(-dt * 8));
      }
      if (d <= 0.3) {
        if (!last) { c.rIdx++; return; }
        c.route = null;
        if (c.then === 'wait') { c.state = 'wait'; c.t = 0; c.waitSince = time; c.heading = tentSpot(c.index).h; }
        else { c.state = 'queue'; c.to = null; }
      }
    }

    function park(c) {
      const spot = tentSpot(c.index);
      c.pit = false;
      c.state = 'parked'; c.x = spot.x; c.z = spot.z; c.heading = spot.h; c.slip = 0;
    }

    function syncCars() {
      const seen = new Set();
      state.cars.forEach((sc, i) => {
        const c = ensureCar(sc, i);
        seen.add(sc.id);
        if (sc.driver == null && (c.state === 'run' || c.state === 'queue' || c.state === 'merge')) park(c);
        if (sc.driver == null && c.state === 'parked') park(c);
        if (sc.driver != null && c.state === 'parked') startLaneOut(c);
      });
      cars.forEach((c, id) => {
        if (seen.has(id)) return;
        if (c.mech) { c.mech.state = 'back'; c.mech.car = null; }
        scene.remove(c.m.g); disposeGroup(c.m.g);
        cars.delete(id);
      });
    }

    function arcGap(a, b) { let d = Math.abs(a - b) % P.L; return d > P.L / 2 ? P.L - d : d; }

    /* Is the stretch of track around `s` free of cars for the next `dur` seconds? */
    function gapClear(self, s, dur) {
      const back = speed0 * dur + 12;
      let ok = true;
      cars.forEach((o) => {
        if (o === self || !ok) return;
        if (o.state === 'run') {
          const ahead = (((s - o.s) % P.L) + P.L) % P.L;   // how far `s` is in front of the other car
          if (ahead < back || P.L - ahead < 11) ok = false;
        } else if (o.state === 'merge' && o.to && arcGap(o.to.s, s) < 12) ok = false;
      });
      return ok;
    }

    function startCrash(c) {
      samplePath(P, c.s, tmp);
      const sp = speed0 * 0.75, sg = Math.sign(tmp.kap) || 1;
      const tx = Math.cos(tmp.ang), tz = -Math.sin(tmp.ang);
      const ox = Math.sin(tmp.ang) * sg, oz = Math.cos(tmp.ang) * sg;   // outside of the corner
      c.vx = tx * sp * 0.7 + ox * sp * 0.55; c.vz = tz * sp * 0.7 + oz * sp * 0.55;
      c.spin = (Math.random() < 0.5 ? -1 : 1) * rand(9, 13);
      c.state = 'spin'; c.t = 0;
      for (let i = 0; i < 16; i++) puff(c.x + rand(-1, 1), rand(0.5, 1.5), c.z + rand(-1, 1), rand(-4, 4), rand(1, 4), rand(-4, 4), rand(0.7, 1.2), rand(0.7, 1.3), 0x4a4f5c);
      if (hooks.crash) hooks.crash(c.sc, c.x, c.z);
    }

    function wheelWorld(c, lx, lz, out) {
      const ch = Math.cos(c.heading), sh = Math.sin(c.heading);
      out.x = c.x + lx * ch + lz * sh;
      out.z = c.z - lx * sh + lz * ch;
      return out;
    }

    function updateCar(c, dt) {
      const sc = c.sc, parts = sc.parts, m = c.m;
      const maxSlip = (26 + parts.angle * 6) * Math.PI / 180;
      let steer = 0, smokeAmt = 0;

      if (c.state === 'run') {
        samplePath(P, c.s, tmp);
        samplePath(P, c.s + 5.5, tmp2);
        const v0 = speed0 * (1 - 0.22 * Math.min(1, Math.abs(tmp.kap) * 14)) * (c.pace || 1);
        c.s = (c.s + v0 * dt) % P.L;
        const want = maxSlip * Math.tanh(tmp2.kap / 0.05);
        c.slip += (want - c.slip) * (1 - Math.exp(-dt * 5.5));
        const lx = -Math.sin(tmp.ang), lz = -Math.cos(tmp.ang);
        c.x = tmp.x + lx * c.lane; c.z = tmp.z + lz * c.lane;
        c.heading = tmp.ang + c.slip;
        steer = -c.slip * 0.85;
        smokeAmt = clamp((Math.abs(c.slip) - 0.1) / 0.45, 0, 1);
        // tire marks from the rear wheels
        c.markD += v0 * dt;
        if (smokeAmt > 0.15 && c.markD > 0.62) {
          c.markD = 0;
          [-1, 1].forEach((side) => { wheelWorld(c, -m.len * 0.31, side * m.wid * 0.46, tmp2); mark(tmp2.x, tmp2.z, tmp.ang, 0.85); });
        }
        // turbo flames when the car flicks the other way
        const sign = Math.sign(want);
        if (parts.turbo >= 2 && sign !== 0 && sign !== c.lastSign) c.flameT = 0.16;
        if (sign !== 0) c.lastSign = sign;
        // crash roll: only mid-drift, after a grace period
        c.grace -= dt;
        if (c.grace <= 0 && smokeAmt > 0.4 && Math.random() < G.carCrashRate(state, sc) * 1.5 * dt) startCrash(c);
        // pit stop: due after some drifting, taken out of a drift's middle rather than in it
        c.pitIn -= dt;
        if (c.state === 'run' && c.pitIn <= 0 && (((sEntry - c.s) % P.L) + P.L) % P.L < v0 * dt * 1.5 + 0.5) startLanePit(c);   // as it passes the lane's entry
        // earnings pop-ups
        c.popT -= dt;
        if (c.popT <= 0 && c.accrued >= 0.1) {
          if (hooks.popup) hooks.popup(c.x, 2.6, c.z, '+' + G.money(c.accrued, 1), 'cash');
          c.accrued = 0; c.popT = rand(1.5, 2.4);
        }
      } else if (c.state === 'spin') {
        c.t += dt;
        c.x += c.vx * dt; c.z += c.vz * dt;
        if (c.x < BOUNDS.x0 || c.x > BOUNDS.x1) { c.x = clamp(c.x, BOUNDS.x0, BOUNDS.x1); c.vx *= -0.4; }
        if (c.z < BOUNDS.z0 || c.z > BOUNDS.z1) { c.z = clamp(c.z, BOUNDS.z0, BOUNDS.z1); c.vz *= -0.4; }
        const d = Math.exp(-3.2 * dt);
        c.vx *= d; c.vz *= d;
        c.heading += c.spin * dt; c.spin *= Math.exp(-2.4 * dt);
        c.slip *= d;
        if (c.t < 0.6 && Math.random() < 40 * dt) puff(c.x, 0.5, c.z, rand(-2, 2), rand(1, 3), rand(-2, 2), rand(0.6, 1), rand(0.6, 1.1), 0xdfe3ea);
        if (c.t > 1.2) { c.state = 'wait'; c.t = 0; c.waitSince = time; }
      } else if (c.state === 'pitdrive') {
        driveRoute(c, dt);
        smokeAmt = 0;
      } else if (c.state === 'wait' || c.state === 'repair') {
        c.t += dt;
        if (c.t > 0.3 && !c.pit) { c.t = 0; wheelWorld(c, m.len * 0.35, 0, tmp2); puff(tmp2.x, 1.1, tmp2.z, rand(-0.4, 0.4), rand(1.5, 2.6), rand(-0.4, 0.4), rand(0.4, 0.7), rand(0.9, 1.5), 0x3b404c); }
        if (c.state === 'repair') {
          c.repairT += dt;
          if (c.repairT >= c.repairDur) {
            if (c.mech) { c.mech.state = 'back'; c.mech.car = null; c.mech = null; }
            c.state = 'queue'; c.to = null;
            c.pitIn = nextPit();   // a fresh timer after a pit stop or a crash repair alike
            if (c.pit) { c.pit = false; startLaneOut(c); }
            else {
              if (hooks.repaired) hooks.repaired(sc);
              if (hooks.popup) hooks.popup(c.x, 2.6, c.z, 'Fixed!', 'good');
            }
          }
        }
      } else if (c.state === 'queue') {
        if (sc.driver == null) { park(c); }
        else {
          const s = (nearestS(P, c.x, c.z) + 7) % P.L;
          samplePath(P, s, tmp);
          const lx = -Math.sin(tmp.ang), lz = -Math.cos(tmp.ang);
          const tx = tmp.x + lx * c.lane, tz = tmp.z + lz * c.lane;
          const dur = clamp(Math.hypot(tx - c.x, tz - c.z) / 20, 0.6, 2.4);
          if (gapClear(c, s, dur)) {
            c.state = 'merge'; c.t = 0; c.dur = dur;
            c.from = { x: c.x, z: c.z, h: c.heading };
            c.to = { s, x: tx, z: tz, h: tmp.ang };
          }
        }
      } else if (c.state === 'merge') {
        c.t += dt;
        const k = ease(Math.min(1, c.t / c.dur));
        const dirH = Math.atan2(-(c.to.z - c.from.z), c.to.x - c.from.x);
        c.x = lerp(c.from.x, c.to.x, k); c.z = lerp(c.from.z, c.to.z, k);
        const aim = k < 0.7 ? dirH : c.to.h;
        c.heading += wrapPi(aim - c.heading) * (1 - Math.exp(-dt * 9));
        smokeAmt = 0.25;
        if (c.t >= c.dur) { c.state = 'run'; c.s = c.to.s; c.heading = c.to.h; c.slip = 0; c.grace = 5; c.to = null; }
      }

      // smoke from the rear tires
      if (smokeAmt > 0) {
        const rate = smokeAmt * Math.min(34, 18 + parts.tires * 3.2);
        const col = parts.tires >= 4 ? tmpCol.set(0xffffff).lerp(new THREE.Color(sc.color), 0.4).getHex() : 0xffffff;
        const big = 1 + parts.tires * 0.06;
        [-1, 1].forEach((side) => {
          if (Math.random() < rate * dt) {
            wheelWorld(c, -m.len * 0.33, side * m.wid * 0.46, tmp2);
            puff(tmp2.x, 0.6, tmp2.z, -Math.cos(c.heading) * 2 + rand(-1, 1), rand(1.1, 2.3), Math.sin(c.heading) * 2 + rand(-1, 1),
              rand(0.7, 1.15) * big, rand(0.75, 1.25), col);
          }
        });
      }

      // pose, and the wheels turning for how far the car moved
      if (m.px !== undefined) {
        const dx = c.x - m.px, dz = c.z - m.pz, d = Math.hypot(dx, dz);
        spinWheels(m, dx * Math.cos(c.heading) - dz * Math.sin(c.heading) < 0 ? -d : d, c.slip, dt);
      }
      m.px = c.x; m.pz = c.z;
      m.g.position.set(c.x, 0, c.z);
      m.g.rotation.y = c.heading;
      const drop = Math.min(0.17, parts.stance * 0.034), camber = Math.min(0.22, parts.stance * 0.044);
      m.body.position.y = -drop;
      m.body.rotation.x = clamp(c.slip * 0.14, -0.09, 0.09);
      m.wheels.forEach((w) => {
        w.pivot.position.y = 0.4;
        w.pivot.rotation.y = w.front ? steer : 0;
        w.camber.rotation.x = -w.side * camber;
      });
      c.flameT -= dt;
      m.flame.visible = c.flameT > 0;
    }

    /* ----- Mechanics ----- */
    const mechs = [];
    const MECH_COLORS = [0xff8a1f, 0x19b3f5, 0x7ed957, 0xffd23f, 0xb56bff, 0xff6fb5];
    /* Mechanic i works pit i, and waits by its garage. */
    function mechHome(i) {   // (a mechanic whose pit isn't open yet, in an old save, waits by pit 1)
      return i < state.slots ? { x: PIT_X - 4.4, z: tentZ(i) + 4.4 } : { x: PIT_X - 4.4, z: tentZ(0) + 6.6 + (i - state.slots) * 2.2 };
    }
    function syncMechs() {
      while (mechs.length > state.mech.count) {   // only after a reset
        const mm = mechs.pop();
        if (mm.car) { mm.car.mech = null; if (mm.car.state === 'repair') mm.car.state = 'wait'; }
        scene.remove(mm.g);
      }
      while (mechs.length < state.mech.count) {
        const i = mechs.length, h = mechHome(i);
        const mm = { g: makeMechanic(MECH_COLORS[i % MECH_COLORS.length]), x: h.x, z: h.z, state: 'idle', car: null, hop: rand(0, 6), i };
        scene.add(mm.g);
        mechs.push(mm);
      }
    }
    function updateMechs(dt) {
      // hand waiting cars to free mechanics: each takes its own pit's car first; a car from a pit with no mechanic of
      // its own goes to whichever mechanic is free, oldest first (and takes UNSTAFFED_SLOW times as long)
      const waiting = [];
      cars.forEach((c) => { if (c.state === 'wait' && !c.mech) waiting.push(c); });
      waiting.sort((a, b) => a.waitSince - b.waitSince);
      mechs.forEach((mm) => {
        if (!(mm.state === 'idle' || mm.state === 'back') || !waiting.length) return;
        let k = waiting.findIndex((c) => c.index === mm.i);
        if (k < 0) k = waiting.findIndex((c) => c.index >= mechs.length);
        if (k < 0) return;
        const c = waiting.splice(k, 1)[0];
        mm.car = c; c.mech = mm; mm.state = 'go';
      });
      mechs.forEach((mm) => {
        let tx = mm.x, tz = mm.z, moving = false;
        if (mm.state === 'go' && mm.car) { tx = mm.car.x; tz = mm.car.z; }
        else if (mm.state === 'back' || mm.state === 'go') { const h = mechHome(mm.i); tx = h.x; tz = h.z; if (mm.state === 'go') mm.state = 'back'; }
        if (mm.state === 'go' || mm.state === 'back') {
          const dx = tx - mm.x, dz = tz - mm.z, d = Math.hypot(dx, dz), stop = mm.state === 'go' ? 3.4 : 0.2;
          if (d > stop + 0.05) {   // the margin matters: stepping to exactly `stop` can leave d a hair above it for ever
            const step = Math.min(d - stop, 13 * dt);
            mm.x += dx / d * step; mm.z += dz / d * step;
            mm.g.rotation.y = Math.atan2(-dz, dx);
            moving = true;
          } else if (mm.state === 'go') {
            mm.state = 'work';
            const pt = G.pitTime(state), slow = mm.car.index === mm.i ? 1 : D.UNSTAFFED_SLOW;   // another pit's mechanic is slower
            mm.car.state = 'repair'; mm.car.repairT = 0;
            mm.car.repairDur = (mm.car.pit ? rand(pt[0], pt[1]) : G.carRepairBase(state, mm.car.sc)) * slow;
          } else { mm.state = 'idle'; mm.g.rotation.y = Math.PI; }
        }
        mm.hop += dt * (moving ? 16 : mm.state === 'work' ? 11 : 0);
        const hopY = moving ? Math.abs(Math.sin(mm.hop)) * 0.45 : mm.state === 'work' ? Math.abs(Math.sin(mm.hop)) * 0.22 : 0;
        mm.g.position.set(mm.x, hopY, mm.z);
      });
    }

    /* ----- Frame ----- */
    const world = { hype: 0.5 };

    function setTheme() {
      themeId = G.place(state).id;
      theme = themeOf(state);   // buildStatic sets the lights for it
      setFootprint(themeId);
      P = buildPath(trackPoints(themeId));
      sEntry = nearestS(P, LANE_X(), -LOT.hz + 4);
      fitShadows();
      needFit = true;
      corners = findCorners(P);
      scene.background.set(theme.sky);
      scene.fog.color.set(theme.sky);
      buildStatic();
      marks.mesh.instanceMatrix.array.fill(0);
      marks.mesh.instanceMatrix.needsUpdate = true;
      mechs.forEach((mm) => { const h = mechHome(mm.i); mm.x = h.x; mm.z = h.z; mm.state = 'idle'; mm.car = null; });
      cars.forEach((c) => { c.mech = null; park(c); });   // every car starts from its pit on the new line
      venueSig = '';
    }

    function venueSignature() { return [state.slots].concat(D.VENUE.map((v) => state.venue[v.id])).join('|') + '|' + state.cars.map((c) => c.color).join(','); }
    function sync() {
      if (G.place(state).id !== themeId) setTheme();
      const sig = venueSignature();
      if (sig !== venueSig) { venueSig = sig; buildVenue(); }
      syncCars();
      syncMechs();
    }

    function update(dt) {
      time += dt;
      cars.forEach((c) => { if (c.m && c.m.anim.length) animateCar(c.m, time); });
      resize();
      const k = 1 - Math.exp(-dt * 9);
      if (Math.abs(inset.topT - inset.top) > 0.5 || Math.abs(inset.bottomT - inset.bottom) > 0.5) {
        inset.top = lerp(inset.top, inset.topT, k); inset.bottom = lerp(inset.bottom, inset.bottomT, k);
        needFit = true;
      }
      if (needFit) fit();
      stepGlide(dt);

      // one pace for the whole field, so cars keep their gaps; engines and turbos speed everyone up a little
      let lv = 0, n = 0;
      cars.forEach((c) => { if (c.state === 'run') { lv += c.sc.parts.engine + c.sc.parts.turbo; n++; } });
      speed0 = lerp(speed0, (15 + Math.min(7, n ? (lv / n) * 0.7 : 0)) * BIG_SPEED, 1 - Math.exp(-dt));

      // Spacing. Normally the cars keep the gaps they have; in a drift meet they close up behind the
      // leader into a tandem train, and afterwards they ease back out round the lap.
      const train = G.boost(state).train;
      const runners = [];
      cars.forEach((c) => { c.pace = 1; if (c.state === 'run') runners.push(c); });
      if (runners.length > 1 && (train || spread > 0)) {
        if (train) spread = 20;                                   // seconds of easing apart once the meet is over
        const lead = runners.reduce((a, c) => (c.id < a.id ? c : a));
        const behind = (c) => (((lead.s - c.s) % P.L) + P.L) % P.L;
        const gap = train ? 9.5 : P.L / runners.length;
        runners.filter((c) => c !== lead).sort((a, c) => behind(a) - behind(c)).forEach((c, i) => {
          c.pace = 1 + clamp((behind(c) - (i + 1) * gap) * 0.045, -0.3, 0.3);
        });
      }
      if (!train) spread = Math.max(0, spread - dt);

      cars.forEach((c) => updateCar(c, dt));
      updateMechs(dt);
      updateSmoke(dt);

      // the crowd hops; harder when more style is on show
      const a = crowd.mesh.instanceMatrix.array, amp = 0.12 + 0.4 * world.hype;
      for (let i = 0; i < crowd.n; i++) a[i * 16 + 13] = crowd.baseY[i] + Math.max(0, Math.sin(time * 7 + crowd.phase[i])) * amp;
      if (crowd.n) crowd.mesh.instanceMatrix.needsUpdate = true;

      for (let i = 0; i < movers.length; i++) movers[i](time, dt);
      if (staticMover) staticMover(time, dt);
    }

    const indicatorList = [];
    function indicators() {
      indicatorList.length = 0;
      cars.forEach((c) => {
        if (c.state !== 'wait' && c.state !== 'repair') return;
        const p = toScreen(c.x, 4.6, c.z);
        indicatorList.push({ id: c.id, x: p.x, y: p.y, repairing: c.state === 'repair', p: c.state === 'repair' ? c.repairT / c.repairDur : 0 });
      });
      return indicatorList;
    }

    /* Where to show a "Needs a car" bubble: over every pit the team has opened that has no car yet. */
    const pitList = [];
    function emptyPits() {
      pitList.length = 0;
      for (let i = state.cars.length; i < state.slots; i++) {
        const p = toScreen(PIT_X + 3, 5.6, tentZ(i));
        pitList.push({ id: 'pit' + i, i, x: p.x, y: p.y });
      }
      return pitList;
    }
    /* Where to show a "Needs a mechanic" bubble: over every pit whose car has its driver but whose pit has no mechanic
       of its own. */
    const mechList = [];
    function pitsNeedingMechanic() {
      mechList.length = 0;
      state.cars.forEach((sc, i) => {
        if (sc.driver == null || G.staffed(state, sc)) return;
        const p = toScreen(PIT_X + 3, 5.6, tentZ(i));
        mechList.push({ id: 'mech' + i, i, x: p.x, y: p.y });
      });
      return mechList;
    }
    /* Where to show a "Needs a driver" bubble: over every car standing empty in its pit. */
    const seatList = [];
    function emptySeats() {
      seatList.length = 0;
      cars.forEach((c) => {
        if (c.sc.driver != null || c.state !== 'parked') return;
        const p = toScreen(c.x, 4.4, c.z);
        seatList.push({ id: c.id, x: p.x, y: p.y });
      });
      return seatList;
    }

    function runningIds() {
      const out = [];
      cars.forEach((c) => { if (c.state === 'run') out.push(c.id); });
      return out;
    }
    function status(id) { const c = cars.get(id); return !c ? 'parked' : c.pit ? (c.state === 'repair' ? 'pitwork' : 'pit') : c.state === 'pitdrive' ? 'merge' : c.state; }
    function addEarnings(id, amount) { const c = cars.get(id); if (c) c.accrued += amount; }
    function pos(id) { const c = cars.get(id); return c ? { x: c.x, z: c.z } : null; }

    resize();
    sync();
    Object.assign(world, { sync, update, render: () => renderer.render(scene, camera), setInsets, toScreen, indicators,
      resetView, viewMoved, setViewLocked, setFrame, showUpgrade, emptySeats, emptyPits, pitsNeedingMechanic, footprint: () => FS, _view: view, _placeView: placeView,
      runningIds, status, addEarnings, pos, renderer, resize, size: () => size, _movers: () => movers, _scene: scene, _cars: cars, _mechs: mechs, _crash: (id) => { const c = cars.get(id); if (c && c.state === 'run') startCrash(c); } });
    return world;
  }

  DT.World = World;
  /* Building blocks shared with the touge mini-game. */
  DT.kit = { Batch, mat, mesh, box, textTexture, disposeGroup, makeCarMesh, animateCar, spinWheels, makeCarrier, makeEscort, headlightBeam, UNIT_BOX, WHITE, THEMES };
})(window);
