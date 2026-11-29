/* Pacing check: a simple player plays for an hour and we count how often they buy something.
   Run: node tools/sim.js [minutes=60] [seed=1] [--active=5 | --bar]
   The player always saves for whatever pays itself back fastest (looks included), holds a tryout when one is ready
   and cheap next to their cash, and signs a prospect when they beat the weakest driver. With --bar they also drift:
   a run every RUN_EVERY seconds at the venue's bar distance, which earns its street cred. */
require('../src/data.js');
require('../src/game.js');
const { data: D, game: G } = globalThis.DT;

const minutes = +process.argv[2] || 60, seed = +process.argv[3] || 1;
// --active=N: the player also goes Street Drifting, which pays N times the venue's income on top of it
const fixedActive = +((process.argv.find((a) => a.startsWith('--active=')) || '=0').split('=')[1]);
/* --bar: the player drifts, with an average run of each venue's `bar` kilometres. What such a run is worth next to
   the old flat pay (where a run paid ACTIVE_REF times the venue's income) comes from the pay rates and a model of
   points per kilometre measured from the test drivers (it grows as the multiplier cap rises). */
const ACTIVE_REF = 5, POINTS_PER_KM = [1, 1.41, 1.91, 2.6, 3.2, 3.8, 4.4, 5, 5.6, 6.2];
const OLD_PAY = 1 / 60, OLD_CLEAN_KM = 0.2;
function payVsOld(km) {
  let now = 0, old = 0;
  for (let k = 0; k < km; k++) {
    const w = POINTS_PER_KM[Math.min(k, POINTS_PER_KM.length - 1)];
    now += w * D.TOUGE.PAY_PER_KM[Math.min(k, D.TOUGE.PAY_PER_KM.length - 1)] / D.TOUGE.POINTS_PER_SECOND;
    old += w * (1 + OLD_CLEAN_KM) * OLD_PAY;
  }
  return now / old;
}
const useBar = process.argv.includes('--bar');
const activeAt = (s) => (useBar ? ACTIVE_REF * payVsOld(G.place(s).bar || 3) : fixedActive);
if (useBar) console.log('Drift pay at each venue\'s bar, as times venue income: ' + D.VENUES.map((v) => v.name + ' ' + v.bar + ' km x' + (ACTIVE_REF * payVsOld(v.bar)).toFixed(1)).join(', '));
const rng = G.seeded(seed);
/* Street cred: a Drift run every RUN_EVERY seconds at the venue's bar distance, paid as the game pays a run's distance
   (points are left out). The pace is set so the late ranks arrive from about the end of the Pro Circuit to late on
   the Aircraft Carrier, as the rank table intends. Without --bar the player never drifts and never ranks up. */
const RUN_EVERY = 100, rankAt = [];
const clone = (s) => JSON.parse(JSON.stringify(s));
const potential = (d) => { const c = Object.assign({}, d, { level: G.levelCap(d) }); return G.driverMult(c); };

