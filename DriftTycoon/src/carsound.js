/* Drift Tycoon — car sounds, made in code. Three parts:
   - profile(car): what a car sounds like, from its build. The model sets the engine (cylinders, rev range, tone); the
     Engine part makes it deeper and louder; the Turbo part sets how strong the forced induction is; the body kit can
     change it (a supercharger for the Boosted kit, two turbos for the Twin Turbo kit, straight pipes for the Kaido
     Racer, anti-lag bangs for Time Attack, more intake roar for the scooped kits); Tires and the Angle kit make the
     tyres squeal more. Plain data: no sound is made here.
   - driver(profile): the rev model. From the car's speed and drift angle it works out revs, throttle and boost:
     virtual gears, wheelspin in a slide, a lift of the throttle on a gear change or a change of direction, the rev
     limiter. Lifts give the blow-off and the pops. Plain numbers too.
   - voice(context, out, profile): the synth. The engine is a looped buffer of a few engine cycles, built from one
     pulse per cylinder, played faster as the revs rise, then clipped and shaped; on top come the turbo whistle or
     supercharger whine, the blow-off, pops and bangs, tyre squeal and wind.
   - the venue: every car on the track has a lighter voice of its own, mixed by where it is in the player's view. */
(function (root) {
  'use strict';
  const DT = (root.DT = root.DT || {});
  const clamp = (v, a, b) => Math.max(a, Math.min(b, v)), lerp = (a, b, t) => a + (b - a) * t;

  // each model's engine: cylinders (pulses per engine cycle), idle and redline (rpm), rasp (0 smooth .. 1 harsh),
  // uneven (how lumpy the idle and exhaust note are), three resonances [Hz, dB], the brightest it gets (Hz), and a level
  // set by measurement so the stock cars come out about as loud as each other, the bigger engines a little louder
  const ENGINES = {
    kumo: { name: 'four-cylinder', cyl: 4, idle: 950, redline: 7200, rasp: 0.55, uneven: 0.18, tone: [[300, 5], [900, 4], [2400, 3]], bright: 4200, level: 0.59 },
    hachi: { name: 'high-revving four-cylinder', cyl: 4, idle: 1000, redline: 8000, rasp: 0.7, uneven: 0.12, tone: [[380, 4], [1100, 6], [2900, 5]], bright: 5200, level: 0.715 },
    kaze: { name: 'straight six', cyl: 6, idle: 850, redline: 7400, rasp: 0.4, uneven: 0.07, tone: [[260, 6], [750, 5], [2000, 3]], bright: 4400, sub: 0.8, level: 0.42 },
    rotor: { name: 'rotary', cyl: 4, idle: 1100, redline: 9200, rasp: 0.95, uneven: 0.3, tone: [[420, 4], [1300, 7], [3200, 5]], bright: 6000, level: 0.98 },
    skyward: { name: 'twin-cam six', cyl: 6, idle: 900, redline: 8000, rasp: 0.6, uneven: 0.1, tone: [[300, 5], [1000, 6], [2600, 5]], bright: 5200, sub: 0.8, level: 0.547 },
    shogun: { name: 'V8', cyl: 8, idle: 800, redline: 7000, rasp: 0.5, uneven: 0.35, banks: true, tone: [[160, 8], [520, 5], [1700, 3]], bright: 3800, level: 0.473 },
    raijin: { name: 'high-revving V10', cyl: 10, idle: 1000, redline: 9000, rasp: 0.75, uneven: 0.06, tone: [[450, 3], [1500, 7], [3600, 6]], bright: 6500, sub: 0.9, level: 0.72 },
    kaiju: { name: 'monster V8', cyl: 8, idle: 750, redline: 7600, rasp: 0.65, uneven: 0.4, banks: true, tone: [[130, 9], [440, 6], [1500, 4]], bright: 4200, level: 0.571 },
  };
  const FAINT = 0.12;   // the boost a kit's turbos or supercharger make on a stock Turbo part: there, but quiet

  /* What a car sounds like, from its model, parts and kit. */
  function profile(car) {
    const e = ENGINES[car.model] || ENGINES.kumo, p = car.parts || {}, kit = car.kit || 'stock';
    const eng = p.engine || 0, tur = p.turbo || 0;
    const sup = kit === 'boosted', twin = kit === 'twinturbo';
    const boost = tur > 0 ? tur / 8 : sup || twin ? FAINT : 0;   // 0 = no forced induction to hear
    return {
      model: car.model, engine: e.name, cyl: e.cyl, banks: !!e.banks, idle: e.idle, redline: e.redline, rasp: e.rasp, uneven: e.uneven, bright: e.bright,
      tone: e.tone, sub: e.sub || 0,
      // the Engine part: deeper and louder at each stage
      level: e.level * (1 + 0.03 * eng), drive: 2 + 0.2 * eng + (kit === 'kaido' ? 1.4 : 0), deep: eng,
      straightPipe: kit === 'kaido',
      // forced induction: 'super' (a whine tied to the revs, no blow-off), 'turbo', or none
      induction: boost <= 0 ? null : sup ? 'super' : 'turbo',
      boost, turbos: twin && !sup ? 2 : 1,
      whoosh: kit === 'drift' ? 1.3 : 1,                         // a front-mount intercooler: a bigger turbo whoosh
      spoolUp: twin ? 5 : lerp(4.2, 2.6, clamp(tur / 8, 0, 1)),  // bigger turbos take longer to spool; twins are quick
      blowOff: !sup && boost >= 3 / 8,                           // a proper blow-off from the Race stage
      flutter: !sup && (tur >= 6 || (twin && tur >= 4)),         // the top stages flutter
      // pops on lift-off (0..1), and anti-lag bangs
      pops: clamp((tur >= 7 ? 0.5 : tur >= 5 ? 0.2 : 0) + (kit === 'kaido' ? 0.6 : 0) + (twin ? 0.3 : 0), 0, 1),
      antilag: kit === 'timeattack',
      intake: kit === 'pro' || kit === 'widebody' ? 1.7 : 1,     // bonnet scoops: more intake roar
      tyre: 1 + 0.07 * (p.tires || 0) + 0.05 * (p.angle || 0),   // louder, longer squeal
    };
  }
  /* A profile in a few words, for checks and the README. */
  function describe(P) {
    const ind = !P.induction ? 'no turbo' : P.induction === 'super' ? 'supercharger whine' : (P.turbos === 2 ? 'twin turbos' : 'turbo') + (P.flutter ? ', fluttering blow-off' : P.blowOff ? ', blow-off' : ', faint spool');
    return P.engine + ', ' + ind + (P.pops ? ', pops' : '') + (P.antilag ? ', anti-lag bangs' : '') + (P.straightPipe ? ', straight pipes' : '') + (P.intake > 1 ? ', intake roar' : '');
  }

  /* ---------- The rev model ---------- */
  const GEARS = [0, 9, 15, 21, 27, 34, 60];   // the road speed (m/s) each virtual gear starts at
  function driver(P, rng) {
    const rand = rng || Math.random;
    const s = { rpm: P.idle, thr: 0, spool: 0, gear: 0, lift: 0, feather: 1.5, sign: 0, limT: 0, anti: 0 };
    /* One step. input: { speed, slip, maxSlip, drifting, hold (countdown left, s), count (its full length), done, cruise }.
       Returns { rpm, throttle (0..1, what is heard), spool (0..1), events: [{ type, ... }] }. */
    function step(dt, i) {
      const events = [];
      let thr = 1, target;
      if (i.done) { thr = 0; target = P.idle; }
      else if (i.cruise) { thr = 0.3; target = lerp(P.idle * 1.25, P.redline * 0.42, clamp(i.speed / 12, 0, 1)); }   // trundling along a pit lane on part throttle
      else if (i.hold > 0) {   // on the line: a blip of the throttle with every count
        const seg = (i.count || 2.4) / 3, ph = (seg - (i.hold % seg)) / seg;
        thr = ph < 0.32 ? 1 : 0;
        target = thr ? P.redline * 0.66 : P.idle * 1.2;
      } else {
        let g = 1;
        while (g < GEARS.length - 1 && i.speed >= GEARS[g + 1] + (g >= s.gear ? 0.6 : -0.6)) g++;   // a little slack, so it doesn't hunt between two gears
        if (s.gear && g !== s.gear) s.lift = Math.max(s.lift, g > s.gear ? 0.13 : 0.08);              // a gear change: a quick lift
        s.gear = g;
        const sign = i.drifting ? Math.sign(i.slip) : 0;
        if (sign && s.sign && sign !== s.sign) s.lift = Math.max(s.lift, 0.22);   // flicked the other way: off the throttle for a moment
        if (sign) s.sign = sign;
        if (i.drifting) {   // feathering the throttle in a long slide
          s.feather -= dt;
          if (s.feather <= 0) { s.lift = Math.max(s.lift, 0.1 + rand() * 0.1); s.feather = 1.3 + rand() * 1.8; }
        }
        if (s.lift > 0) { thr = 0; s.lift -= dt; }
        const f = clamp((i.speed - GEARS[g]) / (GEARS[g + 1] - GEARS[g]), 0, 1), base = P.redline * (0.5 + 0.42 * f);
        const spin = i.drifting ? clamp((Math.abs(i.slip) / (i.maxSlip || 0.8)) * 1.15, 0, 1) : 0;   // the wheels spin up in a slide
        target = lerp(base, P.redline, spin);
        if (!thr) target *= 0.78;
      }
      if (s.thr > 0.5 && thr < 0.5 && !(i.hold > 0)) events.push({ type: 'lift', spool: s.spool, rev: s.rpm / P.redline });
      if (s.thr < 0.5 && thr > 0.5) s.anti = 0;
      s.thr = thr;
      s.rpm += (target - s.rpm) * (1 - Math.exp(-(thr ? 9 : 4.5) * dt));
      // the rev limiter chops the throttle
      let heard = thr;
      if (thr && s.rpm > P.redline * 0.972) { s.limT += dt; if ((s.limT * 13) % 1 < 0.42) { heard = 0.12; s.rpm -= P.redline * 0.35 * dt; } } else s.limT = 0;
      // anti-lag: bangs for as long as the throttle is shut at speed
      if (P.antilag && !thr && !i.done && !(i.hold > 0)) { s.anti -= dt; if (s.anti <= 0) { events.push({ type: 'bang' }); s.anti = 0.06 + rand() * 0.07; } }
      const want = thr * clamp((s.rpm / P.redline - 0.3) / 0.5, 0, 1);   // the limiter's chop is too quick to lose boost
      s.spool += (want - s.spool) * (1 - Math.exp(-(want > s.spool ? P.spoolUp : 7) * dt));
      return { rpm: s.rpm, throttle: heard, spool: s.spool, events };
    }
    return { step, state: s };
  }

  /* ---------- The synth ---------- */
  const R0 = 3000, CYCLES = 8;   // the engine buffer holds 8 engine cycles as they sound at 3000 rpm
  // Deeper and meaner than a true-to-revs engine, which came out thin and buzzy: the engine is pitched down, a copy
  // an octave lower growls under it, and its resonances and top end sit lower. The turbo, supercharger and intake
  // are not touched by any of this.
  const PITCH = 0.72, SUB = 0.34, TONE_DOWN = 0.8, BRIGHT = 0.95;
  const bufOf = new WeakMap();
  const engineKey = (P) => [P.cyl, P.rasp, P.uneven, P.banks].join('|');   // (the low layer reuses this buffer)
  function engineBuffer(c, P) {
    let per = bufOf.get(c);
    if (!per) bufOf.set(c, (per = {}));
    const key = engineKey(P);
    if (per[key]) return per[key];
    const sr = c.sampleRate, cyc = Math.round(sr / (R0 / 120)), n = cyc * CYCLES, b = c.createBuffer(1, n, sr), d = b.getChannelData(0);
    const space = cyc / P.cyl, tau = space * (0.55 - 0.3 * P.rasp), period = space * 1.15;   // wide pulses that run into each other: more body, less whine
    let seed = 4242;
    const rnd = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };
    const cylAmp = [];
    for (let k = 0; k < P.cyl; k++) cylAmp.push((k % 2 ? 0.72 : 1) + P.uneven * (rnd() * 2 - 1) + (P.banks && [1, 2, 4, 7].includes(k) ? -0.4 : 0));   // every other pulse is softer (a growl an octave down); a V8's two banks pulse unevenly
    for (let cy = 0; cy < CYCLES; cy++) {
      for (let k = 0; k < P.cyl; k++) {
        const amp = cylAmp[k] * (1 + (0.12 + P.uneven * 0.5) * (rnd() * 2 - 1)), at = Math.round((cy + k / P.cyl) * cyc + (rnd() - 0.5) * space * 0.04 * (1 + P.uneven * 3));
        for (let j = 0, len = Math.floor(tau * 6); j < len; j++) {
          const v = amp * (Math.sin((2 * Math.PI * j) / period) * Math.exp(-j / tau) - P.rasp * 0.8 * Math.exp(-j / (tau * 0.1)));
          d[(at + j + n) % n] += v;
        }
      }
    }
    let mean = 0, peak = 0;
    for (let i = 0; i < n; i++) mean += d[i];
    mean /= n;
    for (let i = 0; i < n; i++) { d[i] -= mean; peak = Math.max(peak, Math.abs(d[i])); }
    for (let i = 0; i < n; i++) d[i] /= peak;
    return (per[key] = b);
  }
  const shaperOf = new WeakMap();
  function clipper(c) {   // lopsided on purpose: a rougher, growlier clip than an even one
    let curve = shaperOf.get(c);
    if (!curve) { curve = new Float32Array(1024); for (let i = 0; i < 1024; i++) { const x = (i / 1023) * 2 - 1; curve[i] = Math.tanh(1.8 * x + 0.3) - Math.tanh(0.3); } shaperOf.set(c, curve); }
    const w = c.createWaveShaper(); w.curve = curve; return w;
  }

  /* A car's voice. set(values, t) moves it; fire(event, t) plays a one-off; stop(t, fade) ends it.
     opt.light: a lighter voice for a car heard from a distance (the venue): the engine, its low copy and one band of
     tyre squeal, with the blow-off and pops as one-offs; no snarl, intake, whistle, whine, hiss or wind. */
  function voice(c, out, P, opt) {
    const light = !!(opt && opt.light);
    const K = DT.audio.kit, gain = (v, to) => { const g = c.createGain(); g.gain.value = v; if (to) g.connect(to); return g; };
    const filter = (type, f, q, to, db) => { const x = c.createBiquadFilter(); x.type = type; x.frequency.value = f; if (q != null) x.Q.value = q; if (db != null) x.gain.value = db; if (to) x.connect(to); return x; };
    const noise = (to) => { const s = c.createBufferSource(); s.buffer = K.noiseBuffer(c); s.loop = true; s.connect(to); s.start(0, Math.random() * 1.5); return s; };
    const main = gain(0, out), stops = [];
    // the engine: buffer -> drive -> clipper -> resonances -> a filter that opens with the throttle -> level
    const eAmp = gain(0, main), eLP = filter('lowpass', 800, 0.7, eAmp);
    let node = eLP;
    P.tone.forEach(([f, db], i) => { node = filter('peaking', f * TONE_DOWN, 1.4, node, db + (i === 0 ? 2 : i === 1 ? 2 : 0)); });
    node = filter('highpass', 32, 0.7, node);   // the lopsided clip leaves a steady offset: take it out
    if (P.deep) node = filter('lowshelf', 180, null, node, P.deep * 0.5);
    const clip = clipper(c); clip.connect(node);
    // the snarl: the engine's upper half clipped hard a second time, for bite without a higher pitch
    let snAmp = null;
    if (!light) { snAmp = gain(0, eAmp); const snBP = filter('bandpass', 1300, 0.6, snAmp), snClip = clipper(c); snClip.connect(snBP); clip.connect(filter('highpass', 500, 0.7, gain(5, snClip))); }
    const drive = gain(P.drive, clip), eng = c.createBufferSource();
    eng.buffer = engineBuffer(c, P); eng.loop = true; eng.playbackRate.value = (P.idle / R0) * PITCH; eng.connect(drive); eng.start(); stops.push(eng);
    // the same engine an octave down, kept to its low end and clipped together with the main one
    const sub = c.createBufferSource(), subLP = filter('lowpass', 320, 0.7, gain(P.sub || SUB * Math.pow(P.cyl / 4, 0.8), drive));   // more cylinders fire higher, so they get more of it
    sub.buffer = eng.buffer; sub.loop = true; sub.playbackRate.value = (P.idle / R0) * PITCH * 0.5; sub.connect(subLP); sub.start(); stops.push(sub);
    // intake roar: noise that follows the revs and the throttle
    let inAmp = null, inBP = null;
    if (!light) { inAmp = gain(0, main); inBP = filter('bandpass', 700, 0.8, inAmp); stops.push(noise(inBP)); }
    // forced induction
    let whistles = [], wAmp = null, whBP = null, whAmp = null, sAmp = null, sOsc = [];
    if (light) { /* heard only as one-offs */ } else if (P.induction === 'turbo') {
      wAmp = gain(0, main);
      for (let i = 0; i < P.turbos; i++) { const o = c.createOscillator(); o.type = 'sine'; o.frequency.value = 1800; o.connect(gain(i ? 0.8 : 1, wAmp)); o.start(); whistles.push(o); stops.push(o); }
      whAmp = gain(0, main); whBP = filter('bandpass', 2500, 5, whAmp); stops.push(noise(whBP));
    } else if (P.induction === 'super') {
      sAmp = gain(0, main);
      [['triangle', 1, 1], ['sine', 2, 0.35], ['sawtooth', 1.005, 0.25]].forEach(([type, mul, lv]) => {
        const o = c.createOscillator(); o.type = type; o.frequency.value = 900 * mul; o.connect(gain(lv, sAmp)); o.start(); sOsc.push([o, mul]); stops.push(o);
      });
    }
    // tyres: a squeal (two narrow bands) and a hiss; and the wind
    const tyAmp = gain(0, main), tyA = filter('bandpass', 1100, 16, tyAmp), tyN = noise(tyA); stops.push(tyN);
    let tyB = null, hsAmp = null, wdAmp = null;
    if (!light) {
      tyB = filter('bandpass', 1650, 12, gain(0.6, tyAmp)); hsAmp = gain(0, main); tyN.connect(tyB); tyN.connect(filter('highpass', 2600, 0.5, hsAmp));
      wdAmp = gain(0, main); stops.push(noise(filter('lowpass', 420, 0.5, wdAmp)));
    }
    let wob = 0, live = true;
    const to = (param, v, t, tau) => { if (v === v && Math.abs(v) < 1e9) param.setTargetAtTime(v, t, tau || 0.03); };   // (a value that is not a number would be an error: skip it)

    /* v: { rpm, throttle, spool, slip (0..1: how sideways), speed (0..1: share of a fast car's top speed) } */
    function set(v, t) {
      if (!live) return;
      const rev = clamp(v.rpm / P.redline, 0, 1.05), thr = v.throttle;
      to(eng.playbackRate, (v.rpm / R0) * PITCH, t, 0.02); to(sub.playbackRate, (v.rpm / R0) * PITCH * 0.5, t, 0.02);
      to(eLP.frequency, lerp(P.straightPipe ? 800 : 480, P.bright * BRIGHT * (P.straightPipe ? 1.25 : 1), thr) * (0.5 + 0.5 * rev), t, 0.02);
      to(drive.gain, P.drive * (0.45 + 0.55 * thr), t, 0.015);
      to(eAmp.gain, 0.3 * P.level * Math.sqrt(2 / P.drive) * (0.3 + 0.7 * thr) * (0.5 + 0.5 * rev), t, 0.015);   // more drive is harsher, not just louder
      if (snAmp) to(snAmp.gain, (0.26 + 0.2 * P.rasp + 0.03 * P.deep + (P.straightPipe ? 0.25 : 0)) * thr * (0.4 + 0.6 * rev), t, 0.02);
      if (inAmp) { to(inBP.frequency, 450 + 1500 * rev, t); to(inAmp.gain, 0.05 * P.intake * thr * rev * rev, t); }
      const sp = v.spool, lv = Math.pow(P.boost, 0.8);
      if (wAmp) {
        const f = 1800 + (4300 + 1400 * P.boost) * Math.pow(sp, 0.7);
        whistles.forEach((o, i) => to(o.frequency, f * (i ? 1.07 : 1), t, 0.04));
        to(wAmp.gain, 0.13 * lv * Math.pow(sp, 1.6), t, 0.04);
        to(whBP.frequency, f * 0.8, t, 0.04);
        to(whAmp.gain, 0.4 * lv * P.whoosh * sp * sp, t, 0.04);
      }
      if (sAmp) {
        const f = 500 + v.rpm * 0.4;
        sOsc.forEach(([o, mul]) => to(o.frequency, f * mul, t, 0.02));
        to(sAmp.gain, 0.2 * lv * (0.35 + 0.65 * thr) * Math.pow(rev, 0.8), t, 0.03);
      }
      wob += (Math.random() - 0.5) * 0.25; wob *= 0.9;
      const sl = clamp(v.slip, 0, 1), spd = clamp(v.speed, 0, 1.2), f = (950 + 500 * spd) * (1 + 0.12 * wob - 0.1 * sl);
      to(tyA.frequency, f, t, 0.05); if (tyB) to(tyB.frequency, f * 1.5, t, 0.05);
      to(tyAmp.gain, 0.9 * P.tyre * Math.pow(sl, 1.3) * Math.min(1, spd * 1.6), t, 0.05 + 0.02 * P.tyre);
      if (hsAmp) to(hsAmp.gain, 0.08 * P.tyre * sl * Math.min(1, spd * 1.6), t, 0.06);
      if (wdAmp) to(wdAmp.gain, 0.12 * spd * spd, t, 0.1);
    }
    /* One-offs. A lift of the throttle: the blow-off (by how much boost there was), and pops. A bang: anti-lag. */
    function fire(ev, t) {
      if (!live) return;
      if (ev.type === 'bang') { pop(t, 0.5, true); return; }
      if (ev.type !== 'lift') return;
      const str = ev.spool * Math.pow(P.boost, 0.8);
      if (P.induction === 'turbo' && ev.spool > 0.25) {
        if (P.flutter) {   // the fluttering "stu-tu-tu" of a big turbo
          let at = 0, gap = 0.042;
          for (let i = 0; i < (light ? 4 : 7); i++) { K.hiss(c, main, t + at, { f: 3200 - i * 180, q: 1.6, dur: 0.03, vol: 0.34 * str * (1 - i * 0.11), a: 0.002 }); at += gap; gap *= 1.13; }   // (a light voice: fewer of everything)
          if (P.turbos === 2 && !light) for (let i = 0, at2 = 0.02; i < 5; i++) { K.hiss(c, main, t + at2, { f: 3800 - i * 200, q: 1.6, dur: 0.028, vol: 0.2 * str, a: 0.002 }); at2 += 0.05 + i * 0.008; }
        } else if (P.blowOff) {   // "pssh"
          K.hiss(c, main, t, { f: 5200, to: 1800, q: 1.1, dur: 0.24 + 0.2 * P.boost, vol: 0.36 * str, a: 0.004 });
          if (P.turbos === 2 && !light) K.hiss(c, main, t + 0.035, { f: 6000, to: 2200, q: 1.1, dur: 0.22, vol: 0.24 * str, a: 0.004 });
        } else if (!light) K.hiss(c, main, t, { f: 3500, to: 1500, q: 1, dur: 0.12, vol: 0.14 * str, a: 0.01 });   // a small sigh
      }
      if (P.pops && ev.rev > 0.55) {
        const count = light ? 1 + (Math.random() < P.pops ? 1 : 0) : Math.round(1 + P.pops * 4 * Math.random() + P.pops);
        for (let i = 0, at = 0.05; i < count; i++) { pop(t + at, 0.25 + 0.3 * P.pops, false); at += 0.045 + Math.random() * 0.09; }
      }
    }
    function pop(t, vol, bang) {
      K.hiss(c, main, t, { filter: 'lowpass', f: bang ? 2600 : 1800, to: 400, dur: bang ? 0.06 : 0.04, vol, a: 0.001 });
      if (light) return;
      K.tone(c, main, t, { f: 150, to: 60, dur: 0.05, vol: vol * 0.7, a: 0.001 });
      if (bang || P.straightPipe) K.hiss(c, main, t, { filter: 'highpass', f: 2200, dur: 0.012, vol: vol * 0.5, a: 0.001 });
    }
    function level(v, t, tau) { if (live) main.gain.setTargetAtTime(v, t, tau || 0.05); }
    function stop(t, fade) {
      if (!live) return;
      live = false;
      main.gain.cancelScheduledValues(t); main.gain.setTargetAtTime(0, t, (fade || 0.1) / 3);
      stops.forEach((s) => { try { s.stop(t + (fade || 0.1) + 0.1); } catch (e) { /* not started */ } });
      if (root.setTimeout) root.setTimeout(() => { try { main.disconnect(); } catch (e) { /* gone */ } }, ((fade || 0.1) + 0.3) * 1000);
    }
    return { set, fire, level, stop, profile: P };
  }

  /* ---------- Drift mode: the car you are driving ---------- */
  let cur = null;   // { v (voice), d (driver), P, done }
  function start(car) {
    stop();
    cur = { car: { model: car.model, parts: Object.assign({}, car.parts), kit: car.kit }, v: null, d: null, P: null, faded: false };
    cur.P = profile(cur.car); cur.d = driver(cur.P);
  }
  /* Every frame of a run. top: a fast car's top speed, m/s. */
  function update(dt, run, top) {
    if (!cur) return;
    const A = DT.audio, c = A.context(), s = A.settings();
    if (!c || c.state !== 'running' || s.mute || s.sfx <= 0) { if (cur.v) { cur.v.stop(c ? c.currentTime : 0, 0.05); cur.v = null; } return; }   // nothing to hear: nothing is played
    const t = c.currentTime;
    if (!cur.v) { cur.v = voice(c, A.nodes().cars, cur.P); cur.v.level(1, t, 0.08); }
    const o = cur.d.step(dt, { speed: run.speed, slip: run.slip, maxSlip: run.setup.maxSlip, drifting: run.drifting, hold: run.hold, count: DT.data.TOUGE.COUNTDOWN, done: run.done });
    const moving = !(run.hold > 0) && !run.done;
    cur.v.set({ rpm: o.rpm, throttle: o.throttle, spool: o.spool, slip: moving ? clamp((Math.abs(run.slip) - 0.08) / (run.setup.maxSlip - 0.08), 0, 1) : 0, speed: moving ? run.speed / (top || 30) : 0 }, t);
    o.events.forEach((ev) => cur.v.fire(ev, t + 0.005));
    if (run.done && !cur.faded) { cur.faded = true; cur.v.level(0, t + 0.5, 0.5); }   // the run is over: the engine dies away
  }
  function stop() {
    if (cur && cur.v) { const c = DT.audio.context(); cur.v.stop(c ? c.currentTime : 0, 0.15); }
    cur = null;
  }


  /* ---------- The venue: every car on the track, heard from where the player is looking ----------
     Each car with a driver has a light voice of its own (so a Kumo, a Hachi and a Kaze sound like three cars), its
     revs worked out from what it is doing on the track. How loud, how far left or right and how muffled each one is
     comes from where it is in the view and how far the view is zoomed in. Cars are heard only when the player zooms
     in on them: at the normal view and zoomed out there is no car sound at all, only the music. */
  const VENUE = {
    from: 1.15,       // the zoom where cars start to be heard (1 is the normal view): nothing at or below it
    full: 1.8,        // the zoom where they are heard in full
    level: 1.1,       // one car in the middle of the view at that zoom: about as loud as your own car in Drift mode (the voice is lighter)
    max: 1.3,         // however close
    idle: 0.4,        // a car standing in the pits, against one at work
    voices: 2,        // at most this many cars have a voice at once (the loudest): two light voices are the audio work of your own car in Drift mode
    keep: 1.4,        // a car that has a voice keeps it until another is this much louder, so voices don't swap back and forth
    quiet: 0.02,      // quieter than this: no voice
    top: 22,          // m/s: a venue car's speed at its fastest, for the tyres
  };
  /* How much of the venue's cars is heard at a zoom: 0 (nothing) to 1. */
  function venueHeard(zoom) { const k = clamp(((zoom || 1) - VENUE.from) / (VENUE.full - VENUE.from), 0, 1); return k * k * (3 - 2 * k); }
  /* What the rev model is told for a venue car. v: { state, speed (m/s), slip (radians, signed by the way it is
     turning), maxSlip }. States: run; pitdrive, merge and queue (trundling in the pit lane or waiting to join);
     spin (a crash); wait and repair (standing in the pits). */
  function venueInput(v) {
    if (v.state === 'run') return { speed: v.speed, slip: v.slip, maxSlip: v.maxSlip, drifting: Math.abs(v.slip) > 0.1 };
    if (v.state === 'pitdrive' || v.state === 'merge' || v.state === 'queue') return { cruise: true, speed: v.speed };
    return { done: true, speed: 0 };
  }
  /* How one car is heard: { gain, pan (-1 left .. 1 right), cutoff (Hz: lower is more muffled) }.
     v: { state, sx, sy }: where it is in the view, -1..1 across and up the screen (beyond that: off screen).
     o: { zoom (1 = the normal view), n (cars making a sound) }. A parked car (no driver) is silent, and so is every
     car until the view is zoomed in. */
  function venueMix(v, o) {
    if (v.state === 'parked') return { gain: 0, pan: 0, cutoff: 700 };
    const z = clamp((o && o.zoom) || 1, 0.3, 4), d = Math.hypot(v.sx, v.sy * 0.8), heard = venueHeard(z);
    const near = 1 / (1 + Math.pow(d / 0.75, 2));                       // 1 in the middle of the view, about 0.36 at its edge, fading out beyond it
    const idle = v.state === 'wait' || v.state === 'repair';
    const each = 1 / Math.pow(Math.max(1, (o && o.n) || 1), 0.3);       // more cars: each a little quieter, all of them together still louder
    const g = VENUE.level * near * heard * Math.sqrt(Math.max(1, z / VENUE.full)) * each * (idle ? VENUE.idle : 1);   // a little more again past the full zoom
    return { gain: Math.min(g, VENUE.max), pan: clamp(v.sx * 0.75, -0.85, 0.85), cutoff: lerp(700, 7000, clamp(near * z / 1.6, 0, 1)) };
  }
  /* Which cars have a voice: the loudest few, loudest first. have: the ids (a Set) that have one already. */
  function venuePick(list, o, have) {
    const zoom = o && o.zoom, c = [];
    for (const v of list) {
      const g = venueMix(v, { zoom, n: 1 }).gain * (have && have.has(v.id) ? VENUE.keep : 1);
      if (g > VENUE.quiet) c.push([g, v.id]);
    }
    return c.sort((a, b) => b[0] - a[0]).slice(0, VENUE.voices).map((x) => x[1]);
  }
  /* A mechanic's air wrench: a short rattle. */
  function wrench(c, out, t, rand) {
    const K = DT.audio.kit, n = 6 + Math.floor((rand || Math.random)() * 6), gap = 0.036;
    for (let i = 0; i < n; i++) K.hiss(c, out, t + i * gap, { f: 2500 + (i % 2) * 600, q: 3, dur: 0.02, vol: 0.5, a: 0.001 });
    K.tone(c, out, t, { type: 'sawtooth', f: 250, to: 340, dur: n * gap, vol: 0.1, a: 0.01 });
  }
  const sigOf = (car) => [car.model, car.kit, car.parts.engine, car.parts.turbo, car.parts.tires, car.parts.angle].join('|');
  /* The venue's mixer on a context, playing into dest. update(dt, list, o, t): one frame, at the context's time t.
     list: [{ id, car, state, speed, slip, maxSlip, sx, sy }] (world.soundCars()); o: { zoom }. stop(t): every voice
     dies away. Every car's revs are followed (that is only arithmetic); only the few picked by venuePick have a
     voice, which is what costs. */
  function venueMixer(c, dest, rand) {
    const rnd = rand || Math.random, cars = new Map(), have = new Set();
    const bus = c.createGain(); bus.connect(dest);
    function drop(e, t) {
      const { v, g, lp, pan } = e;
      e.v = e.g = e.lp = e.pan = null;
      v.stop(t, 0.25);
      if (root.setTimeout) root.setTimeout(() => { try { g.disconnect(); lp.disconnect(); if (pan) pan.disconnect(); } catch (err) { /* gone */ } }, 700);
    }
    function update(dt, list, o, t) {
      have.clear(); cars.forEach((e, id) => { if (e.v) have.add(id); });
      const pick = venuePick(list, o, have), seen = new Set();
      let made = false;
      for (const v of list) {
        if (v.state === 'parked') continue;
        seen.add(v.id);
        let e = cars.get(v.id);
        const sig = sigOf(v.car);
        if (e && e.sig !== sig) { if (e.v) drop(e, t); e = null; }   // its build changed: a new voice
        if (!e) { const P = profile(v.car); e = { sig, P, d: driver(P, rnd), v: null, g: null, lp: null, pan: null, wr: 0.4 }; cars.set(v.id, e); }
        const out = e.d.step(dt, venueInput(v));
        if (!pick.includes(v.id)) { if (e.v) drop(e, t); continue; }
        if (!e.v) {
          if (made && !o.all) continue;   // one new voice a frame
          made = true;
          const g = c.createGain(), flt = c.createBiquadFilter(), pan = c.createStereoPanner ? c.createStereoPanner() : null;
          g.gain.value = 0; flt.type = 'lowpass'; flt.frequency.value = 2000;
          g.connect(flt); if (pan) { flt.connect(pan); pan.connect(bus); } else flt.connect(bus);
          e.g = g; e.lp = flt; e.pan = pan; e.v = voice(c, g, e.P, { light: true });
          e.v.level(1, t, 0.05);
        }
        const mix = venueMix(v, { zoom: o.zoom, n: pick.length });
        e.g.gain.setTargetAtTime(mix.gain, t, 0.12); e.lp.frequency.setTargetAtTime(mix.cutoff, t, 0.15);
        if (e.pan) e.pan.pan.setTargetAtTime(mix.pan, t, 0.1);
        const run = v.state === 'run';
        const slide = run ? clamp((Math.abs(v.slip) - 0.08) / (v.maxSlip - 0.08), 0, 1) : v.state === 'spin' ? 1 : 0;
        e.v.set({ rpm: out.rpm, throttle: out.throttle, spool: out.spool, slip: slide, speed: v.speed / VENUE.top }, t);
        if (mix.gain > 0.03) out.events.forEach((ev) => e.v.fire(ev, t + 0.005));   // too quiet to hear: not played
        if (v.state === 'repair') { e.wr -= dt; if (e.wr <= 0) { if (mix.gain > 0.01) wrench(c, e.g, t + 0.01, rnd); e.wr = 1.1 + rnd() * 1.7; } }   // a mechanic at work on it
        else e.wr = 0.25 + rnd() * 0.4;
      }
      cars.forEach((e, id) => { if (!seen.has(id)) { if (e.v) drop(e, t); cars.delete(id); } });
    }
    function stop(t) { cars.forEach((e) => { if (e.v) drop(e, t); }); cars.clear(); }
    function size() { let n = 0; cars.forEach((e) => { if (e.v) n++; }); return n; }
    return { update, stop, size, following: () => cars.size };
  }
  let ven = null, venueOff = false, warmed = null;   // ven { ctx, m }: the live mixer; warmed { ctx, sigs }: the builds whose engine sound is ready
  function venueStop() { if (ven && ven.m.following()) ven.m.stop(ven.ctx.currentTime); }
  /* Every frame the venue runs. o: { on (the venue is what the player is looking at), zoom }.
     Sound must never stop the game: if anything in here fails, the venue's car sound is off until the page is
     loaded again, and the game carries on. */
  function venueUpdate(dt, list, o) {
    if (venueOff) return;
    try {
      const A = DT.audio, c = A.context(), s = A.settings();
      const can = o.on && c && c.state === 'running' && !s.mute && s.sfx > 0;
      if (!can || venueHeard(o.zoom) <= 0) {   // nothing to hear (not zoomed in, muted...): nothing is played
        venueStop();
        if (can) {   // meanwhile get each car's engine sound ready, one a frame, so zooming in has nothing to build
          if (!warmed || warmed.ctx !== c) warmed = { ctx: c, sigs: new Set() };
          for (const v of list) {
            const sig = sigOf(v.car);
            if (v.state === 'parked' || warmed.sigs.has(sig)) continue;
            warmed.sigs.add(sig); engineBuffer(c, profile(v.car));
            break;
          }
        }
        return;
      }
      if (!ven || ven.ctx !== c) ven = { ctx: c, m: venueMixer(c, A.nodes().cars) };
      ven.m.update(dt, list, o, c.currentTime);
    } catch (err) {
      venueOff = true;
      if (root.console) root.console.error('Venue car sound turned off after an error:', err);
      try { if (ven) ven.m.stop(ven.ctx.currentTime); } catch (e2) { /* nothing more to do */ }
    }
  }
  /* Render the venue offline from recorded frames, for checks. frames: [{ dt, list }] (copies of world.soundCars()).
     Resolves to { peak, rms, left, right (rms each side), data: [left, right] }. */
  function venueRender(frames, o) {
    const OC = root.OfflineAudioContext || root.webkitOfflineAudioContext, sr = 44100;
    let secs = 0.3; frames.forEach((f) => { secs += f.dt; });
    const c = new OC(2, Math.floor(sr * secs), sr);
    let seed = 11;
    const m = venueMixer(c, c.destination, () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; });
    let t = 0;
    frames.forEach((f) => { m.update(f.dt, f.list, Object.assign({ all: true }, o), t); t += f.dt; });
    return c.startRendering().then((buf) => {
      const L = buf.getChannelData(0), R = buf.getChannelData(1), from = Math.min(L.length - 1, Math.floor(sr * 0.5));   // past the fade-in
      let peak = 0, sl = 0, sr2 = 0;
      for (let i = from; i < L.length; i++) { peak = Math.max(peak, Math.abs(L[i]), Math.abs(R[i])); sl += L[i] * L[i]; sr2 += R[i] * R[i]; }
      const n = L.length - from, left = Math.sqrt(sl / n), right = Math.sqrt(sr2 / n);
      return { peak, rms: Math.sqrt((left * left + right * right) / 2), left, right, data: [L, R] };
    });
  }

  /* Render a car's voice offline through a short scripted drive, for checks: an idle and countdown blips, a pull
     through the gears, a long slide one way, a flick the other way, then off the throttle.
     Resolves to { peak, rms, data, log: [{ t, rpm, throttle, spool }], events }. */
  function render(car, seconds, tweak) {
    const OC = root.OfflineAudioContext || root.webkitOfflineAudioContext, sr = 44100, secs = seconds || 14;
    const c = new OC(1, Math.floor(sr * secs), sr), P = Object.assign(profile(car), tweak || {});
    let seed = 7;
    const d = driver(P, () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; }), v = voice(c, c.destination, P), log = [], events = [];
    v.level(1, 0, 0.01);
    for (let i = 0, dt = 1 / 60; i * dt < secs; i++) {
      const t = i * dt, r = t - 2.4;
      const inp = { hold: Math.max(0, 2.4 - t), count: 2.4, done: t > secs - 1.2, maxSlip: 0.9,
        speed: r < 0 ? 0 : Math.min(27, 8 + r * 4.5) * (r > 5 && r < 9.5 ? 0.82 : 1),
        slip: r > 5 && r < 7.2 ? 0.75 : r >= 7.2 && r < 9.5 ? -0.8 : 0, drifting: r > 5 && r < 9.5 };
      const o = d.step(dt, inp);
      v.set({ rpm: o.rpm, throttle: o.throttle, spool: o.spool, slip: inp.drifting ? Math.abs(inp.slip) / 0.9 : 0, speed: inp.hold > 0 || inp.done ? 0 : inp.speed / 30 }, t);
      o.events.forEach((ev) => { v.fire(ev, t + 0.005); events.push(Object.assign({ t: +t.toFixed(2) }, ev)); });
      if (i % 6 === 0) log.push({ t: +t.toFixed(2), rpm: Math.round(o.rpm), throttle: +o.throttle.toFixed(2), spool: +o.spool.toFixed(2) });
    }
    return c.startRendering().then((buf) => {
      const data = buf.getChannelData(0);
      let peak = 0, sum = 0;
      for (let i = 0; i < data.length; i++) { const a = Math.abs(data[i]); if (a > peak) peak = a; sum += a * a; }
      return { peak, rms: Math.sqrt(sum / data.length), data, log, events };
    });
  }

  DT.carSound = { ENGINES, profile, describe, driver, voice, start, update, stop, render, VENUE, venueHeard, venueInput, venueMix, venuePick, venueMixer, venueUpdate, venueStop, venueRender, wrench, venueVoices: () => (ven ? ven.m.size() : 0) };
})(typeof window !== 'undefined' ? window : globalThis);
