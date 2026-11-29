/* Drift Tycoon — the Garage view: one pit's garage in 3D, with that pit's car (and its driver), seen from a camera
   the player turns round it. It draws with the venue's renderer while the Garage tab is open; the venue keeps
   running underneath, it just isn't drawn. Everything shown is a copy: the real car stays out on the track. */
(function (root) {
  'use strict';
  const DT = root.DT, THREE = root.THREE, D = DT.data, G = DT.game, K = DT.kit;
  const V3 = THREE.Vector3;
  const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
  const CAR_SCALE = 1.5;   // the same toy scale the venue draws its cars at
  const ROOM = { hx: 9, hz: 7, h: 6.2 };   // half length (x, door to back wall), half width (z), height

  function Garage(world, state, hooks) {
    hooks = hooks || {};
    const renderer = world.renderer, canvas = renderer.domElement;
    const scene = new THREE.Scene();
    scene.background = new THREE.Color(0x1c2230);
    const camera = new THREE.PerspectiveCamera(38, 1, 0.3, 200);
    scene.add(new THREE.HemisphereLight(0xffffff, 0x4a5163, 0.62));   // a little under full brightness, so light walls keep their colour
    const key = new THREE.DirectionalLight(0xfff1d8, 0.5);
    key.position.set(-8, 14, 6);
    scene.add(key);
    const lamp = new THREE.PointLight(0xfff6e0, 0.45, 30);
    lamp.position.set(0, ROOM.h - 0.6, 0);
    scene.add(lamp);

    let open = false, pit = 0, kind = 'car', carMesh = null, carSig = '', driverG = null, driverSig = '', roomSig = '';
    const room = new THREE.Group();
    scene.add(room);
    const show = new THREE.Group();   // the car and its driver
    scene.add(show);

    /* ----- The room: the walls only draw from inside, so the one between the camera and the car disappears ----- */
    function buildRoom(themeId, n, locked) {
      K.disposeGroup(room);
      const th = K.THEMES[themeId] || {}, wall = (th.garage || [])[0] || 0xeef1f6, trim = (th.garage || [])[1] || 0x2a3142;
      const shell = new THREE.Mesh(new THREE.BoxGeometry(ROOM.hx * 2, ROOM.h, ROOM.hz * 2), new THREE.MeshLambertMaterial({ color: wall, side: THREE.BackSide }));
      shell.position.y = ROOM.h / 2;
      room.add(shell);
      // a dark shop floor, tinted a little with the venue's colour, so an underglow shows on it (on a light floor the
      // glow, which adds its colour to what is under it, had nothing left to add to)
      const floorCol = new THREE.Color(0x2c313e).lerp(new THREE.Color(trim), 0.12).getHex();
      const floor = K.mesh(new THREE.PlaneGeometry(ROOM.hx * 2, ROOM.hz * 2), K.mat(floorCol), 0, 0.01, 0, room);
      floor.rotation.x = -Math.PI / 2;
      // what stands along each wall is one batch, tagged with its wall, so it can be hidden when that wall is between the
      // camera and the car (the wall itself already is: it only draws from inside)
      const side = {};
      ['left', 'right', 'back', 'door', 'top', 'floor'].forEach((k) => (side[k] = new K.Batch()));
      side.floor.add(ROOM.hx * 2 - 4, 0.02, 0.18, 0xffcf33, 0, 0.03, -3.4).add(ROOM.hx * 2 - 4, 0.02, 0.18, 0xffcf33, 0, 0.03, 3.4);   // the bay's lines
      side.door.add(0.4, 0.4, ROOM.hz * 2 - 0.2, trim, -ROOM.hx + 0.2, ROOM.h - 0.2, 0);                                            // the door's lintel, in the venue's colour
      side.left.add(ROOM.hx * 2, 0.5, 0.15, trim, 0, 2.2, -ROOM.hz + 0.1);                                                           // a stripe round the walls
      side.right.add(ROOM.hx * 2, 0.5, 0.15, trim, 0, 2.2, ROOM.hz - 0.1);
      side.back.add(0.15, 0.5, ROOM.hz * 2, trim, ROOM.hx - 0.1, 2.2, 0);
      // the tool chest and tire stacks at the back, a workbench on the left
      side.back.add(1.2, 1.6, 2.2, 0xe5484d, ROOM.hx - 1, 0.8, -ROOM.hz + 2).add(1.25, 0.08, 2.25, 0x8d99ad, ROOM.hx - 1, 1.62, -ROOM.hz + 2);
      for (let k = 0; k < 4; k++) side.back.add(1.3, 0.55, 1.3, 0x15181f, ROOM.hx - 1.2, 0.3 + k * 0.58, ROOM.hz - 1.3).add(1.3, 0.55, 1.3, 0x15181f, ROOM.hx - 2.8, 0.3 + (k % 3) * 0.58, ROOM.hz - 1.3);
      side.left.add(3.4, 0.15, 1.2, 0x8a5a3c, 2, 1.1, -ROOM.hz + 0.8).add(0.12, 1.05, 1, 0x5a6478, 0.5, 0.55, -ROOM.hz + 0.8).add(0.12, 1.05, 1, 0x5a6478, 3.5, 0.55, -ROOM.hz + 0.8);
      side.left.add(0.5, 0.4, 0.5, 0x2f8fff, 1.5, 1.38, -ROOM.hz + 0.8).add(0.8, 0.25, 0.4, 0xffcf33, 2.6, 1.3, -ROOM.hz + 0.8);
      for (let k = -1; k <= 1; k++) side.top.add(3, 0.12, 0.5, 0xfff6e0, k * 5, ROOM.h - 0.08, 0);   // ceiling light panels
      if (locked) side.floor.add(0.2, ROOM.h - 0.4, ROOM.hz * 2 - 0.4, 0x8d99ad, -ROOM.hx + 0.3, (ROOM.h - 0.4) / 2, 0);   // the shutter, down (always shown)
      walls = {};
      Object.keys(side).forEach((k) => { const m = side[k].build(room); if (m) walls[k] = m; });
      const sign = K.mesh(new THREE.PlaneGeometry(4.4, 1.1), new THREE.MeshBasicMaterial({ map: K.textTexture('PIT ' + (n + 1), '#2a3142', '#ffffff', 256, 64, 44) }),
        ROOM.hx - 0.08, 4.2, 0, room);
      sign.rotation.y = -Math.PI / 2;
      walls.sign = sign;
    }
    let walls = {};
    /* Hide what stands along a wall the camera is behind, so nothing comes between the camera and the car. */
    function clearView() {
      const c = camera.position, out = { left: c.z < -ROOM.hz, right: c.z > ROOM.hz, back: c.x > ROOM.hx, door: c.x < -ROOM.hx, top: c.y > ROOM.h };
      Object.keys(walls).forEach((k) => { if (k !== 'floor') walls[k].visible = !out[k === 'sign' ? 'back' : k]; });
    }

    /* A figure in the driver's helmet colour, standing beside the car. */
    function makeDriver(d) {
      const g = new THREE.Group();
      K.box(0.5, 0.5, 0.36, 0x2a3142, 0, 0.25, 0, g);
      K.box(0.64, 0.72, 0.44, 0x2a3142, 0, 0.86, 0, g, true);
      K.box(0.66, 0.2, 0.46, d.helmet, 0, 1.0, 0, g);
      K.mesh(new THREE.SphereGeometry(0.32, 10, 8), K.mat(d.helmet), 0, 1.5, 0, g);
      K.box(0.36, 0.14, 0.05, 0x15181f, 0, 1.52, 0.3, g);   // the visor
      g.scale.setScalar(CAR_SCALE * 1.15);
      return g;
    }

    /* ----- What the current page shows: a car (and driver), an empty bay, or a locked pit ----- */
    function pages() {
      const list = state.cars.map((c, i) => ({ kind: 'car', i }));
      if (state.cars.length < state.slots) list.push({ kind: 'empty', i: state.cars.length });
      else if (state.slots < G.maxPits(state)) list.push({ kind: 'locked', i: state.slots });
      return list;
    }
    function current() { const ps = pages(); return ps[clamp(pit, 0, ps.length - 1)]; }
    function sync() {
      const p = current(), car = p.kind === 'car' ? (hooks.pitCar ? hooks.pitCar(p.i) : state.cars[p.i]) : null, theme = G.place(state).id;   // pit 1 can show any of your cars
      kind = p.kind;
      const rs = theme + '|' + p.i + '|' + p.kind;
      if (rs !== roomSig) { roomSig = rs; buildRoom(theme, p.i, p.kind === 'locked'); }
      const view = car && hooks.carLook ? hooks.carLook(car) : car;   // the look shown (a preview can stand in for the real one)
      const cs = view ? [view.model, view.paint, view.color, view.rims, view.kit, view.glow].join('|') : '';
      if (cs !== carSig) {
        carSig = cs;
        if (carMesh) { show.remove(carMesh.g); K.disposeGroup(carMesh.g); carMesh = null; }
        if (view) {
          carMesh = K.makeCarMesh(view);
          carMesh.g.scale.setScalar(CAR_SCALE);
          carMesh.g.rotation.y = Math.PI;   // parked nose out, towards the door
          show.add(carMesh.g);
        }
      }
      const d = car ? G.driverOf(state, car) : null, ds = d ? d.id + '|' + d.helmet : '';
      if (ds !== driverSig) {
        driverSig = ds;
        if (driverG) { show.remove(driverG); K.disposeGroup(driverG); driverG = null; }
        if (d) { driverG = makeDriver(d); driverG.position.set(-1.4, 0, 3.9); driverG.rotation.y = -0.9; show.add(driverG); }
      }
    }

    /* ----- The camera: drag to turn round the car, a little tilt, pinch to zoom; it turns slowly by itself when idle ----- */
    const ORB = { yaw: -2.45, pitch: 0.3, dist: 16 }, DEF = Object.assign({}, ORB);
    const LIM = { pitch: [0.08, 0.72], dist: [9, 22] };
    let idle = 0;
    const target = new V3(0, 1.1, 0);
    function placeCamera() {
      const cp = Math.cos(ORB.pitch);
      camera.position.set(target.x + Math.cos(ORB.yaw) * cp * ORB.dist, target.y + Math.sin(ORB.pitch) * ORB.dist, target.z + Math.sin(ORB.yaw) * cp * ORB.dist);
      camera.lookAt(target);
    }
    let touched = false;   // the player turned or zoomed the camera (the slow idle turn doesn't count)
    const moved = () => touched;
    function resetView() { Object.assign(ORB, DEF); idle = 0; touched = false; }

    const pts = new Map();
    let pinch0 = 0;
    const local = (e) => ({ x: e.clientX, y: e.clientY });
    canvas.addEventListener('pointerdown', (e) => {
      if (!open || pts.size >= 2) return;
      pts.set(e.pointerId, local(e));
      if (pts.size === 2) { const [a, b] = [...pts.values()]; pinch0 = Math.hypot(a.x - b.x, a.y - b.y); }
      idle = 0;
    });
    canvas.addEventListener('pointermove', (e) => {
      if (!open || !pts.has(e.pointerId)) return;
      const was = pts.get(e.pointerId), now = local(e);
      pts.set(e.pointerId, now);
      idle = 0; touched = true;
      if (pts.size === 2) {
        const [a, b] = [...pts.values()], d = Math.hypot(a.x - b.x, a.y - b.y);
        if (pinch0 > 0) ORB.dist = clamp(ORB.dist * pinch0 / d, LIM.dist[0], LIM.dist[1]);
        pinch0 = d;
        return;
      }
      ORB.yaw += (now.x - was.x) * 0.009;
      ORB.pitch = clamp(ORB.pitch + (now.y - was.y) * 0.005, LIM.pitch[0], LIM.pitch[1]);
    });
    const lift = (e) => { pts.delete(e.pointerId); pinch0 = 0; };
    canvas.addEventListener('pointerup', lift);
    canvas.addEventListener('pointercancel', lift);
    canvas.addEventListener('wheel', (e) => {
      if (!open) return;
      e.preventDefault();
      ORB.dist = clamp(ORB.dist * Math.exp(e.deltaY * 0.0012), LIM.dist[0], LIM.dist[1]);
      idle = 0; touched = true;
    }, { passive: false });

    /* ----- Frame: fit the view in the strip the panels leave free ----- */
    let time = 0;
    function frame(dt, insetTop, insetBottom) {
      if (!open) return;
      time += dt;
      world.resize();
      sync();
      if (carMesh && carMesh.anim.length) K.animateCar(carMesh, time);
      idle += dt;
      if (idle > 4 && !pts.size) ORB.yaw += dt * 0.18;   // a slow showroom turn
      const sz = world.size(), uh = Math.max(120, sz.h - insetTop - insetBottom);
      camera.aspect = sz.w / uh;
      camera.setViewOffset(sz.w, uh, 0, -insetTop, sz.w, sz.h);   // the car sits in the middle of the free strip
      camera.updateProjectionMatrix();
      placeCamera();
      clearView();
      renderer.render(scene, camera);
    }

    function setOpen(on) {
      open = !!on;
      if (!open) { pts.clear(); return; }
      roomSig = ''; carSig = ''; driverSig = '';
      resetView();
    }
    function setPit(i) {
      const n = pages().length;
      pit = ((i % n) + n) % n;
      resetView();
      return pit;
    }
    return { frame, setOpen, setPit, pit: () => pit, pages, current, resetView, moved, active: () => open, _scene: scene, _orb: ORB };
  }

  DT.Garage = Garage;
})(window);