function candidates(s) {
  const out = [];
  const base = G.expectedIncome(s);
  const consider = (name, cost, apply) => {
    if (!isFinite(cost)) return;
    const t = clone(s);
    t.cash = Infinity;
    if (!apply(t)) return;
    const gain = G.expectedIncome(t) - base;
    if (gain > 1e-9) out.push({ name, cost, payback: cost / gain, apply });
  };
  s.cars.forEach((c) => {
    D.PARTS.forEach((p) => {
      if (c.parts[p.id] < G.partCap(s)) consider(G.model(c.model).name + ' ' + p.name, G.partCost(c, p.id), (t) => G.buyPart(t, c.id, p.id));
    });
    // looks: the cheapest item of the next tier up in each category, if the rank has put it on sale
    [['paint', D.PAINTS], ['rims', D.RIMS], ['kit', D.KITS], ['glow', D.GLOWS]].forEach(([kind, list]) => {
      const have = G.looksBonus(c, kind);
      const item = list.filter((x) => (x.style || 0) > have && G.cosmeticUnlocked(s, kind, x.id)).sort((a, b) => a.style - b.style)[0];
      if (item) consider(G.model(c.model).name + ' ' + kind + ' (' + item.tier + ')', G.cosmeticCost(kind, item.id, c.model), (t) => G.buyCosmetic(t, c.id, kind, item.id));
    });
    if (c.mine) {   // your next car: bought at list price and brought up to this car's part stages; it races once it has the most style
      const nm = G.myNextModel(s);
      if (nm && G.modelUnlocked(s, nm.id)) {
        let parts = 0;
        D.PARTS.forEach((p) => { for (let lv = 0; lv < c.parts[p.id]; lv++) parts += G.partCost({ parts: { [p.id]: lv } }, p.id); });
        consider('your ' + nm.name + ' (+ parts)', G.myCarCost(s, nm.id) + parts, (t) => {
          const mine = G.buyMyCar(t, nm.id);
          if (!mine) return false;
          const was = t.cars[0];
          D.PARTS.forEach((p) => { while (mine.parts[p.id] < was.parts[p.id] && G.buyPart(t, mine.id, p.id)); });
          return true;
        });
      }
      return;
    }
    const next = D.MODELS[G.modelIndex(c.model) + 1];
    if (next) consider('trade to ' + next.name, G.carCost(s, next.id), (t) => G.tradeCar(t, c.id, next.id));
  });
  D.VENUE.forEach((v) => consider(v.name, G.venueCost(s, v.id), (t) => G.buyVenue(t, v.id)));
  if (!G.mechTrainMaxed(s)) consider('mechanic training', G.mechTrainCost(s), (t) => G.trainMech(t));
  consider('hire mechanic', G.mechHireCost(s), (t) => G.hireMech(t));   // one per pit: worth what the pit's slower repairs and stops cost
  if (s.slots < G.maxPits(s) && s.cars.length >= s.slots) {
    const best = s.cars.reduce((m, c) => Math.max(m, G.modelIndex(c.model)), 0);
    const m = D.MODELS[Math.max(0, best - 1)];
    consider('pit + ' + m.name, G.slotCost(s) + G.carCost(s, m.id), (t) => {
      if (!G.buySlot(t) || !G.buyCar(t, m.id)) return false;
      const car = t.cars[t.cars.length - 1];
      if (car.driver == null) {   // assume an average common turns up at the tryout
        t.drivers.push({ id: 9e6, name: 'x', rarity: 'common', skill: 19, control: 19, flair: 19, level: 1, xp: 0, trait: null });
        car.driver = 9e6;
      }
      return true;
    });
  }
  return out.sort((a, b) => a.payback - b.payback);
}

const s = G.newState(0);
let now = 0, buys = [], log = [], target = null;
const builtAt = {};
/* Parts report: at each venue, when the first, half and all of the new stage's parts (a full team's worth) were bought. */
const arrived = { 0: 0 }, partMarks = {};
function trackParts() {
  const p = s.place, stage = D.VENUES[p].stage, need = 6 * G.maxPits(s);
  const have = s.cars.reduce((t, c) => t + D.PARTS.filter((x) => c.parts[x.id] >= stage).length, 0);
  const m = partMarks[p] || (partMarks[p] = {});
  if (have > 0 && m.first == null) m.first = now - arrived[p];
  if (have >= need / 2 && m.half == null) m.half = now - arrived[p];
  if (have >= need && m.all == null) m.all = now - arrived[p];
}
const buckets = new Array(Math.ceil(minutes / 5)).fill(0);
const note = (what) => { buys.push(now); buckets[Math.min(buckets.length - 1, Math.floor(now / 300))]++; log.push([now, what]); };

