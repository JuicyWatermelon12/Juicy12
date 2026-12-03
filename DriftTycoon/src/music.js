/* Drift Tycoon — the music, made in code (no audio files), in F minor.
   Two tracks that share their chords and melodies, so switching between them is smooth:
   - 'house': phonk house for the venue and the menus. A steady four-on-the-floor kick at 126 BPM, a bouncing 808
     bass, filtered chord stabs, plucks and a dark synth lead. Calm: gentle breakdowns, no big drop.
   - 'drift': the harder drift phonk beat for Drift mode. 146 BPM in half time: a broken kick with a sliding,
     distorted 808 under it, a clap on the 3, rolling hats and a loud lead, with breakdowns, build-ups and drops.
     A build-up plays under the countdown and the drop lands on GO. Extra layers come in with the multiplier.
   A track is a function of the step number (16 steps a bar), so it plays live from a small look-ahead scheduler and
   renders offline for checks (DT.music.render). Sections rotate chord progressions, bass lines and melodies on
   different cycle lengths, so it is several minutes before anything repeats exactly. */
(function (root) {
  'use strict';
  const DT = root.DT, A = DT.audio, K = A.kit;
  const hz = (m) => 440 * Math.pow(2, (m - 69) / 12);
  const rnd = (n) => { const x = Math.sin(n * 127.1 + 311.7) * 43758.5453; return x - Math.floor(x); };   // the same "random" every time

  /* ---------- The notes ---------- */
  // chords: the 808's root, and three tones for stabs, pads and plucks (the "C" has no third: it stays dark)
  const CH = {
    Fm: { root: 41, tones: [65, 68, 72] }, Db: { root: 37, tones: [65, 68, 73] }, Ab: { root: 44, tones: [63, 68, 72] }, Eb: { root: 39, tones: [63, 67, 70] },
    Bbm: { root: 46, tones: [65, 70, 73] }, C: { root: 36, tones: [67, 70, 72] }, Gb: { root: 42, tones: [66, 70, 73] },
  };
  const PROGS = ['Fm Fm Db Db Ab Ab Eb Eb', 'Fm Fm Fm Fm Db Db C C', 'Fm Fm Fm Fm Fm Fm Db Eb', 'Fm Ab Bbm Db Fm Ab Bbm C', 'Fm Eb Db C Fm Eb Db C',
    'Fm Fm Gb Fm Fm Fm Gb Eb'].map((s) => s.split(' ').map((n) => CH[n]));
  // lead melodies, two bars each: [step, note, length in steps]
  const HOOKS = [
    [[[0, 77, 2], [3, 77, 1], [4, 75, 2], [7, 72, 1], [8, 72, 2], [10, 68, 2], [12, 70, 2], [14, 72, 2]], [[0, 77, 2], [3, 77, 1], [4, 75, 2], [7, 72, 1], [8, 73, 3], [11, 72, 1], [12, 68, 4]]],
    [[[0, 65, 3], [3, 66, 3], [6, 65, 2], [8, 68, 3], [11, 66, 3], [14, 65, 2]], [[0, 72, 3], [3, 73, 3], [6, 72, 2], [8, 68, 3], [11, 66, 3], [14, 65, 2]]],
    [[[0, 65, 2], [2, 68, 2], [4, 72, 2], [6, 75, 2], [8, 77, 4], [12, 75, 2], [14, 72, 2]], [[0, 73, 4], [4, 72, 2], [6, 68, 2], [8, 70, 4], [12, 72, 4]]],
    [[[0, 72, 1], [1, 72, 1], [3, 72, 1], [4, 75, 2], [6, 72, 2], [8, 70, 1], [9, 70, 1], [11, 70, 1], [12, 68, 2], [14, 65, 2]], [[0, 72, 1], [1, 72, 1], [3, 72, 1], [4, 77, 2], [6, 75, 2], [8, 72, 4], [12, 75, 4]]],
    [[[0, 77, 6], [6, 75, 2], [8, 72, 8]], [[0, 73, 6], [6, 72, 2], [8, 68, 4], [12, 70, 4]]],
    [[[0, 65, 2], [2, 77, 2], [4, 65, 2], [6, 75, 2], [8, 65, 2], [10, 72, 2], [12, 73, 2], [14, 72, 2]], [[0, 65, 2], [2, 77, 2], [4, 65, 2], [6, 75, 2], [8, 68, 3], [11, 70, 3], [14, 72, 2]]],
    [[[0, 77, 3], [3, 75, 3], [6, 73, 2], [8, 72, 3], [11, 70, 3], [14, 68, 2]], [[0, 66, 4], [4, 65, 4], [8, 72, 2], [10, 68, 2], [12, 66, 2], [14, 65, 2]]],
  ];
  // pluck arpeggios over the bar's chord: [step, tone] (tones 3 to 5 are an octave up)
  const ARPS = [
    [[0, 0], [3, 1], [6, 2], [8, 3], [11, 2], [14, 1]],
    [[0, 3], [2, 2], [3, 1], [5, 2], [6, 0], [8, 3], [10, 2], [11, 1], [13, 2], [14, 4]],
    [[2, 2], [6, 1], [10, 2], [14, 3]],
  ];
  const STABS = [[3, 6, 11, 14], [0, 3, 10]];   // steps the chord stabs land on
  // house bass lines: [step, semitones above the root, length, slide in from (semitones above the root)]
  const BASS_H = [
    [[2, 0, 2], [6, 0, 2], [10, 0, 2], [14, 12, 2, 0]],
    [[2, 0, 1], [3, 0, 2], [6, 12, 2, 0], [10, 0, 1], [11, 0, 2], [14, 7, 2, 0]],
    [[0, 0, 2], [3, 0, 2], [6, 0, 2], [8, 12, 2], [11, 10, 2, 12], [14, 0, 2]],
  ];
  // drift kick patterns, two bars each; the 808 plays with every kick: [step, semitones above the root, slide in from]
  const KICKS = [
    [[[0, 0], [6, 0], [10, 0]], [[0, 0], [3, 0], [6, 12, 0], [10, 0], [14, 7, 0]]],
    [[[0, 0], [3, 0], [10, 0], [14, 0]], [[0, 0], [6, 0], [7, 0], [10, 12, 0], [13, 10, 12]]],
    [[[0, 0], [7, 0], [10, 0], [11, 0]], [[0, 0], [2, 0], [6, 0], [10, 7, 0], [14, 12, 7]]],
  ];
  const HOUSE_FORM = ['A', 'B', 'A2', 'break', 'B2', 'C'], HOUSE_PROGS = [0, 1, 2, 3, 4];
  const DRIFT_FORM = [['drop', 8, 0], ['drop2', 8, 0], ['break', 4, 0], ['build', 4, 0], ['drop', 8, 1], ['drop2', 8, 1], ['break', 4, 1], ['build', 4, 1]];
  const DRIFT_PROGS = [5, 1, 4], DRIFT_HOOKS = [0, 1, 3, 5, 6];
  const TRACKS = { house: { bpm: 126, level: 0.8 }, drift: { bpm: 146, level: 0.85 } };

  /* ---------- The rig: the mixer one track plays through ---------- */
  const impulseOf = new WeakMap();
  function impulse(c) {   // a short room, made from decaying noise
    let b = impulseOf.get(c);
    if (!b) {
      const n = Math.floor(c.sampleRate * 1.3);
      b = c.createBuffer(2, n, c.sampleRate);
      for (let ch = 0; ch < 2; ch++) {
        const d = b.getChannelData(ch);
        let s = 9001 + ch * 77, low = 0;
        for (let i = 0; i < n; i++) { s = (s * 16807) % 2147483647; const w = s / 1073741823.5 - 1; low += (w - low) * 0.35; d[i] = low * Math.pow(1 - i / n, 2.6); }
      }
      impulseOf.set(c, b);
    }
    return b;
  }
  function shaper(c, k) {   // soft clipping: turns a sine into something small speakers can play
    const w = c.createWaveShaper(), n = 1024, curve = new Float32Array(n);
    for (let i = 0; i < n; i++) { const x = (i / (n - 1)) * 2 - 1; curve[i] = Math.tanh(k * x) / Math.tanh(k); }
    w.curve = curve;
    return w;
  }
  function buildRig(c, out, style) {
    const drift = style === 'drift', dt = 60 / TRACKS[style].bpm / 4;
    const g = (v, to) => { const n = c.createGain(); n.gain.value = v; if (to) n.connect(to); return n; };
    const level = g(0, out);
    const tone = c.createBiquadFilter(); tone.type = 'lowpass'; tone.frequency.value = 18000; tone.Q.value = 0.5; tone.connect(level);
    const glue = c.createDynamicsCompressor();
    glue.threshold.value = -16; glue.knee.value = 8; glue.ratio.value = 3.5; glue.attack.value = 0.006; glue.release.value = 0.14;
    glue.connect(tone);
    const sum = g(1, glue), drums = g(1, sum), pump = g(1, sum), mel = g(1, sum), extra = g(0, sum), chords = g(1, pump);
    const kickOut = g(0.5, drums), kickIn = g(drift ? 2.4 : 1.5); { const sh = shaper(c, 1.6); kickIn.connect(sh); sh.connect(kickOut); }
    const bassOut = g(drift ? 0.2 : 0.12, pump), bassLP = c.createBiquadFilter(), bass = g(drift ? 4 : 2.8);
    bassLP.type = 'lowpass'; bassLP.frequency.value = drift ? 2800 : 1900; bassLP.connect(bassOut);
    { const sh = shaper(c, 2.2); bass.connect(sh); sh.connect(bassLP); }
    // echo (three steps long) and a short room, for the melodies and claps
    const echo = g(0.3), delay = c.createDelay(1), back = g(0.36), dLP = c.createBiquadFilter();
    delay.delayTime.value = dt * 3; dLP.type = 'lowpass'; dLP.frequency.value = 3200;
    echo.connect(delay); delay.connect(dLP); dLP.connect(back); back.connect(delay); dLP.connect(sum);
    const room = g(0.22), hp = c.createBiquadFilter(), conv = c.createConvolver();
    hp.type = 'highpass'; hp.frequency.value = 350; conv.buffer = impulse(c);
    room.connect(hp); hp.connect(conv); conv.connect(g(0.55, sum));
    mel.connect(echo); mel.connect(room); extra.connect(echo);
    return { c, style, drift, dt, level, tone, drums, pump, mel, extra, chords, kickIn, bass, echo, room, step: 0, t0: 0, offset: 0 };
  }

  /* ---------- Instruments ---------- */
  function pan(R, node, x, to) {
    if (!R.c.createStereoPanner || !x) { node.connect(to); return; }
    const p = R.c.createStereoPanner(); p.pan.value = x; node.connect(p); p.connect(to);
  }
  function kick(R, t, vol) {
    const c = R.c, o = c.createOscillator(), g = c.createGain(), len = R.drift ? 0.34 : 0.26;
    o.frequency.setValueAtTime(R.drift ? 190 : 165, t);
    o.frequency.exponentialRampToValueAtTime(52, t + 0.07);
    o.frequency.exponentialRampToValueAtTime(40, t + len);
    g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(vol, t + 0.002);
    g.gain.setValueAtTime(vol, t + 0.05); g.gain.exponentialRampToValueAtTime(0.0001, t + len);
    o.connect(g); g.connect(R.kickIn); o.start(t); o.stop(t + len + 0.03);
    K.tone(c, R.drums, t, { type: 'triangle', f: 330, to: 110, dur: 0.05, vol: vol * 0.5, a: 0.001 });   // the knock small speakers play
    K.hiss(c, R.drums, t, { filter: 'highpass', f: 2500, dur: 0.014, vol: vol * 0.3, a: 0.001 });
    const p = R.pump.gain, rel = R.drift ? 0.09 : 0.24;   // everything on the pump bus ducks under the kick
    p.setValueAtTime(R.drift ? 0.55 : 0.3, t); p.linearRampToValueAtTime(1, t + rel);
  }
  /* The 808: a sine driven into the clipper, sliding in from `from` when given. */
  function bass808(R, t, m, dur, vol, from) {
    const c = R.c, o = c.createOscillator(), o2 = c.createOscillator(), g = c.createGain(), g2 = c.createGain(), f = hz(m);
    [o, o2].forEach((x, i) => {
      const k = i + 1;
      if (from != null) { x.frequency.setValueAtTime(hz(from) * k, t); x.frequency.exponentialRampToValueAtTime(f * k, t + 0.09); } else x.frequency.setValueAtTime(f * k, t);
    });
    o2.type = 'triangle'; g2.gain.value = 0.45;
    g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(vol, t + 0.006);
    g.gain.exponentialRampToValueAtTime(vol * 0.55, t + dur * 0.8); g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
    o.connect(g); o2.connect(g2); g2.connect(g); g.connect(R.bass);
    o.start(t); o2.start(t); o.stop(t + dur + 0.02); o2.stop(t + dur + 0.02);
  }
  function clap(R, t, vol) {
    for (const k of [0, 0.011, 0.022]) K.hiss(R.c, R.drums, t + k, { f: 1500, q: 0.9, dur: 0.012, vol: vol * 0.8, a: 0.001 });
    K.hiss(R.c, R.drums, t + 0.03, { f: 1400, q: 0.7, dur: 0.16, vol, a: 0.001 });
    K.hiss(R.c, R.room, t + 0.03, { f: 1400, q: 0.7, dur: 0.1, vol: vol * 0.5, a: 0.001 });
  }
  function snare(R, t, vol) {
    K.hiss(R.c, R.drums, t, { filter: 'highpass', f: 1800, dur: 0.13, vol, a: 0.001 });
    K.tone(R.c, R.drums, t, { type: 'triangle', f: 210, to: 150, dur: 0.08, vol: vol * 0.7, a: 0.001 });
  }
  function hat(R, t, vol, open, to) {
    const c = R.c, src = c.createBufferSource(), flt = c.createBiquadFilter(), dur = open ? 0.2 : 0.035;
    src.buffer = K.noiseBuffer(c); src.loop = true; flt.type = 'highpass'; flt.frequency.value = open ? 6000 : 7000;
    src.connect(flt); flt.connect(K.envelope(c, to || R.drums, t, vol * 1.3, 0.001, dur));
    src.start(t, (t * 0.61) % 1.5); src.stop(t + dur + 0.03);
  }
  /* A voice of two detuned saws and a square through a filter that closes after the attack. */
  function synth(R, to, t, m, dur, vol, o) {
    const c = R.c, flt = c.createBiquadFilter(), g = c.createGain(), f = hz(m), cut = o.cut || 2400, pluck = !!o.pluck;
    flt.type = 'lowpass'; flt.Q.value = o.q || 2.5;
    flt.frequency.setValueAtTime(cut * (pluck ? 2 : 2.2), t);
    flt.frequency.exponentialRampToValueAtTime(pluck ? Math.max(450, cut * 0.4) : cut, t + (pluck ? 0.22 : 0.15));
    g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(vol, t + (o.a || 0.008));
    if (pluck) g.gain.exponentialRampToValueAtTime(0.0001, t + Math.max(0.28, dur));
    else { g.gain.setValueAtTime(vol, t + Math.max(0.02, dur - 0.02)); g.gain.exponentialRampToValueAtTime(0.0001, t + dur + (o.rel || 0.07)); }
    const end = t + Math.max(0.3, dur) + (o.rel || 0.07) + 0.03;
    [['sawtooth', -9, 0.5], ['sawtooth', 9, 0.5], ['square', 0, o.sq == null ? 0.3 : o.sq]].forEach(([type, det, lv]) => {
      if (!lv) return;
      const x = c.createOscillator(), xg = c.createGain();
      x.type = type; x.detune.value = det; xg.gain.value = lv;
      if (o.from != null && o.from !== m) { x.frequency.setValueAtTime(hz(o.from), t); x.frequency.exponentialRampToValueAtTime(f, t + 0.045); } else x.frequency.setValueAtTime(f, t);
      x.connect(xg); xg.connect(flt); x.start(t); x.stop(end);
    });
    flt.connect(g); pan(R, g, o.pan || 0, to);
  }
  const stab = (R, t, ch, vol, cut) => ch.tones.forEach((m) => synth(R, R.chords, t, m, 0.2, vol, { pluck: true, cut: cut || 2600, sq: 0, q: 2 }));
  function pad(R, t, ch, dur, vol) {
    ch.tones.concat(ch.tones[0] - 12).forEach((m) => synth(R, R.chords, t, m, dur, vol, { cut: 1100, sq: 0, q: 0.8, a: Math.min(0.5, dur * 0.3), rel: 0.5 }));
    ch.tones.forEach((m) => synth(R, R.room, t, m, dur, vol * 0.5, { cut: 900, sq: 0, q: 0.8, a: 0.5, rel: 0.5 }));
  }
  /* A rising sweep of noise and a tone, for build-ups. */
  function riser(R, t, dur, vol) {
    const c = R.c, src = c.createBufferSource(), flt = c.createBiquadFilter(), g = c.createGain(), o = c.createOscillator(), og = c.createGain();
    src.buffer = K.noiseBuffer(c); src.loop = true; flt.type = 'bandpass'; flt.Q.value = 1.5;
    flt.frequency.setValueAtTime(300, t); flt.frequency.exponentialRampToValueAtTime(9000, t + dur);
    g.gain.setValueAtTime(0.0001, t); g.gain.linearRampToValueAtTime(vol, t + dur); g.gain.linearRampToValueAtTime(0.0001, t + dur + 0.03);
    o.frequency.setValueAtTime(150, t); o.frequency.exponentialRampToValueAtTime(1400, t + dur); og.gain.value = 0.25;
    src.connect(flt); flt.connect(g); o.connect(og); og.connect(g); g.connect(R.drums); g.connect(R.room);
    src.start(t); o.start(t); src.stop(t + dur + 0.05); o.stop(t + dur + 0.05);
  }
  function impact(R, t, vol) {   // the cymbal and boom that open a section
    K.hiss(R.c, R.drums, t, { filter: 'highpass', f: 4500, dur: 1.3, vol: vol * 0.45, a: 0.002 });
    K.hiss(R.c, R.room, t, { filter: 'highpass', f: 3000, dur: 0.5, vol: vol * 0.3, a: 0.002 });
    if (vol > 0.2) K.tone(R.c, R.drums, t, { f: 75, to: 36, dur: 0.7, vol: vol * 0.9, a: 0.002 });
  }
  /* A hook's notes for this step, each sliding in from the note before it. */
  function hookAt(hook, b, s, play) {
    const bar = hook[b % 2];
    for (let i = 0; i < bar.length; i++) {
      if (bar[i][0] !== s) continue;
      const prev = i > 0 ? bar[i - 1] : hook[(b + 1) % 2][hook[(b + 1) % 2].length - 1];
      play(bar[i][1], bar[i][2], prev[1]);
    }
  }
  const arpNote = (ch, i) => ch.tones[i % 3] + 12 * Math.floor(i / 3);

  /* ---------- The house track ---------- */
  function houseStep(R, n, t) {
    const dt = R.dt, bar = Math.floor(n / 16), s = n % 16;
    const intro = bar < 8, sec = intro ? -1 : Math.floor((bar - 8) / 8), kind = intro ? 'intro' : HOUSE_FORM[sec % HOUSE_FORM.length], b = intro ? bar : (bar - 8) % 8, k = sec + 1;
    const ch = PROGS[HOUSE_PROGS[k % HOUSE_PROGS.length]][b];
    const brk = kind === 'break', lastBar = b === 7;
    const on = {
      kick: !brk, clap: intro ? b >= 4 : kind === 'C' ? b >= 4 : !brk, hats: intro ? b >= 2 : brk ? b >= 4 : true,
      bass: intro ? b >= 4 : !brk, stabs: intro || kind === 'A' || kind === 'B' || kind === 'B2', pluck: kind === 'A' || kind === 'A2' || kind === 'C' || brk,
      lead: kind === 'B' || kind === 'A2' || kind === 'B2', pad: brk,
    };
    if (s === 0 && b === 0 && !intro) impact(R, t, sec > 0 && HOUSE_FORM[(sec - 1) % HOUSE_FORM.length] === 'break' ? 0.5 : 0.25);
    if (on.kick && (s % 4 === 0 || (lastBar && s === 14 && !intro))) kick(R, t, s === 14 ? 0.6 : 0.9);
    if (on.clap && (s === 4 || s === 12 || (lastBar && s === 15))) clap(R, t, s === 15 ? 0.3 : 0.5);
    if (on.hats) {
      if (s % 4 === 2 && !brk) hat(R, t, 0.3, true);
      else hat(R, t, s % 2 ? 0.1 + rnd(n) * 0.07 : 0.08, false);
    }
    if (on.bass) BASS_H[k % BASS_H.length].forEach((p) => { if (p[0] === s) bass808(R, t, ch.root + p[1], p[2] * dt - 0.01, 0.8, p[3] == null ? null : ch.root + p[3]); });
    if (on.stabs && STABS[k % STABS.length].includes(s)) stab(R, t, ch, 0.42, intro ? 900 + b * 300 : 3000);
    if (on.pluck) ARPS[k % ARPS.length].forEach((p) => { if (p[0] === s) synth(R, R.mel, t, arpNote(ch, p[1]), 0.22, brk ? 0.3 : 0.45, { pluck: true, cut: 3000, pan: p[1] % 2 ? 0.3 : -0.3 }); });
    if (on.lead) hookAt(HOOKS[k % HOOKS.length], b, s, (m, len, from) => synth(R, R.mel, t, m, len * dt * 0.92, kind === 'A2' ? 0.2 : 0.28, { cut: 2400, from }));
    if (!brk && !on.lead && s === 0) pad(R, t, ch, 16 * dt, 0.05);   // a quiet chord under the sections with no lead
    if (on.pad && s === 0) { pad(R, t, ch, 16 * dt, 0.12); bass808(R, t, ch.root, 14 * dt, 0.2, null); }
    if (brk && b === 6 && s === 0) riser(R, t, 32 * dt, 0.2);
    if (brk && lastBar) snare(R, t, 0.06 + s * 0.014);
    if (intro && b === 6 && s === 0) riser(R, t, 32 * dt, 0.14);
  }

  /* ---------- The drift track ---------- */
  function driftSection(bar) {
    const cyc = Math.floor(bar / 48);
    let rb = bar % 48;
    for (const [kind, len, half] of DRIFT_FORM) {
      if (rb < len) return { kind, b: rb, len, drop: cyc * 2 + half };
      rb -= len;
    }
    return null;
  }
  function driftStep(R, n, t) {
    const dt = R.dt, bar = Math.floor(n / 16), s = n % 16, S = driftSection(bar), b = S.b;
    const prog = PROGS[DRIFT_PROGS[S.drop % DRIFT_PROGS.length]], hook = HOOKS[DRIFT_HOOKS[S.drop % DRIFT_HOOKS.length]];
    if (S.kind === 'drop' || S.kind === 'drop2') {
      const ch = prog[b], two = S.kind === 'drop2', fill = b === 7 && s >= 12;
      if (b === 0 && s === 0) impact(R, t, 0.55);
      const pat = KICKS[S.drop % KICKS.length][b % 2];
      pat.forEach((p, i) => {
        if (p[0] !== s || (fill && s >= 14)) return;
        const until = i + 1 < pat.length ? pat[i + 1][0] : 16;
        kick(R, t, 1);
        bass808(R, t, ch.root + p[1], Math.min(6, until - s) * dt - 0.012, 0.85, p[2] == null ? null : ch.root + p[2]);
      });
      if (s === 8) { snare(R, t, 0.55); clap(R, t, 0.5); }
      if (two && b % 2 === 1 && s === 15) snare(R, t, 0.22);
      if (fill) snare(R, t, 0.25 + (s - 12) * 0.08);
      // hats: eighths, with rolls
      const roll = b % 4 === 3 && s >= 12, trip = b % 2 === 1 && s === 6;
      if (roll) { hat(R, t, 0.2, false); hat(R, t + dt / 2, 0.15, false); }
      else if (trip) for (let i = 0; i < 3; i++) hat(R, t + (i * 2 * dt) / 3, 0.2 - i * 0.03, false);
      else if (s % 2 === 0 && !(b % 2 === 1 && s === 7)) hat(R, t, s % 4 === 0 ? 0.22 : 0.16, false);
      if (b % 4 === 1 && s === 14) hat(R, t, 0.26, true);
      // the lead, and a chord under the first beat of every other bar
      hookAt(hook, b, s, (m, len, from) => {
        synth(R, R.mel, t, m, len * dt * 0.92, 0.4, { cut: 3200, from });
        synth(R, R.extra, t, m + 12, len * dt * 0.92, 0.22, { cut: 4200, from: from + 12, sq: 0 });   // an octave up, in with the multiplier
      });
      if (s === 0 && b % 2 === 0) stab(R, t, ch, 0.2, 3000);
      if (two) ARPS[S.drop % ARPS.length].forEach((p) => { if (p[0] === s) synth(R, R.mel, t, arpNote(ch, p[1]), 0.2, 0.16, { pluck: true, cut: 3000, pan: p[1] % 2 ? 0.35 : -0.35 }); });
      // more layers as the multiplier climbs
      if (s % 2 === 1) hat(R, t, 0.14, false, R.extra);
      if (s % 4 === 2) hat(R, t, 0.24, true, R.extra);
      return;
    }
    const brk = S.kind === 'break', ch = prog[brk ? b : 4 + b];
    if (s === 0) { pad(R, t, ch, 16 * dt, 0.15); bass808(R, t, ch.root, 12 * dt, brk ? 0.5 : 0.6, null); }
    hookAt(hook, b, s, (m, len) => synth(R, R.mel, t, m, 0.25, brk ? 0.32 : 0.26 + b * 0.03, { pluck: true, cut: brk ? 1800 : 2000 + b * 600 }));
    if (brk) return;
    // the build-up: a riser, a kick on every beat, and a snare roll that doubles up, with a gap before the drop
    if (b === 0 && s === 0) riser(R, t, 64 * dt, 0.3);
    if (b < 3 && s % 4 === 0) kick(R, t, 0.75);
    const gap = b === 3 && s >= 14;
    if (!gap && (b < 2 ? s % 2 === 0 : true)) snare(R, t, 0.14 + (b * 16 + s) * 0.006);
    if (!gap && b === 3 && s >= 8) snare(R, t + dt / 2, 0.25 + s * 0.014);
  }
  const STEP = { house: houseStep, drift: driftStep };

  /* ---------- Playing live ---------- */
  const LOOK = 0.35;   // seconds of music scheduled ahead of the clock
  let rig = null, want = 'house', countIn = 0, intensity = 0, muffled = false, housePos = 0, runs = 0, timer = 0;

  function drop(fade) {
    if (!rig) return;
    const old = rig, c = old.c;
    rig = null;
    old.level.gain.cancelScheduledValues(c.currentTime);
    old.level.gain.setTargetAtTime(0, c.currentTime, fade / 3);
    setTimeout(() => { try { old.level.disconnect(); } catch (e) { /* already gone */ } }, fade * 1000 + 1500);
    if (old.style === 'house') housePos = Math.ceil((old.offset + old.step) / 128) * 8;   // carry on from the next section later
  }
  function begin() {
    const c = A.context();
    rig = buildRig(c, A.nodes().music, want);
    const lv = TRACKS[want].level, now = c.currentTime;
    if (want === 'drift') {   // every run opens on a different drop; a build-up fills the countdown and the drop lands on GO
      rig.offset = (Math.floor(runs / 2) * 48 + (runs % 2) * 24) * 16;
      runs++;
      rig.t0 = now + Math.max(0.06, countIn);
      rig.level.gain.setValueAtTime(lv, now);
      if (countIn > 0.5) {
        riser(rig, now + 0.03, countIn - 0.06, 0.22);
        for (let i = 0, at = 0.1; at < countIn - 0.12; i++) { snare(rig, now + at, 0.1 + 0.2 * (at / countIn)); at += Math.max(0.055, 0.2 - i * 0.012); }
      }
      countIn = 0;
    } else {
      rig.offset = housePos * 16;
      rig.t0 = now + 0.08;
      rig.level.gain.setValueAtTime(0.0001, now);
      rig.level.gain.linearRampToValueAtTime(lv, now + (housePos ? 1.2 : 0.4));
    }
    rig.extra.gain.value = rig.drift ? intensity : 0;
    rig.tone.frequency.value = muffled ? 600 : 18000;
  }
  function tick() {
    const c = A.context();
    if (!c || c.state !== 'running') return;
    const s = A.settings();
    if (s.mute || s.music <= 0) { drop(0.1); return; }   // nothing to hear: nothing is played
    if (rig && rig.style !== want) drop(0.35);
    if (!rig) begin();
    const horizon = c.currentTime + LOOK;
    for (let t = rig.t0 + rig.step * rig.dt; t < horizon; t = rig.t0 + rig.step * rig.dt) {
      if (t > c.currentTime - 0.02) STEP[rig.style](rig, rig.offset + rig.step, Math.max(t, c.currentTime));   // steps missed in a stall are skipped
      rig.step++;
    }
  }
  timer = root.setInterval(tick, 70);

  DT.music = {
    /* Which track plays: 'house' or 'drift'. For 'drift', `seconds` is the countdown the build-up fills. */
    mode: (m, seconds) => {
      if (!TRACKS[m]) return;
      if (m === 'drift') { countIn = seconds || 0; muffled = false; intensity = 0; drop(0.2); }   // every run starts its own drop
      want = m;
      if (m === 'house') muffled = false;
      tick();
    },
    /* 0..1: how much of the extra layers plays (the drift track; from the multiplier). */
    intensity: (v) => {
      v = Math.max(0, Math.min(1, v));
      if (Math.abs(v - intensity) < 0.02) return;
      intensity = v;
      if (rig && rig.drift) rig.extra.gain.setTargetAtTime(v, rig.c.currentTime, 0.4);
    },
    /* The music goes dull and quiet: for a crash and the result card after it. */
    muffle: (on) => {
      muffled = !!on;
      if (!rig) return;
      const now = rig.c.currentTime;
      rig.tone.frequency.cancelScheduledValues(now);
      rig.tone.frequency.setTargetAtTime(on ? 600 : 18000, now, on ? 0.04 : 0.2);
      rig.level.gain.cancelScheduledValues(now);
      rig.level.gain.setTargetAtTime(TRACKS[rig.style].level * (on ? 0.7 : 1), now, 0.1);
    },
    playing: () => (rig ? rig.style : null),
    position: () => (rig ? { style: rig.style, bar: Math.floor((rig.offset + rig.step) / 16), step: rig.step } : null),
    /* Render a track offline: for checks, not for the game. opts: { intensity, bar (start there), countIn }.
       Resolves to { peak, rms, data (mono) }. */
    render: (style, seconds, opts) => {
      const o = opts || {}, OC = root.OfflineAudioContext || root.webkitOfflineAudioContext, sr = 44100;
      const c = new OC(2, Math.floor(sr * seconds), sr), R = buildRig(c, c.destination, style);
      R.level.gain.value = TRACKS[style].level; R.extra.gain.value = o.intensity || 0;
      R.t0 = 0.05 + (o.countIn || 0); R.offset = (o.bar || 0) * 16;
      for (let n = 0; R.t0 + n * R.dt < seconds; n++) STEP[style](R, R.offset + n, R.t0 + n * R.dt);
      return c.startRendering().then((buf) => {
        const l = buf.getChannelData(0), r = buf.getChannelData(1), d = new Float32Array(l.length);
        let peak = 0, sum = 0;
        for (let i = 0; i < d.length; i++) { d[i] = (l[i] + r[i]) / 2; const v = Math.max(Math.abs(l[i]), Math.abs(r[i])); if (v > peak) peak = v; sum += d[i] * d[i]; }
        return { peak, rms: Math.sqrt(sum / d.length), data: d };
      });
    },
    _stop: () => { root.clearInterval(timer); drop(0.1); },
  };
})(window);
