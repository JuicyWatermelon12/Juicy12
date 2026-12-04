/* Drift Tycoon — sound. Everything is made in the browser with the Web Audio API: there are no audio files.
   The graph: game sounds and car sounds -> the Sounds slider; music -> the Music slider; both -> mute -> a limiter -> out.
   Browsers only allow sound after a tap, so the audio context starts on the first one, and it sleeps while the
   page is in the background. Every sound is a function of (context, output, start time, options), so the same code
   plays live and renders offline for checks (DT.audio.render). */
(function (root) {
  'use strict';
  const DT = (root.DT = root.DT || {});

  // the game's key is F minor: the jingles use its pentatonic so they sit on top of the music
  const N = { F2: 87.31, F3: 174.61, Ab3: 207.65, Bb3: 233.08, C4: 261.63, Eb4: 311.13, F4: 349.23, Ab4: 415.3, Bb4: 466.16,
    C5: 523.25, Eb5: 622.25, F5: 698.46, Ab5: 830.61, Bb5: 932.33, C6: 1046.5, Eb6: 1244.51, F6: 1396.91, Ab6: 1661.22, C7: 2093 };

  /* ---------- Building blocks ---------- */
  const noiseOf = new WeakMap();
  function noiseBuffer(c) {
    let b = noiseOf.get(c);
    if (!b) {
      b = c.createBuffer(1, Math.floor(c.sampleRate * 2), c.sampleRate);
      const d = b.getChannelData(0);
      let s = 22222;   // a fixed seed: the same hiss every time, also in offline renders
      for (let i = 0; i < d.length; i++) { s = (s * 16807) % 2147483647; d[i] = s / 1073741823.5 - 1; }
      noiseOf.set(c, b);
    }
    return b;
  }
  /* A gain that rises to `vol` in `a` seconds, then dies away over `d`. */
  function envelope(c, out, t, vol, a, d) {
    const g = c.createGain();
    g.gain.setValueAtTime(0.0001, t);
    g.gain.linearRampToValueAtTime(vol, t + a);
    g.gain.exponentialRampToValueAtTime(0.0001, t + a + d);
    g.connect(out);
    return g;
  }
  /* The game's sounds are written high and played lower: while one is being made, `pitch` is DEEP and every note
     in it comes out that much lower (an octave, so the jingles stay in the music's key); its hisses come down half
     as far. A part marked `low` is deep already and stays where it is. The music and the cars use the same
     building blocks outside a game sound, where `pitch` is 1. */
  const DEEP = 0.5;
  const KEEP = { crash: true, hit: true };   // impacts: deep already
  let pitch = 1;
  function deep(name, c, out, t, o) {
    pitch = KEEP[name] ? 1 : DEEP;
    try { SOUNDS[name](c, out, t, o); } finally { pitch = 1; }
  }
  /* A lowered note that lands under BODY Hz gets a few overtones, so a phone's small speaker (which plays little
     down there) still has something to play; the ear hears the low note all the same. */
  const BODY = 330, warmOf = new WeakMap();
  function warm(c) {
    let w = warmOf.get(c);
    if (!w) { w = c.createPeriodicWave(new Float32Array(6), new Float32Array([0, 1, 0.4, 0.22, 0.08, 0.05])); warmOf.set(c, w); }
    return w;
  }
  /* One note: { type, f, to (glide to this pitch), dur, vol, a (attack), low }. */
  function tone(c, out, t, o) {
    const a = o.a == null ? 0.004 : o.a, osc = c.createOscillator(), k = o.low ? 1 : pitch;
    if (k < 1 && o.f * k < BODY) osc.setPeriodicWave(warm(c)); else osc.type = o.type || 'sine';
    osc.frequency.setValueAtTime(o.f * k, t);
    if (o.to) osc.frequency.exponentialRampToValueAtTime(o.to * k, t + a + o.dur);
    osc.connect(envelope(c, out, t, o.vol, a, o.dur));
    osc.start(t); osc.stop(t + a + o.dur + 0.03);
  }
  /* A burst of filtered noise: { filter ('bandpass'), f, to, q, dur, vol, a, low }. */
  function hiss(c, out, t, o) {
    const a = o.a == null ? 0.003 : o.a, src = c.createBufferSource(), flt = c.createBiquadFilter(), k = o.low ? 1 : Math.sqrt(pitch);
    src.buffer = noiseBuffer(c); src.loop = true;
    flt.type = o.filter || 'bandpass';
    flt.frequency.setValueAtTime(o.f * k, t);
    if (o.to) flt.frequency.exponentialRampToValueAtTime(o.to * k, t + a + o.dur);
    flt.Q.value = o.q == null ? 1 : o.q;
    src.connect(flt); flt.connect(envelope(c, out, t, o.vol, a, o.dur));
    src.start(t, (t * 0.37) % 1.5); src.stop(t + a + o.dur + 0.03);
  }
  const chord = (c, out, t, notes, o) => notes.forEach((f) => tone(c, out, t, Object.assign({}, o, { f })));
  const run = (c, out, t, notes, gap, o) => notes.forEach((f, i) => tone(c, out, t + i * gap, Object.assign({}, o, { f })));
  const thump = (c, out, t, vol) => tone(c, out, t, { f: 140, to: 42, dur: 0.26, vol, low: true });
  const shimmer = (c, out, t, dur, vol) => hiss(c, out, t, { filter: 'highpass', f: 6500, dur, vol, a: 0.02 });

  /* ---------- The game's sounds ---------- */
  const coins = (c, out, t, n) => { for (let i = 0; i < n; i++) { const f = 1568 * Math.pow(1.06, i * 2); tone(c, out, t + i * 0.055, { f, dur: 0.13, vol: 0.12 }); tone(c, out, t + i * 0.055, { f: f * 1.5, dur: 0.08, vol: 0.04 }); } };
  const ratchet = (c, out, t, n) => { for (let i = 0; i < n; i++) hiss(c, out, t + i * 0.038, { f: 2200 + i * 350, q: 6, dur: 0.022, vol: 0.2 }); };
  const SOUNDS = {
    // buttons and panels
    tap: (c, out, t) => { tone(c, out, t, { f: 1100, to: 700, dur: 0.05, vol: 0.11 }); hiss(c, out, t, { filter: 'highpass', f: 4000, dur: 0.015, vol: 0.04 }); },
    close: (c, out, t) => tone(c, out, t, { f: 620, to: 380, dur: 0.06, vol: 0.1 }),
    deny: (c, out, t) => { for (const k of [0, 0.11]) tone(c, out, t + k, { type: 'square', f: 220, to: 165, dur: 0.08, vol: 0.07, low: true }); },
    warn: (c, out, t) => run(c, out, t, [N.Eb5, N.C5], 0.12, { type: 'triangle', dur: 0.16, vol: 0.13 }),
    // buying
    buy: (c, out, t) => { tone(c, out, t, { type: 'triangle', f: N.C5, dur: 0.09, vol: 0.2 }); tone(c, out, t + 0.07, { type: 'triangle', f: N.F5, dur: 0.17, vol: 0.22 }); tone(c, out, t + 0.07, { f: N.C7, dur: 0.24, vol: 0.06 }); },
    part: (c, out, t) => { ratchet(c, out, t, 5); tone(c, out, t + 0.2, { type: 'triangle', f: N.Ab5, dur: 0.15, vol: 0.14 }); tone(c, out, t + 0.2, { f: N.Ab6 * 1.5, dur: 0.2, vol: 0.04 }); },
    bigbuy: (c, out, t) => {
      thump(c, out, t, 0.45);
      run(c, out, t, [N.F4, N.Ab4, N.C5, N.F5], 0.07, { type: 'triangle', dur: 0.3, vol: 0.15 });
      chord(c, out, t + 0.3, [N.F5, N.Ab5, N.C6], { type: 'triangle', dur: 0.7, vol: 0.11 });
      shimmer(c, out, t + 0.3, 0.6, 0.045);
    },
    paint: (c, out, t) => { for (const k of [0, 0.05, 0.1]) tone(c, out, t + k, { f: 2400, dur: 0.018, vol: 0.07 }); hiss(c, out, t + 0.16, { f: 5200, q: 0.8, dur: 0.42, vol: 0.14, a: 0.05 }); },
    fit: (c, out, t) => { tone(c, out, t, { f: 220, to: 140, dur: 0.06, vol: 0.2, low: true }); hiss(c, out, t, { f: 1500, dur: 0.03, vol: 0.09 }); },
    whoosh: (c, out, t) => hiss(c, out, t, { f: 300, to: 3200, q: 1.2, dur: 0.3, vol: 0.2, a: 0.22 }),
    // cash and bubbles
    coin: (c, out, t, o) => coins(c, out, t, o.n || 4),
    collect: (c, out, t) => { coins(c, out, t, 7); chord(c, out, t + 0.36, [N.F5, N.C6], { type: 'triangle', dur: 0.5, vol: 0.12 }); },
    bubble: (c, out, t) => tone(c, out, t, { f: 520, to: 1040, dur: 0.11, vol: 0.06 }),
    boost: (c, out, t) => {
      tone(c, out, t, { type: 'triangle', f: 220, to: 880, dur: 0.34, vol: 0.13, a: 0.02 });
      hiss(c, out, t, { f: 800, to: 5000, dur: 0.34, vol: 0.07, a: 0.05 });
      chord(c, out, t + 0.33, [N.F5, N.C6, N.F6], { type: 'triangle', dur: 0.55, vol: 0.1 });
    },
    // the team
    levelup: (c, out, t) => { run(c, out, t, [N.F5, N.Ab5, N.C6, N.F6], 0.075, { type: 'triangle', dur: 0.18, vol: 0.16 }); shimmer(c, out, t + 0.22, 0.3, 0.035); },
    tryout: (c, out, t) => {   // a drum roll into a cymbal
      let at = 0;
      for (let i = 0; i < 14; i++) { hiss(c, out, t + at, { f: 900, q: 1, dur: 0.035, vol: 0.16 + i * 0.016 }); at += 0.07 - i * 0.003; }
      hiss(c, out, t + at, { filter: 'highpass', f: 5000, dur: 0.7, vol: 0.13 });
      thump(c, out, t + at, 0.22);
    },
    // a driver signed: the rarer, the bigger (tier 0 common .. 3 legendary)
    sign: (c, out, t, o) => {
      const tier = Math.max(0, Math.min(3, o.tier || 0)), notes = [N.F4, N.C5, N.F5, N.Ab5, N.C6, N.F6].slice(0, 2 + tier * 1.34 | 0), end = notes.length * 0.08;
      run(c, out, t, notes, 0.08, { type: 'triangle', dur: 0.2, vol: 0.15 });
      chord(c, out, t + end, tier > 1 ? [N.F5, N.Ab5, N.C6, N.F6] : [N.F5, N.C6], { type: 'triangle', dur: 0.5 + tier * 0.3, vol: 0.1 });
      if (tier > 0) shimmer(c, out, t + end, 0.4 + tier * 0.3, 0.03 + tier * 0.012);
      if (tier > 1) thump(c, out, t + end, 0.4);
      if (tier > 2) run(c, out, t + end + 0.12, [N.C6, N.Eb6, N.F6, N.Ab6, N.C7], 0.06, { dur: 0.25, vol: 0.07 });
    },
    release: (c, out, t) => run(c, out, t, [N.C5, N.Ab4, N.F4], 0.11, { type: 'triangle', dur: 0.18, vol: 0.13 }),
    swap: (c, out, t) => run(c, out, t, [N.Ab5, N.C6], 0.09, { type: 'triangle', dur: 0.13, vol: 0.1 }),
    // the venue
    crash: (c, out, t) => {
      hiss(c, out, t, { filter: 'lowpass', f: 3500, to: 250, dur: 0.4, vol: 0.42 });
      tone(c, out, t, { f: 110, to: 38, dur: 0.3, vol: 0.45 });
      hiss(c, out, t + 0.03, { filter: 'highpass', f: 5000, dur: 0.12, vol: 0.1 });
      for (const k of [0.18, 0.27]) hiss(c, out, t + k, { f: 1800, q: 3, dur: 0.03, vol: 0.1 });
    },
    venuemax: (c, out, t) => {   // every upgrade bought: a fanfare
      const st = { type: 'triangle', dur: 0.2, vol: 0.12 };
      chord(c, out, t, [N.F4, N.Ab4, N.C5], st); chord(c, out, t + 0.18, [N.F4, N.Ab4, N.C5], st);
      chord(c, out, t + 0.36, [N.Ab4, N.C5, N.Eb5], st); chord(c, out, t + 0.54, [N.Bb4, N.Eb5, N.F5], st);
      chord(c, out, t + 0.74, [N.F5, N.Ab5, N.C6, N.F6], { type: 'triangle', dur: 1.2, vol: 0.11 });
      for (const k of [0, 0.36, 0.74]) thump(c, out, t + k, 0.26);
      shimmer(c, out, t + 0.74, 1.1, 0.05);
    },
    // Drift mode
    count: (c, out, t) => tone(c, out, t, { type: 'triangle', f: N.C5, dur: 0.13, vol: 0.2 }),
    go: (c, out, t) => chord(c, out, t, [N.C6, N.F6], { type: 'triangle', dur: 0.42, vol: 0.15 }),
    km: (c, out, t) => run(c, out, t, [N.C6, N.F6], 0.1, { type: 'triangle', dur: 0.24, vol: 0.14 }),
    mult: (c, out, t, o) => { const f = 660 * Math.pow(2, Math.min(12, o.n || 2) / 6); tone(c, out, t, { f, dur: 0.09, vol: 0.13 }); tone(c, out, t, { f: f * 2, dur: 0.06, vol: 0.05 }); },
    hit: (c, out, t) => {
      hiss(c, out, t, { filter: 'lowpass', f: 2500, to: 200, dur: 0.25, vol: 0.45 });
      hiss(c, out, t, { f: 900, q: 0.8, dur: 0.2, vol: 0.4 });   // the crunch small speakers can play
      tone(c, out, t, { f: 130, to: 40, dur: 0.22, vol: 0.36 });
      hiss(c, out, t, { f: 2800, q: 8, dur: 0.18, vol: 0.14 });
    },
    result: (c, out, t) => { coins(c, out, t, 6); chord(c, out, t + 0.32, [N.F5, N.C6], { type: 'triangle', dur: 0.5, vol: 0.11 }); },
    rank: (c, out, t) => {   // a new street cred rank
      run(c, out, t, [N.F4, N.Ab4, N.C5, N.F5, N.Ab5, N.C6, N.F6], 0.055, { type: 'triangle', dur: 0.2, vol: 0.14 });
      chord(c, out, t + 0.4, [N.F5, N.Ab5, N.C6, N.F6], { type: 'triangle', dur: 0.9, vol: 0.1 });
      thump(c, out, t + 0.4, 0.4); shimmer(c, out, t + 0.4, 0.8, 0.05);
    },
  };
  const GAP = { levelup: 0.25, crash: 0.15, bubble: 0.3, mult: 0.05 };   // the least time between two plays of a sound, s (default 0.03)

  /* ---------- The live context ---------- */
  let ctx = null, state = null, nodes = null, awake = false;
  const lastPlay = {};
  const settings = () => (state && DT.game ? DT.game.audioSettings(state) : { mute: false, music: 0.6, sfx: 0.8 });
  const curve = (v) => v * v;   // slider to gain: quieter steps near the bottom

  function ensure() {
    if (ctx) return ctx;
    const AC = root.AudioContext || root.webkitAudioContext;
    if (!AC) return null;
    try { ctx = new AC({ latencyHint: 'interactive' }); } catch (e) { return null; }
    const limiter = ctx.createDynamicsCompressor();
    limiter.threshold.value = -8; limiter.knee.value = 6; limiter.ratio.value = 12; limiter.attack.value = 0.003; limiter.release.value = 0.15;
    limiter.connect(ctx.destination);
    const master = ctx.createGain(), sounds = ctx.createGain(), music = ctx.createGain(), ui = ctx.createGain(), cars = ctx.createGain();
    master.connect(limiter); sounds.connect(master); music.connect(master); ui.connect(sounds); cars.connect(sounds);
    ui.gain.value = 1.6;   // the jingles are written quiet, so they have room to stack
    nodes = { master, sounds, music, ui, cars };
    apply(true);
    return ctx;
  }
  /* Set the volumes from the saved settings. */
  function apply(now) {
    if (!ctx) return;
    const s = settings(), t = ctx.currentTime, set = (p, v) => { if (now) p.setValueAtTime(v, t); else p.setTargetAtTime(v, t, 0.03); };
    set(nodes.master.gain, s.mute ? 0 : 1);
    set(nodes.sounds.gain, curve(s.sfx));
    set(nodes.music.gain, curve(s.music));
  }
  /* Browsers start sound only from a tap or a key: every one wakes the context (it can fall asleep again on phones). */
  function wake() {
    if (!ensure() || root.document.hidden) return;
    if (ctx.state !== 'running') ctx.resume().catch(() => {});
    awake = true;
  }
  ['pointerdown', 'touchend', 'keydown'].forEach((ev) => root.document.addEventListener(ev, wake, { capture: true, passive: true }));
  root.document.addEventListener('visibilitychange', () => {
    if (!ctx) return;
    if (root.document.hidden) ctx.suspend().catch(() => {});
    else if (awake) ctx.resume().catch(() => {});
  });

  /* Play a game sound by name. opts: { vol (0..1, default 1), delay (s), ... what the sound itself takes }. */
  function play(name, opts) {
    const fn = SOUNDS[name], o = opts || {};
    if (!fn || !ctx || ctx.state !== 'running' || settings().mute) return false;
    const now = ctx.currentTime;
    if (now - (lastPlay[name] || -9) < (GAP[name] || 0.03)) return false;
    lastPlay[name] = now;
    let out = nodes.ui;
    if (o.vol != null && o.vol !== 1) { out = ctx.createGain(); out.gain.value = o.vol; out.connect(nodes.ui); }
    deep(name, ctx, out, now + 0.008 + (o.delay || 0), o);
    return true;
  }

  /* Render a sound offline and measure it: for checks, not for the game. Resolves to { peak, rms, length (s), data }. */
  function render(name, opts, seconds) {
    const OC = root.OfflineAudioContext || root.webkitOfflineAudioContext, sr = 44100;
    const c = new OC(1, Math.floor(sr * (seconds || 2.5)), sr);
    deep(name, c, c.destination, 0.01, opts || {});
    return c.startRendering().then((buf) => {
      const d = buf.getChannelData(0);
      let peak = 0, sum = 0, last = 0;
      for (let i = 0; i < d.length; i++) { const v = Math.abs(d[i]); if (v > peak) peak = v; sum += v * v; if (v > 0.002) last = i; }
      return { peak, rms: Math.sqrt(sum / Math.max(1, last)), length: last / sr, data: d };
    });
  }

  DT.audio = {
    attach: (s) => { state = s; apply(true); },
    apply, play, render, wake, settings, DEEP,
    kit: { envelope, tone, hiss, noiseBuffer },   // the building blocks, shared with the music
    names: () => Object.keys(SOUNDS),
    context: () => ctx,
    nodes: () => nodes,
    running: () => !!ctx && ctx.state === 'running',
  };
})(window);