for (now = 0; now < minutes * 60; now++) {
  G.earn(s, G.expectedIncome(s) * (1 + activeAt(s)));
  if (useBar && now % RUN_EVERY === 0 && now) {
    const r = G.addCred(s, G.credFor((G.place(s).bar || 3) * 1000, 0, 0));
    for (let i = r.before.index + 1; i <= r.after.index; i++) rankAt.push([i, now, G.place(s).name]);
  }
  G.awayXP(s, 1);
  // tryouts
  if (!s.prospects && G.tryoutWait(s, now * 1000) === 0 && (G.needsDriver(s) || G.tryoutCost(s) < s.cash * 0.25) && G.holdTryout(s, now * 1000, rng)) {
    const best = s.prospects.map((p, i) => [potential(p), i]).sort((a, b) => b[0] - a[0])[0];
    const weakest = s.drivers.slice().sort((a, b) => potential(a) - potential(b))[0];
    if (!G.rosterFull(s)) { G.signProspect(s, best[1]); note('tryout: signed'); }
    else if (best[0] > potential(weakest) * 1.15) { G.signProspect(s, best[1], weakest.id); note('tryout: replaced'); }
    else { G.dismissProspects(s); note('tryout: none'); }
    target = null;
  }
  // a fully built venue: every upgrade at its top level, every pit running the best car on sale there
  const bestCar = D.MODELS.filter((m) => G.modelUnlocked(s, m.id)).pop().id;
  const built = G.venueMaxed(s) && s.slots >= G.maxPits(s) && s.cars.length >= s.slots && s.cars.every((c) => c.model === bestCar && c.driver != null);
  if (built && !builtAt[s.place]) {
    builtAt[s.place] = now;
    console.log('\n== ' + G.place(s).name + ' fully built at ' + G.duration(now) + ': income $' + G.fmt(G.expectedIncome(s), 1) + '/s, style ' + G.fmt(G.incomeRate(s).style) +
      '/s, crowd cap ' + G.fmt(G.crowdCap(s)) + ', parts [' + s.cars.map((c) => D.PARTS.map((p) => c.parts[p.id]).join('')).join(' ') + ']');
  }
  if (built && G.nextPlace(s)) {   // save for the next venue, buy it and move at once
    if (s.cash >= G.nextPlace(s).cost && G.buyPlace(s) && G.movePlace(s)) {
      console.log('== moved to ' + G.place(s).name + ' at ' + G.duration(now) + ' (saved for ' + G.duration(now - builtAt[s.place - 1]) + '); income there $' +
        G.fmt(G.expectedIncome(s), 1) + '/s, crowd full: ' + G.incomeRate(s).full);
      note('move to ' + G.place(s).name);
      arrived[s.place] = now;
      target = null;
    }
    continue;
  }
  if (!target) target = candidates(s)[0] || null;
  // the next venue needs every upgrade line maxed: with nothing that pays better left, finish the cheapest line
  if (!target || (G.nextPlace(s) && target.payback > 3600)) {
    const left = D.VENUE.filter((v) => s.venue[v.id] < v.max).map((v) => ({ name: v.name, cost: G.venueCost(s, v.id), payback: Infinity, apply: (t) => G.buyVenue(t, v.id) }))
      .sort((a, b) => a.cost - b.cost)[0];
    if (left && (!target || left.cost < target.cost)) target = left;
  }
  if (target && s.cash >= target.cost) {
    if (target.apply(s)) note(target.name);
    target = null;
  }
  // cheap venue upgrades are bought even when they do not pay yet (a grandstand before the crowd is full)
  D.VENUE.forEach((v) => { if (G.venueCost(s, v.id) < s.cash * 0.05 && G.buyVenue(s, v.id)) note(v.name); });
  if (now % 5 === 0) trackParts();
  if ((now + 1) % 600 === 0) {
    console.log(`\n${(now + 1) / 60} min: $${G.fmt(s.cash)}  income $${G.fmt(G.expectedIncome(s), 1)}/s  pits ${s.slots}  ` +
      `${G.place(s).name}  upgrades ${G.venueProgress(s.venue).done}/${G.venueProgress(s.venue).total}  mech ${s.mech.count}/L${s.mech.level}`);
    s.cars.forEach((c) => { const d = G.driverOf(s, c); console.log(`   ${G.model(c.model).name} [${D.PARTS.map((p) => c.parts[p.id]).join('')}]  ${d ? d.rarity + ' L' + d.level : 'no driver'}`); });
  }
}
console.log('\nNew part stage at each venue (time after arriving; share of the time spent there):');
Object.keys(arrived).map(Number).forEach((p) => {
  const end = arrived[p + 1] != null ? arrived[p + 1] : builtAt[p] != null ? builtAt[p] : now;
  const span = end - arrived[p], m = partMarks[p] || {};
  const f = (t) => (t == null ? 'not yet' : G.duration(t) + ' (' + Math.round(t / span * 100) + '%)');
  console.log('  ' + D.VENUES[p].name.padEnd(17) + 'stage ' + D.VENUES[p].stage + ', there ' + G.duration(span).padEnd(10) + ' first ' + f(m.first) + ', half ' + f(m.half) + ', all ' + f(m.all));
});
if (rankAt.length) console.log('\nRanks (street cred): ' + rankAt.map(([i, t, v]) => i + ' ' + D.RANKS[i].name + ' ' + G.duration(t) + ' (' + v + ')').join(', '));
console.log('\nPurchases in each 5 minutes:', buckets.join(' '));
const gaps = buys.slice(1).map((t, i) => t - buys[i]).sort((a, b) => a - b);
console.log(`Total ${buys.length}. Gap between purchases: median ${gaps[gaps.length >> 1]} s, longest ${gaps[gaps.length - 1]} s`);
if (process.argv.includes('--log')) log.forEach((l) => console.log(G.duration(l[0]).padStart(12), l[1]));
