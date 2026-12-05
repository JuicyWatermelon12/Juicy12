/* Drift Tycoon — the HTML interface over the 3D view: money bar, tabs, upgrade sheets, pop-ups. */
(function (root) {
  'use strict';
  const DT = root.DT, D = DT.data, G = DT.game, C = DT.touge, T = D.TOUGE;
  const $ = (id) => document.getElementById(id);
  const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
  const pct = (x) => '+' + Math.round(x * 100) + '%';
  const sfx = (name, opts) => (DT.audio ? DT.audio.play(name, opts) : false);
  // the sound of a purchase, by action; anything else that buys something plays 'buy'
  const BUY_SOUND = { part: 'part', train: 'part', trade: 'bigbuy', 'buy-mine': 'bigbuy', 'buy-car': 'bigbuy', slot: 'bigbuy', 'buy-place': 'bigbuy',
    'move-place': 'whoosh', 'race-mine': 'fit', 'race-mine-yes': 'fit', assign: 'fit', 'release-yes': 'release', tryout: 'tryout', dismiss: 'close' };
  const ICON_SOUND = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 9h4l5-4v14l-5-4H3zm12.5-.9a5 5 0 0 1 0 7.800l-1.300-1.500a3 3 0 0 0 0-4.800zm2.600-2.900a9 9 0 0 1 0 13.600l-1.300-1.500a7 7 0 0 0 0-10.600z"/></svg>';
  const ICON_MUTED = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M3 9h4l5-4v14l-5-4H3zm11.600.400L16.800 11.600 19 9.400l1.400 1.400-2.200 2.200 2.200 2.200-1.400 1.400-2.200-2.200-2.200 2.200-1.400-1.400 2.200-2.200-2.200-2.200z"/></svg>';

  const STATUS = {
    run: ['Drifting', 'ok'], merge: ['Heading out', 'ok'], queue: ['Waiting for a gap', 'idle'], parked: ['Needs a driver', 'bad'],
    spin: ['Crashed', 'bad'], wait: ['Waiting for a mechanic', 'bad'], repair: ['Being repaired', 'warn'],
    pit: ['Pit stop', 'idle'], pitwork: ['Pit stop: being worked on', 'idle'],
  };
  const TITLES = { garage: 'Garage', team: 'Team', venue: 'Venue' };

  function UI(state, world, actions) {
    let tab = null, openCar = state.cars[0] ? state.cars[0].id : null, armed = '', tryKey = '';
    const garage = actions.garage;   // the 3D garage view shown with the Garage tab
    /* The Garage panel shows a car ('car') or its looks ('looks'). A preview is a look shown on the car in the 3D view
       before it is bought: { car, kind, id } for a cosmetic, { car, trade } for the next model. It is never saved. */
    let gMode = 'car', preview = null;
    let myPick = null;   // which of your cars pit 1's page shows (your garage switcher); null = the one racing
    let snd = null;      // the sound the tap being handled will make: a name, or { name, opts }; null for none
    /* The car a pit's page shows: pit 1 shows the one of your cars picked in the switcher. */
    function pitCar(i) {
      if (i === 0 && G.isMine(state.cars[0]) && myPick != null) { const c = G.getCar(state, myPick); if (c && c.mine) return c; }
      return state.cars[i];
    }
    function carLook(car) {
      if (!preview || preview.car !== car.id) return car;
      const v = Object.assign({}, car);
      if (preview.trade) {   // looks are made for one model: the next one comes with free ones
        v.model = preview.trade;
        ['paint', 'rims', 'kit', 'glow'].forEach((k) => { const f = G.freeLook(k, car[k]); v[k] = f.id; if (k === 'paint') v.color = f.color; });
      }
      else { v[preview.kind] = preview.id; if (preview.kind === 'paint') v.color = G.cosmetic('paint', preview.id).color; }
      return v;
    }
    const drift = { kind: 'street', street: D.STREET_MAPS[0].id, track: '' };   // what the Drift menu last chose
    let testKm = 0;   // testing: the next Drift run starts this many km down the road
    const el = {
      cash: $('cash'), rate: $('rate'), meterFill: $('meter-fill'), meterText: $('meter-text'), meter: $('meter'),
      sheet: $('sheet'), body: $('sheet-body'), title: $('sheet-title'), tabs: $('tabs'), modal: $('modal'),
      popups: $('popups'), toast: $('toast'), hud: $('hud'), recenter: $('recenter'), previewTag: $('preview-tag'),
    };

    /* ---------- Small pieces ---------- */
    /* The three things an upgrade can raise, always in the same colour: what the cars make (style), how much of it
       the crowd can cheer (crowd), and what each cheered point pays (cash). */
    /* A number and the thing it describes, in that thing's colour: tw('style', '+5% style'). */
    const tw = (word, text) => '<b class="w-' + word + '">' + text + '</b>';
    /* Colour the "+25% style" / "+8% cash" / "+10% crowd" bits of a sentence. */
    const tint = (text) => text.replace(/([+-]\d+(?:\.\d+)?%) (style|cash|crowd)/g, (m, n, w) => tw(w, n + ' ' + w));
    const fmtPct = (x) => '+' + (Math.round(x * 1000) / 10).toString() + '%';
    /* What a purchase adds to the long-run income now, as a tagged element that refresh() keeps current.
       spec: part|car|partId, venue|lineId, trade|car|model, newcar|model, train, cos|car|kind|id */
    function gainOf(spec) {
      const a = spec.split('|'), id = +a[1];
      switch (a[0]) {
        case 'part': return G.gain(state, (t) => G.buyPart(t, id, a[2]));
        case 'venue': return G.gain(state, (t) => G.buyVenue(t, a[1]));
        case 'trade': return G.gain(state, (t) => G.tradeCar(t, id, a[2]));
        case 'newcar': return G.gain(state, (t) => G.buyCar(t, a[1]));
        case 'train': return G.gain(state, (t) => G.trainMech(t));
        case 'hire': return G.gain(state, (t) => G.hireMech(t));
        case 'cos': return G.gain(state, (t) => G.buyCosmetic(t, id, a[2], a[3]));
        default: return null;
      }
    }
    function gainText(spec, styleOnly) {
      const g = gainOf(spec);
      if (g == null) return '';
      if (g > G.expectedIncome(state) * 1e-6 + 1e-9) return '+' + G.money(g, 1) + '/s';
      if (styleOnly && G.expectedFull(state)) return '<span class="full">crowd full</span>';
      return '';
    }
    const gainTag = (spec, styleOnly) => {
      const t = gainText(spec, styleOnly);
      return '<span class="gain" data-gain="' + spec + '"' + (styleOnly ? ' data-style="1"' : '') + '>' + (t ? ' · ' + t : '') + '</span>';
    };
    /* Keep every shown gain current (income changes as drivers level up, cars crash, upgrades land). */
    function updateGains() {
      document.querySelectorAll('#sheet-body [data-gain], #modal [data-gain]').forEach((n) => {
        const t = gainText(n.dataset.gain, !!n.dataset.style), html = t ? ' · ' + t : '';
        if (n.innerHTML !== html) n.innerHTML = html;
      });
    }
    function buy(label, cost, act, attrs, cls) {
      const data = Object.keys(attrs || {}).map((k) => ' data-' + k + '="' + esc(attrs[k]) + '"').join('');
      if (!isFinite(cost)) return '<button class="buy maxed" disabled>Max</button>';
      return '<button class="buy ' + (cls || '') + '" data-act="' + act + '" data-cost="' + cost + '"' + data + '>' +
        (label ? '<span class="buy-label">' + label + '</span>' : '') + '<span class="buy-cost">' + G.money(cost) + '</span></button>';
    }
    const bar = (label, v) => '<div class="stat"><span>' + label + '</span><i><b style="width:' + Math.min(100, Math.round(v / 1.6)) +
      '%"></b></i><em>' + Math.round(v) + '</em></div>';
    const stats = (d) => { const s = G.driverStats(d); return bar('Skill', s.skill) + bar('Control', s.control) + bar('Flair', s.flair); };
    /* A small square in the driver's rarity colour, then their level. */
    const rarityDot = (d) => (d.you ? '<b class="lv">Lv ' + d.level + '</b>'
      : '<i class="rsq" style="--r:' + G.rarity(d.rarity).color + '" title="' + G.rarity(d.rarity).name + '"></i><b class="lv">Lv ' + d.level + '</b>');
    const rarityTag = (d) => { if (d.you) return '<span class="rarity you">You</span>'; const r = G.rarity(d.rarity); return '<span class="rarity" style="--r:' + r.color + '">' + r.name + '</span>'; };
    const traitLine = (d) => { const t = G.trait(d); return t.name ? '<div class="trait"><b>' + t.name + '</b> ' + tint(t.blurb) + '</div>' : ''; };
    const placeName = (i) => (D.VENUES[i] ? 'the ' + D.VENUES[i].name : 'a later venue');
    const stagePlace = (stage) => placeName(D.VENUES.findIndex((v) => v.stage >= stage));
    const pips = (n) => { let h = '<span class="pips">'; for (let i = 0; i < D.PART_MAX; i++) h += '<i' + (i < n ? ' class="on"' : '') + '></i>'; return h + '</span>'; };
    const xpPct = (d) => (G.xpToNext(d) ? Math.min(100, (d.xp / G.xpToNext(d)) * 100) : 100);
    function levelRow(d) {
      const cap = G.levelCap(d), top = d.level >= cap;
      return '<div class="level"><span>Lv ' + d.level + '<small> / ' + cap + '</small></span><i><b data-xp="' + d.id + '" style="width:' + xpPct(d) +
        '%"></b></i><em>' + (top ? 'Top level' : '') + '</em></div>';
    }
    const statLine = (d) => { const s = G.driverStats(d); return 'Lv ' + d.level + ' · Skill ' + s.skill + ' · Control ' + s.control + ' · Flair ' + s.flair; };

    /* The car's style from looks, and what more the looks on sale could add. */
    function looksLine(car) {
      const have = Math.round((G.looksMult(car) - 1) * 100), more = Math.round(G.looksToBuy(state, car) * 100);
      if (!have) return more ? 'Up to ' + tw('style', '+' + more + '% style') : tw('style', '+0% style');
      return tw('style', '+' + have + '% style') + (more ? ' · up to ' + tw('style', '+' + more + '% more') : '');
    }
    /* The style a trade-up gives this car at once, e.g. "+82% style for this car". */
    function tradeTag(car, modelId) {
      const r = G.tradeStyle(state, car.id, modelId);
      return r > 0 ? tw('style', '+' + Math.round((r - 1) * 100) + '% style') : '';
    }
    /* What your next model would score with this car's parts, e.g. "+190% style with the same parts". */
    function myNextTag(car, modelId) {
      const r = G.myNextStyle(state, car.id, modelId);
      return r > 0 ? tw('style', '+' + Math.round((r - 1) * 100) + '% style') + ' at equal parts · starts stock' : '';
    }
    /* Pit 1: a strip of your cars, to look at any of them; the one racing is marked. */
    function myStrip() {
      const racing = state.cars[0], shown = pitCar(0);
      return '<div class="my-cars"><small>Your cars</small><div class="seg">' + G.myCars(state).map((c) =>
        '<button data-act="my-pick" data-car="' + c.id + '" aria-pressed="' + (c === shown) + '"><i class="swatch" style="background:' + c.color + '"></i>' +
        esc(G.model(c.model).name.split(' ')[0]) + (c === racing ? ' <b class="racing">Racing</b>' : '') + '</button>').join('') + '</div></div>';
    }
    /* ---------- Garage ---------- */
    function carCard(car, i) {
      const m = G.model(car.model), d = G.driverOf(state, car), open = true, mine = !!car.mine, racing = state.cars.includes(car);
      const st = racing ? STATUS[world.status(car.id)] || STATUS.parked : ['In your garage', 'idle'];
      let h = '<article class="card car' + (open ? ' open' : '') + '">' +
        '<button class="car-head" tabindex="-1">' +
        '<span class="swatch" style="background:' + car.color + '"></span>' +
        '<span class="car-name"><strong>' + esc(m.name) + '</strong><small>' + (racing ? 'Pit ' + (i + 1) : 'Your garage') + ' · ' +
        (d ? esc(d.name) + ' ' + rarityDot(d) : 'no driver') + '</small></span>' +
        '<span class="car-num w-style"><strong>' + G.fmt(G.carStyle(state, car), 1) + '</strong><small>style/s</small></span></button>' +
        '<div class="chip ' + st[1] + '"' + (racing ? ' data-status="' + car.id + '"' : '') + '>' + st[0] + '</div>';
      if (open) {
        h += previewBar(car);
        if (mine && !racing) h += '<div class="row race-row' + (car === G.bestMyCar(state) ? ' best' : '') + '"><div><strong>' + (car === G.bestMyCar(state) ? 'Most style · race it' : 'Race it at the venue') + '</strong><small>' +
          tw('style', G.fmt(G.carStyle(state, car), 1) + ' style/s') + ' vs ' + tw('style', G.fmt(G.carStyle(state, state.cars[0]), 1)) + ' now</small></div>' +
          '<button class="buy" data-act="race-mine" data-car="' + car.id + '"><span class="buy-label">Race it</span></button></div>';
        if (mine) h += '<div class="row driver-row"><div><small>Driver</small><div>' + rarityTag(d) + ' <b class="lv">Lv ' + d.level + '</b></div></div></div>';
        else h += '<div class="row driver-row"><div><small>Driver</small><div>' + (d ? esc(d.name) + ' ' + rarityTag(d) : 'Empty seat — this car is parked') +
          '</div></div><button class="ghost" data-act="pick-driver" data-car="' + car.id + '">' + (d ? 'Change' : 'Choose') + '</button></div>';
        h += '<div class="row driver-row"><div><small>Looks</small><div>' + esc(G.cosmetic('paint', car.paint).name) + ' · ' + esc(G.cosmetic('rims', car.rims).name) +
          ' · ' + esc(G.cosmetic('kit', car.kit).name) + (car.glow !== 'none' ? ' · ' + esc(G.cosmetic('glow', car.glow).name) : '') + '</div><small class="delta">' + looksLine(car) + '</small></div><button class="ghost" data-act="style" data-car="' + car.id + '">Customise</button></div>';
        h += '<div class="parts">';
        D.PARTS.forEach((p) => {
          const lv = car.parts[p.id], maxed = lv >= G.partCap(state), last = lv >= D.PART_MAX;
          h += '<div class="row part"><div><strong>' + p.name + '</strong> <span class="lv">' + D.PART_STAGES[lv] + '</span>' + pips(lv) + '<small>' + p.blurb +
            '</small><small class="delta">' + (last ? tw('style', pct(lv * p.per) + ' style') : maxed ? tw('style', pct(lv * p.per) + ' style') + ' · next stage at ' + stagePlace(lv + 1)
              : tw('style', pct(p.per) + ' style') + gainTag('part|' + car.id + '|' + p.id, true)) +
            '</small></div>' + buy('', maxed ? Infinity : G.partCost(car, p.id), 'part', { car: car.id, part: p.id }) + '</div>';
        });
        h += '</div>';
        const next = mine ? G.myNextModel(state) : D.MODELS[G.modelIndex(car.model) + 1];
        if (mine && next && G.modelUnlocked(state, next.id)) {   // your cars: buy the next model, keep this one
          h += '<div class="row trade"><div><strong>Next car: ' + esc(next.name) + '</strong><small>' + esc(next.blurb) + '</small><small class="delta">' + myNextTag(car, next.id) + '</small></div>' +
            '<div class="trade-btns">' + (preview && preview.car === car.id && preview.trade ? '' : '<button class="ghost" data-act="trade-preview" data-car="' + car.id + '" data-model="' + next.id + '">Preview</button>') +
            buy('Buy', G.myCarCost(state, next.id), 'buy-mine', { car: car.id, model: next.id }, 'alt') + '</div></div>';
        } else if (!mine && next && G.modelUnlocked(state, next.id)) {
          h += '<div class="row trade"><div><strong>Trade up: ' + esc(next.name) + '</strong><small>' + esc(next.blurb) + '</small><small class="delta">' + tradeTag(car, next.id) +
            (G.driverOf(state, car) ? gainTag('trade|' + car.id + '|' + next.id, true) : ' · needs a driver') + '</small></div>' +
            '<div class="trade-btns">' + (preview && preview.car === car.id && preview.trade ? '' : '<button class="ghost" data-act="trade-preview" data-car="' + car.id + '" data-model="' + next.id + '">Preview</button>') +
            buy('', G.carCost(state, next.id), 'trade', { car: car.id, model: next.id }, 'alt') + '</div></div>';
        } else if (next) {
          h += '<div class="row trade"><div><strong>Next car: ' + esc(next.name) + '</strong><small>On sale at ' + placeName(G.modelPlace(next.id)) + '.</small></div></div>';
        }
      }
      return h + '</article>';
    }

    /* The Garage: one pit at a time, the one the 3D view shows. Arrows, the pit dots or a swipe on the panel switch pits;
       after the last car comes the next pit, empty (buy a car) or locked (open it). */
    function renderGarage() {
      const ps = garage.pages(), cur = garage.current(), at = garage.pit();
      let h = '<div class="pit-nav"><button class="ghost arrow" data-act="gpit" data-dir="-1" aria-label="Previous pit">&lsaquo;</button><div class="dots">' +
        ps.map((p, k) => '<button data-act="gpit-to" data-i="' + k + '" class="' + p.kind + (k === at ? ' on' : '') + '" aria-label="Pit ' + (p.i + 1) + '"></button>').join('') +
        '</div><button class="ghost arrow" data-act="gpit" data-dir="1" aria-label="Next pit">&rsaquo;</button></div>';
      if (cur.kind === 'car') {
        const car = pitCar(cur.i);
        return h + (car.mine && gMode !== 'looks' && G.myCars(state).length > 1 ? myStrip() : '') + (gMode === 'looks' ? looksHtml(car) : carCard(car, cur.i));
      }
      if (cur.kind === 'empty') {
        h += '<article class="card"><h3>Pit ' + (state.cars.length + 1) + ': pick a car</h3>';
        D.MODELS.forEach((m) => {
          const open = G.modelUnlocked(state, m.id);
          h += '<div class="row' + (open ? '' : ' dim') + '"><div><strong>' + esc(m.name) + '</strong><small>' + esc(m.blurb) + ' ' + tw('style', 'Style ' + G.fmt(m.base) + '/s') +
            (open ? (G.benchDrivers(state).length ? gainTag('newcar|' + m.id, true) : ' · needs a driver') + '.' : '. On sale at ' + placeName(G.modelPlace(m.id)) + '.') + '</small></div>' + (open ? buy('', G.carCost(state, m.id), 'buy-car', { model: m.id }) : '') + '</div>';
        });
        h += '</article>';
      } else if (cur.kind === 'locked') {
        h += '<article class="card"><div class="row"><div><strong>Open pit ' + (state.slots + 1) + '</strong><small>One more car and driver.</small></div>' +
          buy('', G.slotCost(state), 'slot') + '</div></article>';
      }
      return h;
    }

    /* ---------- Team ---------- */
    function tryoutState() {
      if (state.prospects) return 'p';
      return G.tryoutWait(state, Date.now()) > 0 ? 'w' : 'r';
    }
    function driverCard(d) {
      const car = G.carOfDriver(state, d.id);
      return '<article class="card driver" style="--r:' + G.rarity(d.rarity).color + '"><div class="row"><div><strong>' + esc(d.name) + '</strong> ' + rarityTag(d) +
        '<small>' + (car ? 'Pit ' + (state.cars.indexOf(car) + 1) + ' · ' + esc(G.model(car.model).name) : 'Reserve · no experience') + '</small></div>' +
        '<button class="ghost" data-act="pick-car" data-driver="' + d.id + '">' + (car ? 'Move' : 'Assign') + '</button>' +
        (state.drivers.length > 1 ? '<button class="x" data-act="release" data-driver="' + d.id + '" aria-label="Let ' + esc(d.name) + ' go">&times;</button>' : '') + '</div>' +
        levelRow(d) + traitLine(d) + '<div class="stats">' + stats(d) + '</div></article>';
    }

    function renderTeam() {
      tryKey = tryoutState();
      const cap = G.rosterCap(state);
      let action;
      if (tryKey === 'p') action = '<button class="buy alt" data-act="view-tryout"><span class="buy-label">' + state.prospects.length + ' waiting</span><span class="buy-cost">Meet them</span></button>';
      else if (tryKey === 'w') action = '<div class="wait"><small>Next tryout</small><b data-tryout-wait>' + G.clock(G.tryoutWait(state, Date.now())) + '</b></div>';
      else action = buy('Hold one', G.tryoutCost(state), 'tryout');
      let h = '<article class="card" data-tryout-card><div class="row"><div><strong>Tryout</strong><small>' + D.TRYOUT_SIZE +
        ' prospects · sign one or none</small></div>' + action + '</div><p class="note">Drivers ' + state.drivers.length + ' / ' + cap +
        ' (a pit each plus a reserve). When full, a signing replaces someone and gets half their experience.</p></article>';
      const me = G.you(state), myCar = state.cars[0];
      h += '<article class="card driver you"><div class="row"><div>' + rarityTag(me) +
        '<small>Pit 1 · ' + esc(G.model(myCar.model).name) + ' · and Drift runs</small></div></div>' +
        '<div class="level"><span>Lv ' + me.level + '<small> / ' + D.RANKS.length + '</small></span><i><b style="width:' + Math.round(G.rank(state).progress * 100) + '%"></b></i>' +
        '<em>From street cred rank</em></div><div class="stats">' + stats(me) + '</div></article>';
      const order = D.RARITIES.map((r) => r.id);
      state.drivers.slice().sort((a, b) => order.indexOf(b.rarity) - order.indexOf(a.rarity) || G.driverMult(b) - G.driverMult(a))
        .forEach((d) => (h += driverCard(d)));
      const t = G.repairTime(state), t2 = G.repairTime(state, state.mech.level + 1);
      const staffed = Math.min(state.mech.count, state.slots), canHire = state.mech.count < Math.min(D.MECH_MAX, state.slots);
      const atCap = !G.mechTrainMaxed(state) && state.mech.level >= G.mechTrainCap(state);
      h += '<h3 class="section">Mechanics</h3><article class="card">' +
        '<div class="row"><div><strong>Crew ' + staffed + ' / ' + state.slots + '</strong><small>' +
        (canHire ? 'Pit ' + (state.mech.count + 1) + ' works at half speed' + gainTag('hire')
          : state.slots < D.MECH_MAX ? 'Open a pit to hire the next.' : 'Every pit staffed.') + '</small></div>' +
        (canHire ? buy('Hire', G.mechHireCost(state), 'hire') : '') + '</div>' +
        '<div class="row"><div><strong>Training</strong> <span class="lv">Lv ' + state.mech.level + ' / ' + G.mechTopLevel() + '</span><small>Repairs ' + t.toFixed(1) + ' s' +
        (G.mechTrainMaxed(state) ? ' · top level' : atCap ? ' · next level at ' + placeName(D.VENUES.indexOf(G.mechTrainVenue(state.mech.level)))
          : ' → ' + t2.toFixed(1) + ' s' + gainTag('train')) + '</small></div>' +
        (atCap || G.mechTrainMaxed(state) ? '' : buy('', G.mechTrainCost(state), 'train')) + '</div></article>';
      return h;
    }

    /* ---------- Venue ---------- */
    function renderVenue() {
      const inc = G.incomeRate(state), here = G.place(state), next = G.nextPlace(state);
      let h = '<article class="card"><h3>' + esc(here.name) + '</h3><p class="note">' + esc(here.blurb) + '</p><p class="note">' + tw('crowd', 'Crowd cheers up to ' +
        G.fmt(inc.cap, 1) + ' style/s') + (here.style > 1 ? ' · ' + tw('style', 'x' + here.style + ' style') : '') + '</p></article>';
      h += '<article class="card"><div class="row"><div><strong>Pits ' + state.slots + ' / ' + G.maxPits(state) + '</strong><small>' +
        (state.slots < G.maxPits(state) ? 'One more car and driver.' : 'All open.') + '</small></div>' + buy('', G.slotCost(state), 'slot') + '</div></article>';
      const prog = G.venueProgress(state.venue);
      h += '<article class="card"><div class="row"><div><strong>Upgrades ' + prog.done + ' / ' + prog.total + '</strong><small>' +
        (prog.done >= prog.total ? 'Fully built.' : next && state.place === state.placeOwned ? 'Max them all to unlock the ' + esc(next.name) + '.' : '') +
        '</small></div></div><i class="progress"><b style="width:' + Math.round(prog.done / prog.total * 100) + '%"></b></i></article>';
      // what one more level of a line does, next to what the line gives now
      const line = (v, lv) => Math.pow(v.per, lv);
      const cap = (v, lv) => G.fmt(G.crowdCap(state) / line(v, state.venue[v.id]) * line(v, lv), 1);
      /* what the line gives: at the top level what it gives now; otherwise what one more level adds, and what that earns */
      const show = (v, lv, top) => {
        if (v.effect === 'media') return top ? 'Bubbles ' + Math.round(v.per * lv * 100) + '% sooner, pay +' + Math.round(2 * v.per * lv * 100) + '%'
          : 'Bubbles ' + Math.round(v.per * 100) + '% sooner, pay +' + Math.round(2 * v.per * 100) + '%';
        if (v.effect === 'crowd') return tw('crowd', 'Crowd ' + cap(v, lv) + (top ? '' : ' → ' + cap(v, lv + 1)) + ' style/s') + (top ? '' : gainTag('venue|' + v.id));
        const word = v.effect === 'cash' ? 'cash' : 'style';
        if (top) return tw(word, '+' + Math.round((line(v, lv) - 1) * 100) + '% ' + word);
        return tw(word, fmtPct(v.per - 1) + ' ' + word) + gainTag('venue|' + v.id, word === 'style');
      };
      // the upgrade lines, grouped by what they do
      [['crowd', 'Crowd', 'How much style the crowd can cheer.'], ['style', 'Style', 'More style from every car.'],
        ['cash', 'Cash', 'More cash from the same style.'], ['media', 'Bubbles', 'More tap bubbles, paying more.']].forEach(([effect, title, sub]) => {
        h += '<h3 class="section">' + title + '<small>' + sub + '</small></h3>';
        D.VENUE.filter((v) => v.effect === effect).forEach((v) => {
          const lv = state.venue[v.id], top = lv >= v.max;
          h += '<article class="card"><div class="row"><div><strong>' + v.name + '</strong> <span class="lv">Lv ' + lv + ' / ' + v.max + '</span><small>' + v.blurb +
            '</small><small class="delta">' + show(v, lv, top) + '</small></div>' +
            buy('', G.venueCost(state, v.id), 'venue', { id: v.id }) + '</div></article>';
        });
      });
      if (state.placeOwned > 0) {   // every venue bought is kept, with its own upgrades
        h += '<h3 class="section">Your venues</h3>';
        D.VENUES.forEach((v, n) => {
          if (!G.ownsPlace(state, n)) return;
          const lv = state.levels[n] || {}, at = n === state.place;
          const pr = G.venueProgress(lv);
          h += '<article class="card' + (at ? ' here' : '') + '"><div class="row"><div><strong>' + esc(v.name) + '</strong><small>' + tw('style', 'x' + v.style + ' style') + ' · ' +
            (pr.done >= pr.total ? 'fully built' : pr.done + ' of ' + pr.total + ' upgrades') + '</small></div>' +
            (at ? '<span class="tag">Team is here</span>' : '<button class="buy alt" data-act="move-place" data-place="' + n + '"><span class="buy-cost">Move team</span></button>') +
            '</div></article>';
        });
      }
      if (next) {
        const cars = next.cars.map((id) => G.model(id).name).join(', '), best = G.bestPlace(state), locked = G.placeLocked(state);
        const bp = G.venueProgress(state.levels[state.placeOwned]);
        h += '<h3 class="section">Next venue</h3><article class="card next-place"><div class="row"><div><strong>' + esc(next.name) + '</strong><small>' + esc(next.blurb) + '</small>' +
          '<small class="delta">' + next.pits + ' pits · ' + tw('style', 'x' + (next.style / best.style) + ' style') + ' · ' + D.PART_STAGES[next.stage] + ' parts · new car: ' + esc(cars) + '</small></div>' +
          (locked ? '<span class="tag off">' + bp.done + ' / ' + bp.total + '</span>' : buy('Buy venue', next.cost, 'buy-place')) + '</div>' +
          (locked ? '<p class="note">Max the ' + esc(best.name) + ' to unlock · ' + G.money(next.cost) + '</p>' : '') + '</article>';
      } else {
        h += '<article class="card"><p class="note">You own every venue.</p></article>';
      }
      return h;
    }

    function render() {
      if (!tab) return;
      const keep = el.body.scrollTop;
      el.title.textContent = TITLES[tab];
      el.body.innerHTML = tab === 'garage' ? renderGarage() : tab === 'team' ? renderTeam() : renderVenue();
      el.body.scrollTop = keep;
      refresh();
    }

    /* Cheap updates between renders: what can be afforded, car status chips, experience bars, the tryout clock. */
    function refresh() {
      document.querySelectorAll('#sheet-body [data-cost], #modal [data-cost]').forEach((b) => b.classList.toggle('cant', state.cash < +b.dataset.cost));
      el.body.querySelectorAll('[data-status]').forEach((c) => {
        const st = STATUS[world.status(+c.dataset.status)] || STATUS.parked;
        if (c.textContent !== st[0]) { c.textContent = st[0]; c.className = 'chip ' + st[1]; }
      });
      if (tab !== 'team') return;
      if (tryoutState() !== tryKey) { render(); return; }
      el.body.querySelectorAll('[data-xp]').forEach((b) => { const d = G.getDriver(state, +b.dataset.xp); if (d) b.style.width = xpPct(d) + '%'; });
      const w = el.body.querySelector('[data-tryout-wait]');
      if (w) w.textContent = G.clock(G.tryoutWait(state, Date.now()));
    }

    /* ---------- Sheet and camera room ---------- */
    let insetNow = { top: 0, bottom: 0 };
    function layout(instant) {
      const app = $('app').getBoundingClientRect();
      const top = el.hud.getBoundingClientRect().bottom - app.top;
      const blocker = tab ? el.sheet : el.tabs;
      const bottom = app.bottom - blocker.getBoundingClientRect().top;
      world.setInsets(top + 4, bottom + 4, instant);
      insetNow = { top: top + 4, bottom: bottom + 4 };
      // above the tabs on the main screen; with a panel open, in the top-right corner of the strip above it
      if (tab) { el.recenter.style.bottom = 'auto'; el.recenter.style.top = top + 10 + 'px'; }
      else { el.recenter.style.top = 'auto'; el.recenter.style.bottom = bottom + 10 + 'px'; }
    }
    function openTab(name) {
      tab = tab === name ? null : name;
      armed = '';
      el.sheet.hidden = !tab;
      el.tabs.querySelectorAll('button').forEach((b) => b.setAttribute('aria-pressed', String(b.dataset.tab === tab)));
      const inGarage = tab === 'garage';
      gMode = 'car'; preview = null;
      garage.setOpen(inGarage);
      if (inGarage) garage.setPit(0);   // the Garage always opens on pit 1
      $('app').classList.toggle('in-garage', inGarage);
      if (tab) { el.body.scrollTop = 0; render(); }
      world.setViewLocked(inGarage);   // the venue isn't shown in the Garage, so it doesn't take the drags
      world.setFrame(tab === 'venue' ? 'venue' : 'normal');   // the Venue menu frames the track close up
      world.resetView();   // every panel (and closing one) starts from its own default view
      layout();
    }

    /* ---------- Modals ---------- */
    function showModal(html) { el.modal.innerHTML = '<div class="modal-card">' + html + '</div>'; el.modal.hidden = false; }
    function closeModal() { el.modal.hidden = true; el.modal.innerHTML = ''; armed = ''; }

    function prospectCard(p, i) {
      const now = G.driverStats(p), top = G.driverStats(Object.assign({}, p, { level: G.levelCap(p) }));
      const cell = (label, k) => '<div><small>' + label + '</small><b>' + now[k] + '</b><small>up to ' + top[k] + '</small></div>';
      return '<div class="prospect" style="--r:' + G.rarity(p.rarity).color + '"><div class="row"><div><strong>' + esc(p.name) + '</strong> ' + rarityTag(p) +
        '<small>Can reach level ' + G.levelCap(p) + '</small></div><button class="buy" data-act="sign" data-i="' + i + '">Sign</button></div>' +
        traitLine(p) + '<div class="grid3">' + cell('Skill', 'skill') + cell('Control', 'control') + cell('Flair', 'flair') + '</div></div>';
    }
    function viewTryout() {
      if (!state.prospects) return;
      const full = G.rosterFull(state);
      showModal('<h2>Tryout day</h2><p class="note">Sign one and the others go home. ' +
        (full ? 'Your team is full, so whoever you sign replaces a driver, who retires and mentors them.' : 'There is a free place on the team.') + '</p>' +
        state.prospects.map(prospectCard).join('') +
        '<div class="pair"><button class="ghost" data-act="close">Decide later</button><button class="ghost danger" data-act="dismiss">' +
        (armed === 'dismiss' ? 'Tap again to confirm' : 'Send them home') + '</button></div>');
    }
    function pickRetiree(i) {
      const p = state.prospects[i];
      let h = '<h2>Who makes way for ' + esc(p.name) + '?</h2><p class="note">They retire and mentor the newcomer, passing on half their experience. ' +
        esc(p.name) + ' takes their seat.</p><div class="list">';
      state.drivers.forEach((d) => {
        const after = G.mentored(p, d), car = G.carOfDriver(state, d.id);
        h += '<button class="pick" data-act="sign-over" data-i="' + i + '" data-driver="' + d.id + '"><span><strong>' + esc(d.name) + '</strong> ' + rarityTag(d) +
          '<small>' + statLine(d) + '</small><small>' + (car ? 'Drives the ' + esc(G.model(car.model).name) : 'Reserve') + '</small></span><em>Newcomer starts at Lv ' +
          after.level + '</em></button>';
      });
      showModal(h + '</div><button class="ghost wide" data-act="view-tryout">Back</button>');
    }
    function driverReveal(res) {
      const d = res.driver, r = G.rarity(d.rarity), car = G.carOfDriver(state, d.id);
      snd = { name: 'sign', opts: { tier: D.RARITIES.indexOf(r) } };
      showModal('<div class="reveal" style="--r:' + r.color + '"><small>Signed</small><div class="helmet" style="background:' + d.helmet + '"><i></i></div>' +
        '<h2>' + esc(d.name) + '</h2>' + rarityTag(d) + traitLine(d) + '<div class="stats">' + stats(d) + '</div>' +
        '<p class="note">' + (res.retired ? esc(res.retired.name) + ' retires and stays on as mentor: ' + esc(d.name) + ' starts at level ' + d.level + '. ' : '') +
        (car ? 'Drives the ' + esc(G.model(car.model).name) + '.' : 'Reserve driver until a seat opens. Assign them from the Team tab.') + '</p>' +
        '<button class="buy wide" data-act="close" data-snd="tap">Welcome aboard</button></div>');
    }
    function pickDriver(carId) {
      const car = G.getCar(state, carId);
      let h = '<h2>Who drives the ' + esc(G.model(car.model).name) + '?</h2><div class="list">';
      state.drivers.forEach((d) => {
        const other = G.carOfDriver(state, d.id), mine = other === car;
        h += '<button class="pick' + (mine ? ' current' : '') + '" data-act="assign" data-car="' + carId + '" data-driver="' + d.id + '"><span><strong>' + esc(d.name) + ' ' + rarityDot(d) +
          '</strong> ' + rarityTag(d) + '<small>' + statLine(d) + '</small></span><em>' +
          (mine ? 'Driving it now' : other ? 'Swaps from pit ' + (state.cars.indexOf(other) + 1) : 'Reserve') + '</em></button>';
      });
      showModal(h + '</div><button class="ghost wide" data-act="close">Cancel</button>');
    }
    /* Racing one of your cars with less style than your best: say what it costs, then ask. */
    function confirmWeaker(car, best) {
      const flag = state.myHand, racing = state.cars[0], inc = G.expectedIncome(state);
      G.raceMyCar(state, car.id);   // try it for the income it would earn, then put things back
      const lose = inc - G.expectedIncome(state);
      G.raceMyCar(state, racing.id); state.myHand = flag;
      const name = (c) => esc(G.model(c.model).name);
      showModal('<div class="reveal"><small>Race a weaker car?</small><h2>' + name(car) + '</h2><p class="note">The ' + name(car) + ' makes ' +
        tw('style', G.fmt(G.carStyle(state, car), 1) + ' style/s') + ', less than your ' + name(best) + '\'s ' + tw('style', G.fmt(G.carStyle(state, best), 1)) + '.' +
        (lose > 0.005 ? ' About ' + tw('cash', G.money(lose, 1) + '/s') + ' less income.' : '') + ' Race it anyway?</p>' +
        '<button class="buy wide" data-act="race-mine-yes" data-car="' + car.id + '"><span class="buy-label">Race it</span></button><button class="ghost wide" data-act="close">Cancel</button></div>');
    }
    /* Tell the player when a purchase put another of their cars in pit 1. */
    function autoToast(before) {
      const now = state.cars[0];
      if (now !== before && G.isMine(now)) { toast('Your ' + G.model(now.model).name + ' now has the most style. It\'s racing.'); sfx('swap', { delay: 0.35 }); }
    }
    function confirmRelease(driverId) {
      const d = G.getDriver(state, driverId);
      if (!d) return;
      const car = G.carOfDriver(state, d.id);
      const next = car && G.benchDrivers(state).sort((a, b) => G.driverMult(b) - G.driverMult(a))[0];
      showModal('<div class="reveal" style="--r:' + G.rarity(d.rarity).color + '"><small>Let a driver go</small><h2>' + esc(d.name) + '</h2>' + rarityTag(d) +
        '<p class="note">' + esc(d.name) + ' (level ' + d.level + ') leaves the team for good. Their experience goes with them. ' +
        (car ? (next ? esc(next.name) + ' takes over the ' + esc(G.model(car.model).name) + '.' : 'The ' + esc(G.model(car.model).name) + ' stands empty until you assign a driver.') : '') + '</p>' +
        '<button class="buy wide danger" data-act="release-yes" data-driver="' + d.id + '">Let ' + esc(d.name) + ' go</button><button class="ghost wide" data-act="close">Keep them</button></div>');
    }
    function pickCar(driverId) {
      const d = G.getDriver(state, driverId);
      let h = '<h2>Which car for ' + esc(d.name) + ' <span class="rdot">' + rarityDot(d) + '</span>?</h2><div class="list">';
      state.cars.forEach((c, i) => {
        if (c.mine) return;   // you drive pit 1
        const cur = G.driverOf(state, c);
        h += '<button class="pick' + (cur === d ? ' current' : '') + '" data-act="assign" data-car="' + c.id + '" data-driver="' + driverId + '"><span><strong><i class="swatch" style="background:' +
          c.color + '"></i> ' + esc(G.model(c.model).name) + '</strong><small>Pit ' + (i + 1) + '</small></span><em>' + (cur === d ? 'Driving it now' : cur ? 'Swaps with ' + esc(cur.name) + ' <span class="rdot">' + rarityDot(cur) + '</span>' : 'Empty seat') + '</em></button>';
      });
      showModal(h + '</div><button class="ghost wide" data-act="close">Cancel</button>');
    }
    function showMenu() {
      const on = armed === 'reset';
      const sens = G.steerSens(state), lo = T.STEER_SENS[0], hi = T.STEER_SENS[1];
      const fl = G.feel(state), feelSlider = (key, label) => '<div class="slider"><span>' + label + '</span><input type="range" data-set="feel-' + key +
        '" min="0" max="1" step="0.05" value="' + fl[key] + '" aria-label="' + label + '"><span id="feel-' + key + '-val">' + Math.round(fl[key] * 100) + '%</span></div>';
      const au = G.audioSettings(state), vol = (key, label) => '<div class="slider' + (au.mute ? ' off' : '') + '"><span>' + label + '</span><input type="range" data-set="' + key +
        '" min="0" max="1" step="0.05" value="' + au[key] + '" aria-label="' + label + ' volume"><span id="' + key + '-val">' + Math.round(au[key] * 100) + '%</span></div>';
      showModal('<h2>Menu</h2><h3>Sound</h3>' +
        '<button class="ghost wide mute' + (au.mute ? ' on' : '') + '" data-act="mute" aria-pressed="' + au.mute + '">' + (au.mute ? ICON_MUTED + 'Muted' : ICON_SOUND + 'Sound on') + '</button>' +
        vol('music', 'Music') + vol('sfx', 'Sounds') + '<h3>Drift steering</h3><p class="note">How far you slide your finger to steer. Lower is smoother, higher reacts to smaller slides.</p>' +
        '<div class="slider"><span>Smooth</span><input type="range" data-set="steer" min="' + lo + '" max="' + hi + '" step="0.05" value="' + sens + '" aria-label="Drift steering sensitivity"><span>Quick</span></div>' +
        '<p class="note slider-val" id="steer-val">' + Math.round(sens * 100) + '%' + (Math.abs(sens - 1) < 0.001 ? ' (default)' : '') + '</p>' +
        '<h3>Testing</h3>' + (state.settings.tools
          ? '<p class="note">Shortcuts for testing on this save.</p>' +
            '<button class="ghost wide" data-act="test-cash">Add $500T</button>' +
            '<button class="ghost wide" data-act="test-cred">Max street cred (' + D.RANKS[D.RANKS.length - 1].name + ')</button>' +
            '<button class="ghost wide" data-act="test-venue">Max current venue (' + esc(G.place(state).name) + ')</button>' +
            '<button class="ghost wide" data-act="test-pits">Fill all pits (best car, a driver in each)</button>' +
            '<button class="ghost wide" data-act="test-venues">Unlock all venues</button>' +
            '<button class="ghost wide" data-act="test-tryout">Legendary tryout</button>' +
            '<button class="ghost wide" data-act="test-time">Skip 1 hour (away earnings)</button>' +
            '<button class="ghost wide" data-act="test-km">Start a Drift run at 5 km</button>' +
            '<button class="ghost wide" data-act="test-parts-max">Max parts on your cars</button>' +
            '<button class="ghost wide" data-act="test-parts-stock">Stock parts on your cars</button>' +
            '<p class="note">Drift feel on built cars (a stock car has neither). 0% is how Version 69 drove. Changes apply from the next run.</p>' +
            feelSlider('angle', 'Angle') + feelSlider('swing', 'Tail swing') +
            '<button class="ghost wide" data-act="test-toggle">Hide testing tools</button>'
          : '<button class="ghost wide" data-act="test-toggle">Show testing tools</button>') +
        '<h3>Progress</h3><p class="note">Wipes this team for good: cash, cars, parts, drivers, mechanics and venue upgrades. You start again with one Kumo and the rookie.</p>' +
        '<button class="ghost wide danger' + (on ? ' armed' : '') + '" data-act="reset">' + (on ? 'Tap again to wipe everything' : 'Reset all progress') + '</button>' +
        '<button class="ghost wide" data-act="close">Close</button>');
    }
    /* Called after the state has been wiped in place. */
    function afterReset() {
      closeModal();
      openCar = state.cars[0] ? state.cars[0].id : null;
      shownCash = -1;
      if (tab) { el.body.scrollTop = 0; render(); }
      toast('Progress wiped. Fresh team, fresh tires.');
    }
    /* ---------- Cosmetics and street cred ---------- */
    function rankBar() {
      const r = G.rank(state);
      return '<div class="rankbar"><div><b>Rank ' + r.index + ' · ' + r.name + ' · driver Lv ' + (r.index + 1) + '</b><small>' + (r.next ? Math.floor(r.cred) + ' / ' + r.next.cred + ' street cred' : 'Top rank · ' +
        Math.floor(r.cred) + ' street cred') + '</small></div><i><b style="width:' + Math.round(r.progress * 100) + '%"></b></i></div>';
    }
    function cosTile(car, kind, c) {
      const worn = car[kind] === c.id, owned = G.ownsCosmetic(car, kind, c.id), open = G.cosmeticUnlocked(state, kind, c.id);
      const cost = G.cosmeticCost(kind, c.id, car.model);
      const art = kind === 'paint' ? '<i class="dot' + (c.finish ? ' ' + c.finish : '') + '" style="background:' + c.color + ';--c2:' + (c.color2 || c.color) + '"></i>'
        : kind === 'rims' ? '<i class="wheel' + (c.spokes ? ' spoked' : '') + '" style="--c:' + c.color + '"></i>'
        : kind === 'glow' ? '<i class="glow' + (c.rainbow ? ' rainbow' : '') + (c.cost ? '' : ' off') + '" style="--c:' + c.color + '"></i>' : '';
      const shown = preview && preview.car === car.id && preview.kind === kind && preview.id === c.id;
      const foot = worn ? '<em class="on">On the car</em>' : owned ? '<em>Owned · tap to fit</em>' : shown ? '<em class="prev">Previewing</em>'
        : open ? '<em class="price">' + G.money(cost) + '</em>' : '<em class="lock">Locked</em>';
      return '<button class="cos' + (worn ? ' worn' : '') + (shown ? ' previewing' : '') + (!owned && !open ? ' locked' : '') + '" data-act="cos" data-car="' + car.id + '" data-kind="' + kind +
        '" data-id="' + c.id + '"' + (!owned && open ? ' data-cost="' + cost + '"' : '') + '>' + art + '<span>' + esc(c.name) +
        (kind === 'kit' ? '<small>' + esc((G.model(car.model).mid && c.blurbMid) || c.blurb) + '</small>' : '')   // a mid-engined car has its own versions of some kits + '</span>' + foot + '</button>';
    }
    /* The looks of one car, for the Garage panel: tap what you own to fit it, anything else to preview it on the car. */
    function looksHtml(car) {
      /* Free items, then one group per tier: its bonus, its price and whether this car has it. */
      const sec = (title, note, kind, list, cls) => {
        const grid = (items) => '<div class="cos-grid ' + cls + '">' + items.map((c) => cosTile(car, kind, c)).join('') + '</div>';
        const best = G.bestTier(car, kind);
        let h = '<h3>' + title + '<small class="delta">' + (best ? tw('style', '+' + Math.round(best.style * 100) + '% style') + ' from ' + esc(best.name) : 'no bonus yet') + '</small></h3><p class="note">' + note + '</p>' +
          grid(list.filter((c) => !c.tier));
        D.COSMETIC_TIERS[kind].forEach((t) => {
          const open = G.rank(state).index >= t.rank, has = G.tierOwned(car, kind, t.id);
          const price = G.money(G.cosmeticCost(kind, list.find((c) => c.tier === t.id).id, car.model));
          h += '<div class="tier-head' + (open ? '' : ' locked') + (best === t ? ' best' : '') + '"><b>' + esc(t.name) + '</b><span class="delta">' + tw('style', '+' + Math.round(t.style * 100) + '% style') +
            (open && (!best || t.style > best.style) ? gainTag('cos|' + car.id + '|' + kind + '|' + list.find((c) => c.tier === t.id).id, true) : '') + '</span><small>' +
            (has ? (best === t ? 'Owned · active' : 'Owned') : open ? price + ' each' : 'Rank ' + t.rank + ' · ' + D.RANKS[t.rank].name) + '</small></div>' +
            grid(list.filter((c) => c.tier === t.id));
        });
        return h;
      };
      return '<div class="row"><button class="ghost" data-act="looks-back">&lsaquo; Back to the car</button></div>' + previewBar(car) +
        '<h3>' + esc(G.model(car.model).name) + ' looks · ' + tw('style', '+' +
        Math.round((G.looksMult(car) - 1) * 100) + '% style') + '</h3><p class="note">Tap to preview. Each category gives the bonus of the <b>best tier owned</b>. ' +
        'For this car only; street cred rank unlocks tiers.</p>' + rankBar() +
        sec('Paint', 'A new colour for the body.', 'paint', D.PAINTS, 'small') +
        sec('Rims', 'Spokes, dishes and mesh.', 'rims', D.RIMS, '') +
        sec('Body kit', 'Lips, skirts, arches and wings.', 'kit', D.KITS, 'wide') +
        sec('Underglow', 'A coloured light under the car.', 'glow', D.GLOWS, 'small');
    }
    /* What is being previewed on this car, with its Buy (or Trade up) button and a cross to take it off. Sticky at the panel's top. */
    function previewBar(car) {
      if (!preview || preview.car !== car.id) return '';
      if (preview.trade) {
        const m = G.model(preview.trade);
        if (car.mine) return '<div class="preview-bar"><div><small>Previewing</small><b>' + esc(m.name) + '</b><small>' + myNextTag(car, m.id) + '</small></div>' +
          buy('Buy', G.myCarCost(state, m.id), 'buy-mine', { car: car.id, model: m.id }, 'alt') + '<button class="x" data-act="preview-off" aria-label="Stop previewing">&times;</button></div>';
        return '<div class="preview-bar"><div><small>Previewing</small><b>' + esc(m.name) + '</b><small>' + tradeTag(car, m.id) + '</small></div>' +
          buy('Trade up', G.carCost(state, m.id), 'trade', { car: car.id, model: m.id }, 'alt') + '<button class="x" data-act="preview-off" aria-label="Stop previewing">&times;</button></div>';
      }
      const c = G.cosmetic(preview.kind, preview.id), open = G.cosmeticUnlocked(state, preview.kind, preview.id);
      return '<div class="preview-bar"><div><small>Previewing</small><b>' + esc(c.name) + '</b>' + (c.style ? '<small>' + tw('style', '+' + Math.round(c.style * 100) + '% style') + ' tier</small>' : '') + '</div>' +
        (open ? buy('Buy', G.cosmeticCost(preview.kind, preview.id, car.model), 'cos-buy', { car: car.id, kind: preview.kind, id: preview.id })
          : '<span class="tag off">Rank ' + c.rank + '</span>') +
        '<button class="x" data-act="preview-off" aria-label="Stop previewing">&times;</button></div>';
    }

    /* ---------- Drift mode: Street maps, or the Track of any venue owned ---------- */
    const trackKey = (id) => 'track:' + id;
    const bestLine = (key) => {
      const b = state.street.best[key];
      return b ? 'Best ' + b.score.toLocaleString('en-US') + ' pts · ' + (b.dist / 1000).toFixed(2) + ' km' : 'Not driven yet';
    };
    const unlockText = (u) => [u.rank != null ? 'Rank ' + u.rank + ' · ' + D.RANKS[u.rank].name : '',
      u.place != null ? 'Own ' + ((D.VENUES.find((v) => v.id === u.place) || {}).name || u.place) : ''].filter(Boolean).join(' · ');
    function driftMap() {   // what the menu has chosen, as touge.start wants it
      if (drift.kind === 'track') {
        const n = D.VENUES.findIndex((v) => v.id === drift.track);
        return { kind: 'track', id: G.ownsPlace(state, n) ? drift.track : G.place(state).id };
      }
      return { kind: 'street', id: G.streetMapOpen(state, drift.street) ? drift.street : D.STREET_MAPS[0].id };
    }
    function mapName(key) {
      if (key.indexOf('track:') === 0) { const v = D.VENUES.find((x) => trackKey(x.id) === key); return v ? v.name + ' track' : 'Track'; }
      const m = D.STREET_MAPS.find((x) => x.id === key);
      return m ? m.name : 'Street';
    }
    function tougeMenu() {
      const sel = driftMap(), track = sel.kind === 'track';
      let h = '<h2>Drift</h2>' + (testKm ? '<p class="note"><b>Testing: this run starts at ' + testKm + ' km.</b></p>' : '') + '<p class="note">Slide a finger to steer. Stay sideways to build the multiplier. ' +
        (T.MAX_HITS === 1 ? 'Touching a barrier ends the run' : 'Barrier touch number ' + T.MAX_HITS + ' ends the run') +
        '; you keep what you scored.</p><p class="note"><b>Pay rises every km:</b> x' + T.PAY_PER_KM[0] + ' in the first, up to x' +
        T.PAY_PER_KM[T.PAY_PER_KM.length - 1] + ' from km ' + T.PAY_PER_KM.length + '. Aim for about ' + G.place(state).bar + ' km here.</p>' +
        '<div class="seg"><button data-act="drift-kind" data-kind="street" aria-pressed="' + !track + '">Street</button>' +
        '<button data-act="drift-kind" data-kind="track" aria-pressed="' + track + '">Track</button></div><div class="list">';
      if (track) {
        D.VENUES.forEach((v, n) => {
          if (!G.ownsPlace(state, n)) { h += '<div class="pick locked"><span><strong>' + esc(v.name) + '</strong><small>Buy this venue to drive its track</small></span><em>Not owned</em></div>'; return; }
          h += '<button class="pick' + (v.id === sel.id ? ' current' : '') + '" data-act="drift-map" data-map="' + v.id + '"><span><strong>' + esc(v.name) + '</strong><small>' +
            bestLine(trackKey(v.id)) + '</small></span><em>' + (DT.tracks.trace(v.id).length * D.TRACK_SCALE / 1000).toFixed(2) + ' km lap</em></button>';
        });
      } else {
        D.STREET_MAPS.forEach((m) => {
          if (!G.streetMapOpen(state, m.id)) { h += '<div class="pick locked"><span><strong>' + esc(m.name) + '</strong><small>' + esc(unlockText(m.unlock)) + '</small></span><em>Locked</em></div>'; return; }
          h += '<button class="pick' + (m.id === sel.id ? ' current' : '') + '" data-act="drift-map" data-map="' + m.id + '"><span><strong>' + esc(m.name) + '</strong><small>' +
            bestLine(m.id) + '</small></span><em>Endless</em></button>';
        });
      }
      h += '</div><p class="note">' + (track ? 'Lap the drift track of a venue you own, at full size. The laps never end and the pace rises every kilometre.'
        : esc((D.STREET_MAPS.find((m) => m.id === sel.id) || {}).blurb || '')) + '</p>' + rankBar() +
        '<h3>Pick a car to start</h3><div class="list">';
      const bar = (name, v) => '<span class="rate"><label>' + name + '</label><i><b style="width:' + Math.round(6 + 94 * v) + '%"></b></i></span>';
      G.myCars(state).forEach((c) => {   // only your own cars: you drive them
        const s = C.carSetup(state, c), r = C.bars(s), far = (c.best || {})[sel.id] || 0;
        h += '<button class="pick car-pick" data-act="touge-go" data-car="' + c.id + '"><span><strong><i class="swatch" style="background:' + c.color + '"></i> ' +
          esc(G.model(c.model).name) + '</strong><small>' + (state.cars[0] === c ? 'Racing in pit 1' : 'In your garage') + ' · ' + (far ? 'best ' + (far / 1000).toFixed(2) + ' km' : 'no run here yet') + '</small>' +
          '<span class="rates">' + bar('Power', r.power) + bar('Control', r.control) + '</span></span><em>score x' + s.bonus.toFixed(2) + '</em></button>';
      });
      showModal(h + '</div><button class="ghost wide" data-act="close">Not now</button>');
    }
    /* What each kilometre of a run paid, as small bars: the money is far down the road. */
    /* The end of a run: the cash, distance and points, then the street cred it earned, on the rank bar. */
    function showTougeResult(res) {
      const row = (a, b) => '<div><span>' + a + '</span><b>' + b + '</b></div>';
      const best = (on) => (on ? ' <span class="rarity" style="--r:var(--accent)">New best</span>' : '');
      const r0 = res.rank.before, r1 = res.rank.after, up = r1.index > r0.index;
      const KIND = { paint: 'paint', rims: 'rims', kit: 'kit', glow: 'glow' };
      const unlock = up ? '<div class="unlock"><small>New rank</small><b>' + esc(r1.name) + '</b>' +
        (res.rank.unlocked.length ? '<div class="chips">' + res.rank.unlocked.map((u) => '<span class="chip-unlock" data-kind="' + KIND[u.kind] + '">' + esc(u.tier.name) +
          ' · ' + tw('style', '+' + Math.round(u.tier.style * 100) + '% style') + '</span>').join('') + '</div>' +
          (state.cars.length ? '<button class="ghost" data-act="touge-customise">Customise</button>' : '') : '') + '</div>' : '';
      // the bar starts as it was before the run; credBar() then grows it to now (over a rank-up, to the end first)
      showModal('<div class="reveal away"><small>' + esc(mapName(res.map)) + ' · ' + (res.out ? 'hit the barrier' : 'run banked') + '</small><h2>' + G.money(res.cash, 1) + '</h2>' +
        '<div class="result-rows">' + row('Distance' + best(res.bestDist), (res.dist / 1000).toFixed(2) + ' km') +
        row('Points' + best(res.bestScore), res.score.toLocaleString('en-US')) + '</div>' +
        '<div class="cred-gain"><b>+' + res.cred.toLocaleString('en-US') + '</b><span>street cred</span></div>' +
        '<div class="rankbar cred-bar"><div><b data-rank-name>Rank ' + r0.index + ' · ' + esc(r0.name) + ' · driver Lv ' + (r0.index + 1) + '</b><small data-rank-count></small></div>' +
        '<i><b class="was" style="width:' + Math.round(r0.progress * 100) + '%"></b><b class="gain" style="left:' + Math.round(r0.progress * 100) + '%;width:0"></b></i></div>' +
        unlock +
        '<button class="buy wide" data-act="touge-again">Go again</button><button class="ghost wide" data-act="touge-menu">Change map or car</button>' +
        '<button class="ghost wide" data-act="touge-exit">Back to the venue</button></div>');
      credBar(res);
      sfx('result', { delay: 0.15 });
    }
    /* Grow the rank bar from before the run to now: the part this run added in a brighter colour. Over a rank-up the
       bar fills to the end and flashes, then starts again from empty for the new rank. */
    function credBar(res) {
      const card = el.modal.querySelector('.cred-bar');
      if (!card) return;
      const was = card.querySelector('.was'), gain = card.querySelector('.gain'), name = card.querySelector('[data-rank-name]'), count = card.querySelector('[data-rank-count]');
      const r0 = res.rank.before, r1 = res.rank.after, up = r1.index > r0.index;
      const label = (r) => (r.next ? Math.floor(r.cred).toLocaleString('en-US') + ' / ' + r.next.cred.toLocaleString('en-US') + ' street cred' : 'Top rank · ' + Math.floor(r.cred).toLocaleString('en-US') + ' street cred');
      const grow = (from, to) => { gain.style.left = from * 100 + '%'; requestAnimationFrame(() => { gain.style.width = Math.max(0, to - from) * 100 + '%'; }); };
      count.textContent = label(up ? { cred: D.RANKS[r1.index].cred, next: D.RANKS[r0.index + 1] } : r1);
      setTimeout(() => {
        if (!up) { grow(r0.progress, r1.progress); count.textContent = label(r1); return; }
        grow(r0.progress, 1);
        setTimeout(() => {
          if (!card.isConnected) return;
          card.classList.add('flash');
          sfx('rank');
          name.textContent = 'Rank ' + r1.index + ' · ' + r1.name + ' · driver Lv ' + (r1.index + 1);
          count.textContent = label(r1);
          gain.style.transition = 'none'; gain.style.width = '0'; was.style.width = '0';
          void gain.offsetWidth; gain.style.transition = '';
          grow(0, r1.progress);
        }, 750);
      }, 250);
    }
    function showAway(info) {
      showModal('<div class="reveal away"><small>While you were away</small><h2>' + G.money(info.cash) + '</h2><p class="note">The team kept drifting for ' +
        G.duration(info.paidSeconds) + (info.seconds > info.paidSeconds ? ' (the crowd goes home after ' + G.duration(D.OFFLINE_CAP) + ')' : '') +
        (info.levelUps ? '. ' + info.levelUps + (info.levelUps === 1 ? ' driver' : ' drivers') + ' levelled up' : '') +
        '.</p><button class="buy wide" data-act="close" data-snd="collect">Collect</button></div>');
    }

    /* ---------- Clicks ---------- */
    function sign(i, retireId) {
      const res = G.signProspect(state, i, retireId);
      if (!res) return false;
      driverReveal(res);
      return true;
    }
    function onAct(b) {
      const a = b.dataset.act, carId = +b.dataset.car, driverId = +b.dataset.driver, i = +b.dataset.i;
      const racingBefore = state.cars[0];   // a purchase can make another of your cars the best, which then races
      let changed = false;
      snd = b.dataset.snd || (a === 'close' ? 'close' : 'tap');
      if (a === 'toggle-car') { openCar = openCar === carId ? null : carId; render(); return; }
      if (a === 'close') { testKm = 0; closeModal(); return; }
      if (a === 'pick-driver') { pickDriver(carId); return; }
      if (a === 'pick-car') { if (state.cars.length) pickCar(driverId); return; }
      if (a === 'view-tryout') { armed = ''; viewTryout(); return; }
      if (a === 'bubble') { popBubbleNow(); return; }
      if (a === 'recenter') { if (tab === 'garage') garage.resetView(); else world.resetView(); return; }
      if (a === 'gpit' || a === 'gpit-to') { preview = null; garage.setPit(a === 'gpit' ? garage.pit() + +b.dataset.dir : +b.dataset.i); el.body.scrollTop = 0; render(); return; }
      if (a === 'need-car') {   // the Garage, on the empty pit's page
        if (tab !== 'garage') openTab('garage');
        const k = garage.pages().findIndex((p) => p.kind === 'empty');
        if (k >= 0) { garage.setPit(k); preview = null; el.body.scrollTop = 0; render(); }
        return;
      }
      if (a === 'need-mech') {   // the Team tab, at the crew card, its Hire button pulsing
        if (tab !== 'team') openTab('team');
        const card = el.body.querySelector('h3.section');
        if (card) el.body.scrollTop = card.offsetTop - 8;
        const hire = el.body.querySelector('[data-act=hire]');
        if (hire) { hire.classList.remove('pulse'); void hire.offsetWidth; hire.classList.add('pulse'); }
        return;
      }
      if (a === 'need-driver') { if (tab !== 'team') openTab('team'); else el.body.scrollTop = 0; pulseTryout(); return; }
      if (a === 'menu') { armed = ''; showMenu(); return; }
      if (a === 'test-cash') { G.earn(state, 5e14); actions.changed(); toast('Added $500T.'); return; }
      if (a === 'mute') { G.setAudio(state, 'mute', !G.audioSettings(state).mute); DT.audio.apply(); actions.changed(); showMenu(); return; }
      if (a === 'test-toggle') { state.settings.tools = !state.settings.tools; actions.changed(); showMenu(); return; }
      if (a === 'test-pits') { G.testFillPits(state, Math.random); actions.changed(); if (tab) render(); toast('Every pit running a ' + G.model(state.cars[0].model).name + ' with a driver.'); return; }
      if (a === 'test-venues') { G.testUnlockVenues(state); actions.changed(); if (tab) render(); toast('Every venue is yours. Move the team from the Venue tab.'); return; }
      if (a === 'test-tryout') {
        if (!G.testLegendaryTryout(state, Date.now(), Math.random)) { toast('Finish the open tryout first.'); viewTryout(); return; }
        actions.changed(); viewTryout(); return;
      }
      if (a === 'test-time') { const info = G.testSkipTime(state, 3600); actions.changed(); actions.showAway(info); return; }
      if (a === 'test-km') { testKm = 5; tougeMenu(); return; }
      if (a === 'test-parts-max' || a === 'test-parts-stock') {   // to compare a stock car and a built one in Drift mode
        const n = a === 'test-parts-max' ? D.PART_MAX : 0;
        G.myCars(state).forEach((c) => D.PARTS.forEach((p) => (c.parts[p.id] = n)));
        actions.changed(); if (tab) render(); toast(n ? 'Every part on your cars is at its top stage.' : 'Your cars are back on stock parts.'); return;
      }
      if (a === 'test-venue') {   // every upgrade line at the venue the team is at, to its top level
        D.VENUE.forEach((v) => (state.venue[v.id] = v.max));
        actions.changed(); if (tab) render();
        toast(G.place(state).name + ' fully built: every upgrade at its top level.');
        return;
      }
      if (a === 'test-cred') {
        const top = D.RANKS[D.RANKS.length - 1];
        G.addCred(state, Math.max(0, top.cred - state.street.cred));
        actions.changed(); if (tab) render(); toast('Street cred maxed: ' + top.name + '. Every cosmetic is on sale.');
        return;
      }
      if (a === 'style') { gMode = 'looks'; preview = null; el.body.scrollTop = 0; render(); return; }
      if (a === 'looks-back') { gMode = 'car'; preview = null; el.body.scrollTop = 0; render(); return; }
      if (a === 'cos') {   // own it: fit it; otherwise: show it on the car, with a Buy button
        const kind = b.dataset.kind, id = b.dataset.id, car = G.getCar(state, carId);
        if (!car || car[kind] === id) { preview = null; render(); return; }
        if (G.ownsCosmetic(car, kind, id)) { preview = null; if (G.applyCosmetic(state, carId, kind, id)) { snd = 'fit'; actions.changed(); } }
        else preview = { car: carId, kind, id };
        render();
        return;
      }
      if (a === 'cos-buy') {
        if (G.buyCosmetic(state, carId, b.dataset.kind, b.dataset.id)) { snd = b.dataset.kind === 'paint' ? 'paint' : 'buy'; preview = null; autoToast(racingBefore); actions.changed(); render(); }
        else { snd = 'deny'; b.classList.remove('shake'); void b.offsetWidth; b.classList.add('shake'); }
        return;
      }
      if (a === 'preview-off') { preview = null; render(); return; }
      if (a === 'my-pick') { myPick = carId; preview = null; render(); return; }
      if (a === 'trade-preview') { preview = { car: carId, trade: b.dataset.model }; el.body.scrollTop = 0; render(); return; }
      if (a === 'touge-menu') {
        if (actions.tougeActive()) { actions.tougeExit(); shownCash = -1; if (tab) render(); layout(true); }   // from a result: leave the run first
        if (!drift.track) drift.track = G.place(state).id;
        tougeMenu(); return;
      }
      if (a === 'drift-kind') { drift.kind = b.dataset.kind === 'track' ? 'track' : 'street'; if (!drift.track) drift.track = G.place(state).id; tougeMenu(); return; }
      if (a === 'drift-map') { drift[drift.kind] = b.dataset.map; tougeMenu(); return; }
      if (a === 'touge-go') { const where = driftMap(), km = testKm; testKm = 0; closeModal(); actions.tougeStart(carId, where, km); return; }
      if (a === 'touge-again') { closeModal(); actions.tougeAgain(); return; }
      if (a === 'touge-quit') { actions.tougeQuit(); return; }
      if (a === 'touge-customise') {   // leave Drift mode, then open the first car's looks
        closeModal(); actions.tougeExit(); shownCash = -1;
        if (tab !== 'garage') openTab('garage');
        gMode = 'looks'; preview = null; el.body.scrollTop = 0; render(); layout(true);
        return;
      }
      if (a === 'touge-exit') { closeModal(); actions.tougeExit(); shownCash = -1; if (tab) render(); layout(true); return; }
      if (a === 'reset') {
        if (armed !== 'reset') { armed = 'reset'; showMenu(); return; }
        actions.reset(); afterReset(); return;
      }
      if (a === 'part') changed = G.buyPart(state, carId, b.dataset.part);
      else if (a === 'trade') { changed = G.tradeCar(state, carId, b.dataset.model); if (changed) preview = null; }
      else if (a === 'buy-mine') {
        const c = G.buyMyCar(state, b.dataset.model); changed = !!c;
        if (c) { preview = null; myPick = c.id; toast('The ' + G.model(c.model).name + ' is in your garage. ' + (state.myHand ? 'Race it from its page.' : 'It races once it has the most style.')); }
      }
      else if (a === 'race-mine') {   // a car with less style than your best: ask first
        const car = G.getCar(state, carId), best = G.bestMyCar(state);
        if (car && best && car !== best && G.carStyle(state, car) < G.carStyle(state, best) * (1 - 1e-9)) { snd = 'warn'; confirmWeaker(car, best); return; }
        changed = G.raceMyCar(state, carId); if (changed) myPick = null;
      }
      else if (a === 'race-mine-yes') { closeModal(); changed = G.raceMyCar(state, carId); if (changed) myPick = null; }
      else if (a === 'buy-car') { changed = G.buyCar(state, b.dataset.model); if (changed) openCar = state.cars[state.cars.length - 1].id; }
      else if (a === 'slot') changed = G.buySlot(state);
      else if (a === 'buy-place') { changed = G.buyPlace(state); if (changed) toast(G.bestPlace(state).name + ' bought. Move the team when you are ready.'); }
      else if (a === 'move-place') {
        changed = G.movePlace(state, +b.dataset.place);
        if (changed) { el.body.scrollTop = 0; toast('Welcome to the ' + G.place(state).name + '.'); }
      }
      else if (a === 'venue') {
        const was = G.venueProgress(state.venue).done;
        changed = G.buyVenue(state, b.dataset.id);
        const p = G.venueProgress(state.venue);
        if (changed && was < p.total && p.done >= p.total) snd = 'venuemax';   // the last upgrade: the venue is fully built
        else if (changed) snd = 'buy';
      }
      else if (a === 'hire') changed = G.hireMech(state);
      else if (a === 'train') changed = G.trainMech(state);
      else if (a === 'release') { snd = 'warn'; confirmRelease(driverId); return; }
      else if (a === 'release-yes') {
        const r = G.releaseDriver(state, driverId);
        closeModal();
        if (r) { changed = true; toast(r.driver.name + ' has left the team.' + (r.replacement ? ' ' + r.replacement.name + ' takes the seat.' : r.car ? ' A car stands empty.' : '')); }
      }
      else if (a === 'assign') { changed = G.assignDriver(state, carId, driverId); closeModal(); }
      else if (a === 'tryout') { changed = G.holdTryout(state, Date.now(), Math.random); if (changed) viewTryout(); }
      else if (a === 'sign') { if (G.rosterFull(state)) { pickRetiree(i); return; } changed = sign(i); }
      else if (a === 'sign-over') changed = sign(i, driverId);
      else if (a === 'dismiss') {
        if (armed !== 'dismiss') { armed = 'dismiss'; viewTryout(); return; }
        changed = G.dismissProspects(state); closeModal();
      }
      if (changed && a !== 'race-mine' && a !== 'race-mine-yes') autoToast(racingBefore);
      if (changed && snd === 'tap') snd = BUY_SOUND[a] || 'buy';
      if (changed) { actions.changed(); render(); }
      else if (b.dataset.cost) { snd = 'deny'; b.classList.remove('shake'); void b.offsetWidth; b.classList.add('shake'); }
    }
    // settings sliders: saved as they move
    document.addEventListener('input', (e) => {
      const t = e.target;
      if (t.dataset && (t.dataset.set === 'music' || t.dataset.set === 'sfx')) {   // the volume sliders: heard as they move
        const v = G.setAudio(state, t.dataset.set, t.value)[t.dataset.set], out = document.getElementById(t.dataset.set + '-val');
        if (out) out.textContent = Math.round(v * 100) + '%';
        DT.audio.apply();
        if (t.dataset.set === 'sfx') sfx('tap');
        actions.changed();
        return;
      }
      if (t.dataset && (t.dataset.set === 'feel-angle' || t.dataset.set === 'feel-swing')) {   // testing: Drift feel on built cars
        const key = t.dataset.set.slice(5), v = G.setFeel(state, key, t.value)[key], out = document.getElementById(t.dataset.set + '-val');
        if (out) out.textContent = Math.round(v * 100) + '%';
        actions.changed();
        return;
      }
      if (!t.dataset || t.dataset.set !== 'steer') return;
      const v = G.setSteerSens(state, t.value), out = document.getElementById('steer-val');
      if (out) out.textContent = Math.round(v * 100) + '%' + (Math.abs(v - 1) < 0.001 ? ' (default)' : '');
      actions.changed();
    });
    document.addEventListener('click', (e) => {
      const t = e.target.closest('[data-tab]');
      if (t) { sfx(tab === t.dataset.tab ? 'close' : 'tap'); openTab(t.dataset.tab); return; }
      if (e.target.closest('#sheet-close')) { sfx('close'); openTab(tab); return; }
      const b = e.target.closest('[data-act]');
      if (!b || b.disabled) return;
      snd = null;
      onAct(b);
      if (snd) sfx(snd.name || snd, snd.opts);
      snd = null;
    });
    root.addEventListener('resize', () => layout(true));

    /* ---------- Pop-ups over the 3D view ---------- */
    const pool = [];
    function popup(x, y, z, text, kind) {
      const p = world.toScreen(x, y, z);
      const n = pool.pop() || document.createElement('div');
      n.className = 'pop ' + kind;
      n.textContent = text;
      n.style.left = p.x + 'px'; n.style.top = p.y + 'px';
      el.popups.appendChild(n);
      setTimeout(() => { n.remove(); pool.push(n); }, 1100);
    }
    let toastT = 0;
    function toast(text) {
      el.toast.textContent = text; el.toast.classList.add('show');
      clearTimeout(toastT);
      toastT = setTimeout(() => el.toast.classList.remove('show'), 2400);
    }
    function levelUp(d) {
      const car = G.carOfDriver(state, d.id), p = car && world.pos(car.id);
      if (p) popup(p.x, 5, p.z, 'Level ' + d.level + '!', 'good');
      toast(d.name + ' reached level ' + d.level + (d.level >= G.levelCap(d) ? ', their top level.' : '.'));
      sfx('levelup');
      if (tab) render();
    }
    const marks = new Map();
    function drawIndicators() {
      const seen = new Set();
      world.indicators().forEach((it) => {
        let n = marks.get(it.id);
        if (!n) { n = document.createElement('div'); n.innerHTML = '<i></i>'; el.popups.appendChild(n); marks.set(it.id, n); }
        n.className = 'fix' + (it.repairing ? ' on' : '');
        n.style.left = it.x + 'px'; n.style.top = it.y + 'px';
        n.style.setProperty('--p', Math.round(it.p * 100) + '%');
        seen.add(it.id);
      });
      marks.forEach((n, id) => { if (!seen.has(id)) { n.remove(); marks.delete(id); } });
    }

    /* "Needs a driver" bubbles over empty cars; a tap opens the Team tab at the tryout. */
    const seats = new Map();
    const HELMET = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3a9 9 0 0 1 9 9v5a2 2 0 0 1-2 2h-8a8 8 0 0 1-8-8 8 8 0 0 1 9-8zm1 8v3.500h6V12a7 7 0 0 0-.100-1z"/></svg>';
    function drawSeats() {
      const seen = new Set();
      world.emptySeats().forEach((it) => {
        let n = seats.get(it.id);
        if (!n) {
          n = document.createElement('button');
          n.className = 'need-driver'; n.dataset.act = 'need-driver';
          n.innerHTML = HELMET + '<span>Needs a driver</span>';
          el.popups.appendChild(n); seats.set(it.id, n);
        }
        // keep the bubble on screen; its pointer still aims at the car
        const half = n.offsetWidth / 2, W = el.popups.clientWidth, x = Math.max(half + 6, Math.min(W - half - 6, it.x));
        n.style.left = x + 'px'; n.style.top = it.y + 'px';
        n.style.setProperty('--ax', Math.max(-half + 12, Math.min(half - 12, it.x - x)) + 'px');
        seen.add(it.id);
      });
      // "Needs a car" over every opened pit without one; a tap opens the Garage at that pit
      world.emptyPits().forEach((it) => {
        let n = seats.get(it.id);
        if (!n) {
          n = document.createElement('button');
          n.className = 'need-driver need-car'; n.dataset.act = 'need-car';
          n.innerHTML = CAR + '<span>Needs a car</span>';
          el.popups.appendChild(n); seats.set(it.id, n);
        }
        const half = n.offsetWidth / 2, W = el.popups.clientWidth, x = Math.max(half + 6, Math.min(W - half - 6, it.x));
        n.style.left = x + 'px'; n.style.top = it.y + 'px';
        n.style.setProperty('--ax', Math.max(-half + 12, Math.min(half - 12, it.x - x)) + 'px');
        seen.add(it.id);
      });
      // "Needs a mechanic" over every pit whose car has its driver but no mechanic of its own; a tap opens the crew card
      const needMech = world.pitsNeedingMechanic();
      needMech.forEach((it) => {
        let n = seats.get(it.id);
        if (!n) {
          n = document.createElement('button');
          n.className = 'need-driver need-mech'; n.dataset.act = 'need-mech';
          n.innerHTML = WRENCH + '<span>Needs a mechanic</span>';
          el.popups.appendChild(n); seats.set(it.id, n);
        }
        const half = n.offsetWidth / 2, W = el.popups.clientWidth, x = Math.max(half + 6, Math.min(W - half - 6, it.x));
        n.style.left = x + 'px'; n.style.top = it.y + 'px';
        n.style.setProperty('--ax', Math.max(-half + 12, Math.min(half - 12, it.x - x)) + 'px');
        seen.add(it.id);
      });
      seats.forEach((n, id) => { if (!seen.has(id)) { n.remove(); seats.delete(id); } });
      const empty = state.cars.some((c) => c.driver == null) || needMech.length > 0, noCar = state.cars.length < state.slots;
      if (teamBtn.classList.contains('alert') !== empty) teamBtn.classList.toggle('alert', empty);
      if (garageBtn.classList.contains('alert') !== noCar) garageBtn.classList.toggle('alert', noCar);
    }
    const teamBtn = el.tabs.querySelector('[data-tab=team]'), garageBtn = el.tabs.querySelector('[data-tab=garage]');
    const WRENCH = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M21.7 6.3a5.5 5.5 0 0 1-7.4 6.6l-7.8 7.8a2.1 2.1 0 0 1-3-3l7.8-7.8a5.5 5.5 0 0 1 6.6-7.4l-3.4 3.4.8 2.6 2.6.8z"/></svg>';
    const CAR = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 11l1.6-4.2A2 2 0 0 1 8.5 5.5h7a2 2 0 0 1 1.9 1.3L19 11h.5A1.5 1.5 0 0 1 21 12.5V16a1 1 0 0 1-1 1h-1a2 2 0 0 1-4 0H9a2 2 0 0 1-4 0H4a1 1 0 0 1-1-1v-3.5A1.5 1.5 0 0 1 4.5 11zm2.2 0h9.6l-1.1-3H8.3z"/></svg>';
    /* Draw the eye to the tryout card's action for a moment. */
    function pulseTryout() {
      const t = el.body.querySelector('[data-tryout-card] .buy, [data-tryout-card] .wait');
      if (!t) return;
      t.classList.remove('pulse'); void t.offsetWidth; t.classList.add('pulse');
    }

    /* ---------- Tap bubbles ---------- */
    const SPOTS = { wave: [-21, 8, 2], meet: [0, 10, -6] };   // where the crowd and meet bubbles rise from; a perfect-drift one follows a car
    let bubbleIn = G.bubbleGap(null, state), bubbleNow = null;
    const fxEl = document.createElement('div');
    fxEl.id = 'fx';
    el.hud.appendChild(fxEl);
    function bubblePoint(b) {
      if (b.id === 'perfect') { const p = world.pos(b.car); return p ? [p.x, 6, p.z] : null; }
      const sp = SPOTS[b.id], k = world.footprint ? world.footprint() : 1;   // the spots spread out with a bigger venue
      return sp && [sp[0] * k, sp[1], sp[2] * k];
    }
    function spawnBubble(id) {
      const ids = world.runningIds();
      if (!G.bubble(id) || (id === 'perfect' && !ids.length)) return false;
      dropBubble();
      const node = document.createElement('button');
      node.className = 'bubble ' + id;
      node.dataset.act = 'bubble';
      node.setAttribute('aria-label', G.bubble(id).name);
      node.innerHTML = '<i></i><b>' + (id === 'perfect' ? '$' : id === 'wave' ? 'Wave' : 'Tandem') + '</b>';
      el.popups.appendChild(node);
      bubbleNow = { id, node, left: D.BUBBLE_LIFE, car: ids[Math.floor(Math.random() * ids.length)] };
      sfx('bubble');
      return true;
    }
    function dropBubble() { if (bubbleNow) { bubbleNow.node.remove(); bubbleNow = null; } }
    function popBubbleNow() {
      const b = bubbleNow;
      if (!b) return;
      const def = G.bubble(b.id), at = bubblePoint(b) || [0, 6, 0];
      const cash = G.popBubble(state, b.id);
      snd = def.time ? 'boost' : 'coin';
      popup(at[0], at[1], at[2], cash ? '+' + G.money(cash, 1) : def.name + '!', 'good big');
      if (def.time) toast(def.id === 'meet' ? 'Tandem! The cars line up in a train and cash is doubled for ' + def.time + ' s.'
        : 'Crowd wave: the crowd cheers twice as much for ' + def.time + ' s.');
      dropBubble();
      actions.changed();
    }
    function bubbles(dt) {
      // effect chips under the money bar
      const key = state.fx.map((f) => f.id + Math.ceil(f.left)).join(',');
      if (key !== fxEl.dataset.key) {
        fxEl.dataset.key = key;
        fxEl.innerHTML = state.fx.map((f) => '<span class="' + f.id + '">' + G.bubble(f.id).name + ' ' + G.clock(f.left) + '</span>').join('');
      }
      if (!bubbleNow) {
        bubbleIn -= dt;
        if (bubbleIn > 0) return;
        bubbleIn = G.bubbleGap(null, state);
        if (!spawnBubble(G.rollBubble(state))) return;
      }
      const b = bubbleNow, at = bubblePoint(b);
      b.left -= dt;
      if (b.left <= 0 || !at) { dropBubble(); return; }
      const p = world.toScreen(at[0], at[1], at[2]);
      b.node.style.left = p.x + 'px'; b.node.style.top = p.y + 'px';
      b.node.classList.toggle('going', b.left < 2.5);
    }

    /* ---------- Per-frame ---------- */
    let slow = 0, shownCash = -1, gainT = 2;
    function frame(inc, dt) {
      const cash = Math.floor(state.cash);
      if (cash !== shownCash) { shownCash = cash; el.cash.textContent = G.money(state.cash); }
      drawIndicators();
      drawSeats();
      bubbles(dt);
      const hideRecenter = tab === 'garage' ? !garage.moved() : !world.viewMoved();
      const tagOn = tab === 'garage' && !!preview;
      if (el.previewTag.hidden === tagOn) { el.previewTag.hidden = !tagOn; el.previewTag.style.top = insetNow.top + 10 + 'px'; }
      if (el.recenter.hidden !== hideRecenter) el.recenter.hidden = hideRecenter;
      slow -= dt;
      if (slow > 0) return;
      slow = 0.25;
      el.rate.textContent = G.money(inc.cash, 1) + '/s';
      gainT -= 0.25;
      if (gainT <= 0) { gainT = 2; if (tab || !el.modal.hidden) updateGains(); }
      el.meterFill.style.width = Math.min(100, inc.cap ? (inc.style / inc.cap) * 100 : 0) + '%';
      el.meter.classList.toggle('full', inc.full);
      el.meterText.textContent = inc.full ? 'Crowd full · Build Grandstands and Lighting'
        : G.fmt(inc.style, 1) + ' style/s · crowd cheers up to ' + G.fmt(inc.cap, 1);
      refresh();
    }

    layout(true);
    /* A swipe left or right on the Garage panel switches pits. */
    let swipe = null;
    el.body.addEventListener('pointerdown', (e) => { if (tab === 'garage') swipe = { x: e.clientX, y: e.clientY, t: performance.now() }; });
    el.body.addEventListener('pointerup', (e) => {
      if (!swipe || tab !== 'garage') return;
      const dx = e.clientX - swipe.x, dy = e.clientY - swipe.y, quick = performance.now() - swipe.t < 700;
      swipe = null;
      if (quick && Math.abs(dx) > 60 && Math.abs(dx) > Math.abs(dy) * 1.6) { preview = null; garage.setPit(garage.pit() + (dx < 0 ? 1 : -1)); el.body.scrollTop = 0; render(); }
    });
    el.body.addEventListener('pointercancel', () => { swipe = null; });

    if (state.loadSwap) setTimeout(() => autoToast(null), 800);   // loading a save put your best car in pit 1

    return { spawnBubble, frame, render, popup, toast, showAway, showTougeResult, levelUp, layout, openTab, pitCar, isOpen: () => tab,
      insets: () => insetNow, carLook };
  }

  DT.UI = UI;
})(window);
