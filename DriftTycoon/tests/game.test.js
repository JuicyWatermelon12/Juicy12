/* Run with: node --test tests/game.test.js */
const test = require('node:test');
const assert = require('node:assert/strict');
require('../src/data.js');
require('../src/game.js');
const { data: D, game: G } = globalThis.DT;

/* A team with money to burn, already at the last venue so nothing there is locked. */
const LAST = D.VENUES.length - 1;
const zero = (o) => Object.assign(Object.fromEntries(D.VENUE.map((v) => [v.id, 0])), o || {});   // venue levels, all at 0 unless given
const maxed = () => Object.fromEntries(D.VENUE.map((v) => [v.id, v.max]));
const line = (id) => D.VENUE.find((v) => v.id === id);
const own = (s, upTo) => { while (s.placeOwned < upTo) { s.placeOwned++; s.levels[s.placeOwned] = zero(); } return s; };
/* The start before you drove your own car: pit 1 holds a team car driven by a Common rookie. Tests of team cars
   and drivers start from it; tests of your own cars use G.newState as it is. */
const teamStart = (s) => {
  const c = s.cars[0], d = { id: s.nextId++, name: 'Sam "Rookie" Okada', rarity: 'common', skill: 12, control: 16, flair: 10, helmet: '#ffffff', level: 1, xp: 0, trait: null };
  delete c.mine; s.drivers.push(d); c.driver = d.id;
  return s;
};
const rich = () => { const s = own(teamStart(G.newState(1000)), LAST); s.cash = 1e18; G.movePlace(s, LAST); return s; };
const richMine = () => { const s = own(G.newState(1000), LAST); s.cash = 1e18; G.movePlace(s, LAST); return s; };   // as a new game starts: pit 1 is yours
const near = (a, b, eps = 1e-9) => assert.ok(Math.abs(a - b) < eps, a + ' vs ' + b);
const mk = (s, fields) => Object.assign({ id: s.nextId++, name: 'T' + s.nextId, rarity: 'common', skill: 20, control: 20, flair: 20,
  helmet: '#fff', level: 1, xp: 0, trait: null }, fields);
/* Hold a tryout with no cooldown in the way. */
const tryout = (s, seed) => { s.cash = 1e18; s.nextTryoutAt = 0; assert.ok(G.holdTryout(s, 1e6, G.seeded(seed))); return s.prospects; };

test('a new team has one Kumo, a level 1 rookie, one pit and one mechanic', () => {
  const s = teamStart(G.newState(0));
  assert.equal(s.cars.length, 1);
  assert.equal(s.cars[0].model, 'kumo');
  const d = G.driverOf(s, s.cars[0]);
  assert.equal(d.rarity, 'common');
  assert.equal(d.level, 1);
  assert.equal(s.slots, 1);
  assert.equal(s.mech.count, 1);
  assert.equal(s.cash, D.START_CASH);
  assert.equal(s.prospects, null);
  assert.ok(G.carStyle(s, s.cars[0]) > 0);
});

test('a car with no driver scores nothing and never crashes', () => {
  const s = teamStart(G.newState(0));
  s.cars[0].driver = null;
  assert.equal(G.carStyle(s, s.cars[0]), 0);
  assert.equal(G.carCrashRate(s, s.cars[0]), 0);
  assert.equal(G.incomeRate(s).cash, 0);
});

test('parts: a few big stages that multiply each other, steep prices, a hard top stage', () => {
  const s = rich();
  const car = s.cars[0];
  assert.equal(D.PART_STAGES.length, D.PART_MAX + 1);
  const base = G.carStyle(s, car);
  const cost0 = G.partCost(car, 'engine');
  assert.ok(G.buyPart(s, car.id, 'engine'));
  near(G.carStyle(s, car) / base, 1 + G.part('engine').per);
  near(G.partCost(car, 'engine'), cost0 * D.PART_STAGE_COST[1] / D.PART_STAGE_COST[0]);
  assert.ok(G.buyPart(s, car.id, 'turbo'));
  near(G.carStyle(s, car) / base, (1 + G.part('engine').per) * (1 + G.part('turbo').per));
  for (let i = 0; i < 100; i++) G.buyPart(s, car.id, 'tires');
  assert.equal(car.parts.tires, G.partCap(s), 'up to the top stage on sale at this venue');
  s.cash = 0;
  assert.equal(G.buyPart(s, car.id, 'stance'), false);
  assert.equal(car.parts.stance, 0);
  // every venue after the first puts exactly one more stage on sale, and the last venue sells the top stage
  for (let i = 1; i < D.VENUES.length; i++) assert.equal(D.VENUES[i].stage, D.VENUES[i - 1].stage + 1, D.VENUES[i].id);
  assert.equal(D.VENUES[D.VENUES.length - 1].stage, D.PART_MAX);
});

test('part prices do not depend on the car, and trading up keeps parts and driver', () => {
  const s = rich();
  const car = s.cars[0];
  for (let i = 0; i < 3; i++) G.buyPart(s, car.id, 'engine');
  G.buyPart(s, car.id, 'angle');
  const cost = G.partCost(car, 'engine'), driver = car.driver, style = G.carStyle(s, car);
  assert.equal(G.tradeCar(s, car.id, 'kumo'), false);
  assert.ok(G.tradeCar(s, car.id, 'kaze'));
  assert.equal(car.model, 'kaze');
  assert.equal(car.parts.engine, 3);
  assert.equal(car.parts.angle, 1);
  assert.equal(car.driver, driver);
  assert.equal(G.partCost(car, 'engine'), cost);
  near(G.carStyle(s, car) / style, G.model('kaze').base / G.model('kumo').base);
  assert.equal(G.tradeCar(s, car.id, 'hachi'), false, 'no trading down');
});

test('suspension and tires lower the crash rate, turbo raises it, control lowers it', () => {
  const s = rich();
  const car = s.cars[0];
  const r0 = G.carCrashRate(s, car);
  G.buyPart(s, car.id, 'suspension');
  const r1 = G.carCrashRate(s, car);
  near(r1 / r0, G.part('suspension').crash);
  G.buyPart(s, car.id, 'turbo');
  assert.ok(G.carCrashRate(s, car) > r1);
  const d = G.driverOf(s, car);
  d.control = D.CONTROL_HALF; d.level = 1;
  const half = G.carCrashRate(s, car);
  d.control = 0;
  near(half / G.carCrashRate(s, car), 0.5);
});

test('income is capped by the crowd; grandstands, sponsors and track prep each multiply', () => {
  const s = rich();
  G.movePlace(s, 0);
  const car = s.cars[0];
  for (const p of D.PARTS) car.parts[p.id] = 3;
  let inc = G.incomeRate(s);
  assert.ok(inc.full, 'style is above the crowd capacity');
  const crowd = G.place(s).crowd;
  assert.equal(inc.cheered, crowd);
  assert.equal(inc.cash, crowd * D.VENUE_CASH * G.place(s).cash);
  G.buyVenue(s, 'stands');
  near(G.crowdCap(s), crowd * line('stands').per);
  G.buyVenue(s, 'lights');
  near(G.crowdCap(s), crowd * line('stands').per * line('lights').per);
  const before = G.incomeRate(s).cash;
  G.buyVenue(s, 'sponsors'); G.buyVenue(s, 'sponsors');
  near(G.incomeRate(s).cash / before, line('sponsors').per * line('sponsors').per);
  const before2 = G.incomeRate(s).cash;
  G.buyVenue(s, 'fans');
  near(G.incomeRate(s).cash / before2, line('fans').per);
  const style = G.carStyle(s, car);
  G.buyVenue(s, 'prep');
  near(G.carStyle(s, car) / style, line('prep').per);
  G.buyVenue(s, 'surface');
  near(G.carStyle(s, car) / style, line('prep').per * line('surface').per);
});

test('venue upgrades: seven lines, about fifty levels, the same totals at the top as the old three lines, and media speeds up bubbles', () => {
  assert.equal(D.VENUE.length, 7);
  const total = D.VENUE.reduce((t, v) => t + v.max, 0);
  assert.ok(total >= 45 && total <= 55, total + ' levels');
  const top = (effect) => D.VENUE.reduce((m, v) => (v.effect === effect ? m * Math.pow(v.per, v.max) : m), 1);
  near(top('crowd'), 243, 0.02);    // 3^5 before
  near(top('cash'), 3.815, 0.02);   // 1.25^6 before
  near(top('style'), 2.488, 0.02);  // 1.2^5 before
  for (const v of D.VENUE) assert.ok(['crowd', 'cash', 'style', 'media'].includes(v.effect) && v.max > 0 && v.cost > 0 && v.growth > 1, v.id);
  const s = rich();
  G.movePlace(s, 0);
  const rng = () => 0.5, gap = G.bubbleGap(rng, s), cash0 = G.popBubble(s, 'perfect'), inc0 = G.expectedIncome(s);
  for (let i = 0; i < line('media').max; i++) G.buyVenue(s, 'media');
  near(G.expectedIncome(s), inc0, 1e-12);   // media lifts only the bubbles
  near(G.bubbleGap(rng, s) / gap, 1 - line('media').per * line('media').max, 1e-9);
  near(G.popBubble(s, 'perfect') / cash0, 1 + 2 * line('media').per * line('media').max, 1e-9);
  // every level costs more than the last; a maxed line costs Infinity
  for (const v of D.VENUE) {
    let last = 0;
    while (s.venue[v.id] < v.max) { const c = G.venueCost(s, v.id); assert.ok(c > last); last = c; G.buyVenue(s, v.id); }
    assert.equal(G.venueCost(s, v.id), Infinity);
    assert.equal(G.buyVenue(s, v.id), false);
  }
  assert.ok(G.venueMaxed(s));
  assert.deepEqual(G.venueProgress(s.venue), { done: total, total });
});

test('the next venue goes on sale only once every upgrade at the best venue owned is maxed', () => {
  const s = teamStart(G.newState(0)), next = D.VENUES[1];
  s.cash = 1e15;
  assert.ok(G.placeLocked(s));
  assert.equal(G.buyPlace(s), false, 'locked while the Parking Lot is not fully built');
  for (const v of D.VENUE) while (s.venue[v.id] < v.max - (v.id === 'media' ? 1 : 0)) G.buyVenue(s, v.id);
  assert.equal(G.buyPlace(s), false, 'one level short is still locked');
  G.buyVenue(s, 'media');
  assert.ok(!G.placeLocked(s));
  const cash = s.cash;
  assert.ok(G.buyPlace(s));
  near(cash - s.cash, next.cost);
  // the gate follows the best venue owned: now the Docks must be built before the Airfield
  assert.ok(G.placeLocked(s));
  assert.equal(G.buyPlace(s), false);
  G.movePlace(s, 1);
  for (const v of D.VENUE) while (s.venue[v.id] < v.max) G.buyVenue(s, v.id);
  assert.ok(G.buyPlace(s));
});

test('only running cars earn and gain experience', () => {
  const s = rich();
  G.buySlot(s);
  G.buyCar(s, 'kumo');
  const d2 = mk(s, {});
  s.drivers.push(d2); s.cars[1].driver = d2.id;
  for (let i = 0; i < 5; i++) G.buyVenue(s, 'stands');
  const all = G.incomeRate(s).style;
  const one = G.incomeRate(s, [s.cars[0].id]).style;
  assert.ok(one > 0 && one < all);
  assert.equal(G.incomeRate(s, []).cash, 0);
  G.tickXP(s, [s.cars[0].id], 10);
  assert.equal(G.driverOf(s, s.cars[0]).xp, 10);
  assert.equal(d2.xp, 0);
});

test('pits limit how many cars the team can own', () => {
  const s = rich();
  assert.equal(G.buyCar(s, 'kumo'), false, 'the one pit is taken');
  assert.ok(G.buySlot(s));
  assert.ok(G.buyCar(s, 'hachi'));
  assert.equal(s.cars.length, 2);
  assert.notEqual(s.cars[0].color, s.cars[1].color);
  for (let i = 0; i < 10; i++) G.buySlot(s);
  assert.equal(s.slots, G.place(s).pits, 'no more pits than the venue has');
  assert.equal(G.slotCost(s), Infinity);
});

test('driver levels: seat time adds levels, each level grows the stats, rarity sets the cap', () => {
  const s = teamStart(G.newState(0));
  const d = mk(s, { skill: 20, control: 30, flair: 10 });
  assert.equal(G.xpToNext(d), D.XP_BASE);
  assert.equal(G.addXP(d, D.XP_BASE - 1), 0);
  assert.equal(G.addXP(d, 1), 1);
  assert.equal(d.level, 2);
  assert.equal(d.xp, 0);
  near(G.xpToNext(d), D.XP_BASE * D.XP_GROWTH);
  assert.deepEqual(G.driverStats(d), { skill: Math.round(20 * (1 + D.LEVEL_STAT)), control: Math.round(30 * (1 + D.LEVEL_STAT)), flair: Math.round(10 * (1 + D.LEVEL_STAT)) });
  const m2 = G.driverMult(d);
  assert.ok(G.addXP(d, 1e12) > 0);
  assert.equal(d.level, G.rarity('common').cap);
  assert.equal(d.xp, 0, 'experience past the cap is dropped');
  assert.equal(G.xpToNext(d), 0);
  assert.ok(G.driverMult(d) > m2);
  const caps = D.RARITIES.map((r) => r.cap);
  assert.deepEqual(caps, caps.slice().sort((a, b) => a - b), 'rarer drivers can grow further');
  // a maxed common is worth more than a fresh one, so time with a driver is never wasted
  assert.ok(G.driverMult(d) > G.driverMult(mk(s, { skill: 20, control: 30, flair: 10 })) * 1.3);
  near(G.totalXP(mk(s, { level: 3, xp: 5 })), D.XP_BASE + D.XP_BASE * D.XP_GROWTH + 5);
});

test('tryouts: three prospects, a wait between tryouts, a rising fee, and prospects wait until decided', () => {
  const s = rich();
  G.buySlot(s);   // room on the team
  const now = 5e6, fee = G.tryoutCost(s);
  assert.equal(G.tryoutWait(s, now), 0);
  assert.ok(G.holdTryout(s, now, G.seeded(42)));
  assert.equal(s.prospects.length, D.TRYOUT_SIZE);
  assert.equal(new Set(s.prospects.map((p) => p.name)).size, D.TRYOUT_SIZE);
  assert.equal(s.drivers.length, 1, 'nobody joins until one is signed');
  assert.equal(G.holdTryout(s, now, G.seeded(1)), false, 'not while prospects are waiting');
  near(G.tryoutCost(s), Math.ceil(fee * D.TRYOUT_GROWTH), 1);
  const res = G.signProspect(s, 1);
  assert.equal(s.prospects, null, 'the others go home');
  assert.equal(s.drivers.length, 2);
  assert.equal(res.retired, null);
  near(G.tryoutWait(s, now), D.TRYOUT_COOLDOWN);
  assert.equal(G.holdTryout(s, now + 1000, G.seeded(1)), false, 'still waiting');
  assert.equal(G.tryoutWait(s, now + D.TRYOUT_COOLDOWN * 1000), 0);
  assert.ok(G.holdTryout(s, now + D.TRYOUT_COOLDOWN * 1000, G.seeded(1)));
  assert.ok(G.dismissProspects(s));
  assert.equal(s.prospects, null);
  assert.equal(s.drivers.length, 2);
  // same seed, same prospects
  const a = rich(), b = rich();
  G.holdTryout(a, now, G.seeded(9)); G.holdTryout(b, now, G.seeded(9));
  assert.deepEqual(a.prospects, b.prospects);
});

test('the roster is one driver per pit plus a reserve; a full team means someone retires and mentors', () => {
  const s = rich();
  assert.equal(G.rosterCap(s), 1 + D.RESERVE_SEATS);
  tryout(s, 3);
  assert.ok(G.signProspect(s, 0));
  assert.ok(G.rosterFull(s));
  const veteran = s.drivers[0], car = s.cars[0];
  G.addXP(veteran, 2000);
  const vetXP = G.totalXP(veteran);
  const prospects = tryout(s, 4);
  assert.equal(G.signProspect(s, 0), null, 'a full team needs a retiree');
  assert.equal(s.drivers.length, 2);
  const preview = G.mentored(prospects[0], veteran);
  const res = G.signProspect(s, 0, veteran.id);
  assert.equal(res.retired, veteran);
  assert.equal(s.drivers.length, 2, 'the team does not grow');
  assert.ok(!s.drivers.includes(veteran));
  assert.equal(car.driver, res.driver.id, 'the newcomer takes the seat');
  assert.equal(res.driver.level, preview.level);
  near(G.totalXP(res.driver), Math.min(vetXP * D.MENTOR_SHARE, G.totalXP(Object.assign({}, res.driver, { level: G.levelCap(res.driver), xp: 0 }))), 1e-6);
  assert.ok(res.driver.level > 1 && res.levels === res.driver.level - 1);
  // forty tryouts later the team is still the same size
  for (let i = 0; i < 40; i++) { tryout(s, 100 + i); G.signProspect(s, 0, s.drivers[0].id); }
  assert.equal(s.drivers.length, G.rosterCap(s));
});

test('a car with nobody to drive it skips the tryout wait; a new signing takes the empty seat', () => {
  const s = rich();
  G.buySlot(s);
  s.nextTryoutAt = 9e9;
  assert.ok(G.tryoutWait(s, 0) > 0);
  G.buyCar(s, 'kumo');
  assert.equal(s.cars[1].driver, null);
  assert.ok(G.needsDriver(s));
  assert.equal(G.tryoutWait(s, 0), 0);
  assert.ok(G.holdTryout(s, 0, G.seeded(5)));
  const res = G.signProspect(s, 2);
  assert.equal(s.cars[1].driver, res.driver.id);
  assert.equal(G.needsDriver(s), false);
});

test('rolled drivers: stats inside the rarity range, rarer is rarer, epics always have a trait', () => {
  const s = rich();
  const rng = G.seeded(99);
  const counts = {}, traits = {};
  for (let i = 0; i < 4000; i++) {
    const x = G.rollDriver(s, rng);
    const r = G.rarity(x.rarity);
    counts[r.id] = (counts[r.id] || 0) + 1;
    if (x.trait) { traits[r.id] = (traits[r.id] || 0) + 1; assert.ok(G.trait(x).name); }
    assert.equal(x.level, 1);
    for (const k of ['skill', 'control', 'flair']) assert.ok(x[k] >= r.min && x[k] <= r.max);
  }
  assert.ok(counts.common > counts.rare && counts.rare > counts.epic && counts.epic > counts.legendary);
  assert.ok(Math.abs(counts.legendary / 4000 - 0.02) < 0.012);
  assert.equal(traits.epic, counts.epic);
  assert.ok(Math.abs(traits.common / counts.common - G.rarity('common').trait) < 0.05);
});

test('traits change exactly what they say', () => {
  const s = rich();
  for (let i = 0; i < 2; i++) { G.buySlot(s); G.buyCar(s, 'kumo'); const d = mk(s, {}); s.drivers.push(d); s.cars[i + 1].driver = d.id; }
  const car = s.cars[0], d = G.driverOf(s, car);
  const base = { style: G.carStyle(s, car), crash: G.carCrashRate(s, car), cap: G.crowdCap(s), cash: G.cashMult(s), repair: G.carRepairTime(s, car) };
  const T = (id) => D.TRAITS.find((t) => t.id === id);
  d.trait = 'showboat';
  near(G.carStyle(s, car) / base.style, T('showboat').style); near(G.carCrashRate(s, car) / base.crash, T('showboat').crash);
  d.trait = 'steady';
  near(G.carCrashRate(s, car) / base.crash, T('steady').crash); near(G.carStyle(s, car), base.style);
  d.trait = 'tandem';
  near(G.carStyle(s, car) / base.style, 1 + T('tandem').perCar * 2, 1e-9);
  d.trait = 'fanfav';
  near(G.crowdCap(s) / base.cap, 1 + T('fanfav').crowd);
  d.trait = 'sponsor';
  near(G.cashMult(s) / base.cash, 1 + T('sponsor').cash);
  d.trait = 'gearhead';
  near(G.carRepairTime(s, car) / base.repair, T('gearhead').repair);
  assert.ok(G.carUptime(s, car) > G.carUptime(s, s.cars[1]));
  d.trait = 'learner';
  G.tickXP(s, null, 10);
  near(d.xp, 10 * T('learner').xp);
  assert.equal(G.driverOf(s, s.cars[1]).xp, 10);
  // a reserve driver's trait does nothing
  d.trait = 'fanfav'; car.driver = null;
  near(G.crowdCap(s), base.cap);
});

test('assigning a driver who already drives swaps the two seats', () => {
  const s = rich();
  G.buySlot(s); G.buyCar(s, 'kumo');
  const d2 = mk(s, {}), d3 = mk(s, {});
  s.drivers.push(d2, d3);
  const [c1, c2] = s.cars;
  const d1 = c1.driver;
  c2.driver = d2.id;
  assert.ok(G.assignDriver(s, c1.id, d2.id));
  assert.equal(c1.driver, d2.id);
  assert.equal(c2.driver, d1);
  assert.deepEqual(G.benchDrivers(s), [d3]);
  G.assignDriver(s, c1.id, d3.id);
  assert.deepEqual(G.benchDrivers(s), [d2]);
});

test('mechanics: one per pit, priced as a share of the pit; a pit without its own is twice as slow', () => {
  const s = teamStart(G.newState(0));
  s.cash = 1e40;
  assert.equal(s.mech.count, 1, 'pit 1 comes with its mechanic');
  assert.equal(G.mechHireCost(s), Infinity, 'no hiring without a pit to work');
  assert.equal(G.hireMech(s), false);
  const prices = [];
  for (let p = 0; p < D.VENUES.length; p++) { s.placeOwned = p; while (G.buySlot(s)); }
  assert.equal(s.slots, D.MECH_MAX);
  for (let n = 1; n < D.MECH_MAX; n++) {
    near(G.mechHireCost(s), Math.ceil(D.SLOT_COSTS[n] * D.MECH_HIRE_SHARE), 1e-9, 'mechanic ' + (n + 1) + ' costs a share of pit ' + (n + 1));
    prices.push(G.mechHireCost(s));
    assert.ok(G.hireMech(s));
  }
  console.log('   mechanics 2-6 cost ' + prices.map((x) => G.money(x)).join(', '));
  assert.equal(G.mechHireCost(s), Infinity); assert.equal(G.hireMech(s), false);
  // a pit with no mechanic of its own: repairs and pit stops take twice as long, and it earns less
  const t = teamStart(G.newState(0)); t.cash = 1e12;
  G.buySlot(t); G.buyCar(t, 'kumo');
  const d = mk(t); t.drivers.push(d); t.cars[1].driver = d.id;
  const [a, b] = t.cars;
  assert.ok(G.staffed(t, a) && !G.staffed(t, b));
  near(G.carRepairTime(t, b), G.carRepairTime(t, a) * D.UNSTAFFED_SLOW * (G.carRepairBase(t, b) / G.carRepairBase(t, a)));
  const before = G.carUptime(t, b), gain = G.gain(t, (x) => G.hireMech(x));
  assert.ok(gain > 0, 'hiring shows what it is worth');
  assert.ok(G.hireMech(t));
  assert.ok(G.staffed(t, b) && G.carUptime(t, b) > before);
  near(G.carRepairTime(t, b), G.carRepairBase(t, b));
});

test('crew training: 14 levels, two going on sale at each venue, each priced for its venue', () => {
  const s = teamStart(G.newState(0));
  s.cash = 1e40;
  assert.equal(G.mechTopLevel(), D.TRAIN_PER_VENUE * D.VENUES.length);
  assert.equal(G.repairTime(s), D.REPAIR_BASE);
  for (let v = 0; v < D.VENUES.length; v++) {
    s.placeOwned = v;
    for (let k = 0; k < D.TRAIN_PER_VENUE; k++) {
      const lv = s.mech.level;
      near(G.mechTrainCost(s), Math.ceil(D.MECH_TRAIN * D.VENUES[v].scale * D.MECH_TRAIN_LEVELS[k]));
      assert.ok(G.trainMech(s), 'level ' + (lv + 1) + ' at ' + D.VENUES[v].id);
      near(G.repairTime(s), Math.max(D.REPAIR_MIN, D.REPAIR_BASE * Math.pow(D.REPAIR_STEP, lv + 1)));
    }
    if (v < D.VENUES.length - 1) { assert.equal(G.mechTrainCost(s), Infinity, 'the next level waits for the next venue'); assert.equal(G.trainMech(s), false); }
  }
  assert.ok(G.mechTrainMaxed(s));
  assert.equal(G.repairTime(s), D.REPAIR_MIN, 'the floor is reached only at the last level');
  assert.ok(G.repairTime({ mech: { level: G.mechTopLevel() - 1 } }) > D.REPAIR_MIN);
  // old saves: the 6-level ladder converts to the level with the same repairs or better; extra mechanics stay
  const old = JSON.parse(G.serialize(teamStart(G.newState(0))));
  old.mech = { count: 5, level: 3 };
  const back = G.load(old, 0);
  assert.equal(back.mech.count, 5);
  assert.ok(G.repairTime(back) <= D.REPAIR_BASE * Math.pow(0.7, 3) + 1e-9);
  assert.equal(back.mech.level, Math.ceil(3 * Math.log(0.7) / Math.log(D.REPAIR_STEP) - 1e-9));
  const now = G.newState(0); now.mech.level = 4;
  assert.equal(G.load(G.serialize(now), 0).mech.level, 4, 'a new save keeps its level as it is');
});

test('uptime rises with faster repairs, and expected income sits below the all-running income', () => {
  const s = rich();
  const car = s.cars[0];
  for (let i = 0; i < 8; i++) G.buyVenue(s, 'stands');
  const u0 = G.carUptime(s, car);
  assert.ok(u0 > 0.5 && u0 < 1);
  G.trainMech(s); G.trainMech(s);
  assert.ok(G.carUptime(s, car) > u0);
  assert.ok(G.expectedIncome(s) < G.incomeRate(s).cash);
});

test('away: nothing under the minimum, expected income after it, capped; seated drivers gain experience', () => {
  const t0 = 5000;
  const s = teamStart(G.newState(t0));
  assert.equal(G.offlineEarnings(s, t0 + 10 * 1000).cash, 0);
  const hour = G.offlineEarnings(s, t0 + 3600 * 1000);
  near(hour.cash, G.expectedIncome(s) * 3600, 1e-6);
  const week = G.offlineEarnings(s, t0 + 7 * 24 * 3600 * 1000);
  assert.equal(week.paidSeconds, D.OFFLINE_CAP);
  near(week.cash, G.expectedIncome(s) * D.OFFLINE_CAP, 1e-6);
  const d = G.driverOf(s, s.cars[0]), up = G.carUptime(s, s.cars[0]);
  assert.deepEqual(G.awayXP(s, 50), [], 'not enough for a level yet');
  assert.deepEqual(G.awayXP(s, 150), [d]);
  assert.ok(d.level > 1);
  near(G.totalXP(d), 50 * up + 150 * up, 1e-6);
});

test('prices outrun what they buy, so the economy cannot snowball', () => {
  // each line's (log gain) / (log price growth), summed, must stay under 1
  const steps = (xs) => xs.slice(1).map((x, i) => x / xs[i]);
  const avg = (xs) => xs.reduce((a, b) => a + b, 0) / xs.length;
  const modelGain = Math.log(avg(steps(D.MODELS.map((m) => m.base)))) / Math.log(avg(steps(D.MODELS.map((m) => m.cost))));
  const partsGain = D.PARTS.reduce((t, p) => t + Math.log(1 + p.per * D.PART_MAX), 0) / Math.log(D.PART_STAGE_COST[D.PART_MAX - 1] / D.PART_STAGE_COST[0]);   // log gain over the whole ladder / log price growth over it
  const venueGain = D.VENUE.filter((v) => v.effect === 'cash' || v.effect === 'style').reduce((t, v) => t + Math.log(v.per) / Math.log(v.growth), 0);
  assert.ok(modelGain + partsGain + venueGain < 0.85, 'sum ' + (modelGain + partsGain + venueGain).toFixed(2));
  for (const v of D.VENUE) if (v.effect === 'crowd') assert.ok(v.growth > v.per, v.id);
});

test('save and load round-trips, prospects included; broken saves give a new team', () => {
  const s = richMine();
  G.buySlot(s); G.buyCar(s, 'hachi'); G.buyVenue(s, 'prep'); G.hireMech(s);
  tryout(s, 5); G.signProspect(s, 0);
  G.buyPart(s, s.cars[1].id, 'angle');
  G.addXP(s.drivers[0], 500);
  tryout(s, 6);
  s.lastSeen = 123456;
  const back = G.load(G.serialize(s), 999);
  assert.deepEqual(back, s);
  assert.equal(G.load('not json', 5).cars.length, 1);
  assert.equal(G.load('{"cars":3}', 5).cash, D.START_CASH);
  const odd = JSON.parse(G.serialize(s));
  odd.cars[0].model = 'nope'; odd.cars[1].driver = 9999; odd.cash = -5; odd.drivers[0].level = 999; odd.drivers[0].trait = 'nope';
  const fixed = G.load(odd, 0);
  assert.equal(fixed.cars.length, 1);
  assert.ok(fixed.cars[0].mine && fixed.cars[0].driver === G.YOU, 'with your car gone, the car left in pit 1 becomes yours');
  assert.equal(fixed.cash, D.START_CASH);
  assert.equal(fixed.drivers[0].level, G.levelCap(fixed.drivers[0]));
  assert.equal(fixed.drivers[0].trait, null);
});

test('saves from earlier prototypes are not carried over', () => {
  const s = rich();
  const old = JSON.parse(G.serialize(s));
  old.v = 2;
  const back = G.load(JSON.stringify(old), 5);
  assert.equal(back.cash, D.START_CASH);
  assert.equal(back.v, G.SAVE_VERSION);
});

test('number formatting', () => {
  assert.equal(G.fmt(0), '0');
  assert.equal(G.fmt(12.34, 1), '12.3');
  assert.equal(G.fmt(999), '999');
  assert.equal(G.fmt(1000), '1.00K');
  assert.equal(G.fmt(15300), '15.3K');
  assert.equal(G.fmt(999999), '1.00M');
  assert.equal(G.fmt(2.5e9), '2.50B');
  assert.equal(G.money(1234567), '$1.23M');
  assert.equal(G.duration(75), '1 min 15 s');
  assert.equal(G.duration(7260), '2 h 1 min');
  assert.equal(G.clock(134.2), '2:15');
  assert.equal(G.clock(5), '0:05');
});

test('every cost is a positive whole number and each model costs and scores more than the last', () => {
  const s = teamStart(G.newState(0));
  for (const p of D.PARTS) assert.ok(Number.isInteger(G.partCost(s.cars[0], p.id)) && G.partCost(s.cars[0], p.id) > 0);
  for (const v of D.VENUE) assert.ok(G.venueCost(s, v.id) > 0);
  assert.ok(G.tryoutCost(s) > 0);
  for (let i = 1; i < D.MODELS.length; i++) {
    assert.ok(D.MODELS[i].cost > D.MODELS[i - 1].cost);
    assert.ok(D.MODELS[i].base > D.MODELS[i - 1].base);
  }
});

/* ---------- Street Drifting (code name: touge) ---------- */
require('../src/tracks.js');
require('../src/tougecore.js');
const C = globalThis.DT.touge, T = D.TOUGE;
const HZ = 120;
const drive = (run, steerFn, seconds) => {
  const ev = [];
  for (let i = 0; i < seconds * HZ && !run.done; i++) ev.push(...C.step(run, steerFn(run), 1 / HZ));
  return ev;
};
const straight = (halfW) => ({ pts: Array.from({ length: 40000 }, (_, i) => ({ x: 0, z: i, h: 0, k: 0 })), ds: 1, n: 40000, halfW, gen: null,
  speed: { top: 1, perKm: T.SPEED_PER_KM } });
const go = (road, setup) => { const run = C.newRun(road, setup); run.hold = 0; return run; };
const stock = () => { const s = teamStart(G.newState(0)); return { s, car: s.cars[0], setup: C.carSetup(s, s.cars[0]) }; };

test('street road: endless, made on demand, same seed same road, always heading downhill', () => {
  const a = C.newRoad(G.seeded(7)), b = C.newRoad(G.seeded(7)), c = C.newRoad(G.seeded(8));
  C.extendRoad(a, 5000); C.extendRoad(c, 5000);
  for (let n = 400; n <= 5000; n += 137) C.extendRoad(b, n);   // grown in many small steps
  C.extendRoad(b, 5000);
  assert.equal(a.n, 5000);
  assert.deepEqual(a.pts, b.pts, 'how the road is asked for does not change it');
  assert.notDeepEqual(a.pts.slice(0, 600).map((p) => p.x), c.pts.slice(0, 600).map((p) => p.x));
  for (let seed = 1; seed <= 12; seed++) {
    const r = C.extendRoad(C.newRoad(G.seeded(seed)), 12000);
    for (let i = 1; i < r.n; i++) {
      assert.ok(r.pts[i].z > r.pts[i - 1].z, 'z always grows, so the road cannot cross itself');
      assert.ok(Math.abs(r.pts[i].h) < Math.PI / 2 - 0.1);
      assert.ok(Math.abs(r.pts[i].k) <= 1 / T.RADIUS_MIN[2] + 1e-9);
    }
    assert.ok(r.pts.slice(0, T.START_STRAIGHT - 6).every((p) => p.k === 0), 'it starts with a straight');
  }
});

test('street road: bends get tighter and straights shorter to RAMP_KM, harder still to HARD_KM, then hold', () => {
  assert.equal(C.difficulty(0), 0);
  assert.equal(C.difficulty(T.RAMP_KM * 1000), 1);
  assert.equal(C.difficulty(T.HARD_KM * 1000), 2);
  assert.equal(C.difficulty(T.HARD_KM * 5000), 2);
  let early = 0, mid = 0, late = 0, later = 0;
  const bend = (pts) => pts.reduce((t, p) => t + Math.abs(p.k), 0) / pts.length;
  for (let seed = 1; seed <= 12; seed++) {
    const r = C.extendRoad(C.newRoad(G.seeded(seed)), 20000);
    early += bend(r.pts.slice(100, 1500)); mid += bend(r.pts.slice(5000, 6500)); late += bend(r.pts.slice(11000, 15000)); later += bend(r.pts.slice(16000, 20000));
  }
  assert.ok(mid > early * 1.25, 'more turning per metre by RAMP_KM: ' + (mid / early).toFixed(2));
  assert.ok(late > mid * 1.05, 'and more again past it: ' + (late / mid).toFixed(2));
  assert.ok(Math.abs(later / late - 1) < 0.1, 'and no harder after HARD_KM');
  for (const k of ['RADIUS_MIN', 'RADIUS_MAX', 'STRAIGHT_MIN', 'STRAIGHT_MAX']) assert.ok(T[k][2] <= T[k][1] && T[k][1] < T[k][0], k);
  for (const k of ['TURN_MIN', 'TURN_MAX']) assert.ok(T[k][2] > T[k][1] && T[k][1] > T[k][0], k);
});

test('the street is drivable a long way: a careful driver gets past RAMP_KM on every road, in a stock car and a built one', () => {
  // the pace keeps rising (twice as quick by HARD_KM, and on from there), so every run ends in the end
  const s = rich(), car = s.cars[0];
  for (const build of [0, D.PART_MAX]) {
    for (const p of D.PARTS) car.parts[p.id] = build;
    for (let seed = 1; seed <= 6; seed++) {
      const run = go(C.newRoad(G.seeded(seed)), C.carSetup(s, car));
      for (let i = 0; i < HZ * 1200 && !run.done && run.dist < T.RAMP_KM * 1000; i++) C.step(run, C.steady(run), 1 / HZ);
      assert.ok(!run.done && run.dist >= T.RAMP_KM * 1000, 'build ' + build + ', road ' + seed + ' ended at ' + (run.dist / 1000).toFixed(1) + ' km');
    }
  }
});

/* ---------- Neon City Downtown: city streets ---------- */

test('city road: endless, same seed same road, never crosses itself, and only ever heads straight on, 45 or 90 degrees', () => {
  const a = C.newRoad(G.seeded(7), 'city'), b = C.newRoad(G.seeded(7), 'city'), m = C.newRoad(G.seeded(7));
  C.extendRoad(a, 5000); C.extendRoad(m, 5000);
  for (let n = 400; n <= 5000; n += 137) C.extendRoad(b, n);
  C.extendRoad(b, 5000);
  assert.equal(a.style, 'city'); assert.equal(m.style, 'pass');
  assert.deepEqual(a.pts, b.pts, 'how the road is asked for does not change it');
  assert.notDeepEqual(a.pts.slice(0, 2000).map((p) => p.x), m.pts.slice(0, 2000).map((p) => p.x), 'not the mountain road');
  const gap = 2 * (T.HALF_WIDTH + 0.5) + 1;   // two roads with their barriers, a metre apart
  for (let seed = 1; seed <= 12; seed++) {
    const r = C.extendRoad(C.newRoad(G.seeded(seed), 'city'), 12000), P = r.pts;
    assert.ok(P.slice(0, T.START_STRAIGHT - 6).every((p) => p.k === 0), 'it starts with a straight');
    for (let i = 1; i < r.n; i++) {
      assert.ok(P[i].z >= P[i - 1].z - 1e-9, 'never heads back');
      assert.ok(Math.abs(P[i].h) <= Math.PI / 2 + 1e-9);
    }
    // the headings of the straights are straight on, 45 or 90 degrees
    for (let i = 10; i < r.n; i++) if (P[i].k === 0 && P[i - 1].k === 0) {
      const q = P[i].h / (Math.PI / 4);
      assert.ok(Math.abs(q - Math.round(q)) < 1e-6, 'heading ' + P[i].h.toFixed(3) + ' at ' + i);
    }
    // no two stretches of road come close unless they are the same stretch
    const cell = new Map(), key = (x, z) => Math.floor(x / gap) + ',' + Math.floor(z / gap);
    for (let i = 0; i < r.n; i += 2) {
      const cx = Math.floor(P[i].x / gap), cz = Math.floor(P[i].z / gap);
      for (let dx = -1; dx <= 1; dx++) for (let dz = -1; dz <= 1; dz++) {
        (cell.get((cx + dx) + ',' + (cz + dz)) || []).forEach((j) => {
          if (i - j > 3 * gap) assert.ok(Math.hypot(P[i].x - P[j].x, P[i].z - P[j].z) >= gap, 'road ' + seed + ' comes back past itself at ' + i);
        });
      }
      const k = key(P[i].x, P[i].z);
      cell.set(k, (cell.get(k) || []).concat(i));
    }
  }
});

test('city road: square corners, diagonal avenues, chicanes and highway-ramp sweepers, tighter the further you go', () => {
  const CT = T.CITY, count = { square: 0, diagonal: 0, chicane: 0, sweeper: 0 };
  let early = 0, late = 0, later = 0, total = 0;
  const bend = (pts) => pts.reduce((t, p) => t + Math.abs(p.k), 0) / pts.length;
  for (let seed = 1; seed <= 12; seed++) {
    const r = C.extendRoad(C.newRoad(G.seeded(seed), 'city'), 20000);
    r.features.forEach((f) => {
      count[f.type]++;
      // each feature turns the road by what it says (a chicane comes back to the heading it started on)
      const turned = r.gen.kap.slice(f.i0, f.i1).reduce((t, k) => t + k * r.ds, 0);
      near(turned, f.turn, 1e-6, f.type + ' turns as planned');
      if (f.type === 'square' || f.type === 'sweeper') near(Math.abs(f.turn), Math.PI / 2, 1e-9);
      if (f.type === 'diagonal') near(Math.abs(f.turn), Math.PI / 4, 1e-9);
      if (f.type === 'sweeper') assert.ok(f.r >= CT.SWEEP_R[2][0] - 1e-9);
      total++;
    });
    early += bend(r.pts.slice(100, 1500)); late += bend(r.pts.slice(11000, 15000)); later += bend(r.pts.slice(16000, 20000));
  }
  console.log('   city features over 12 roads of 20 km: ' + Object.keys(count).map((k) => k + ' ' + Math.round(count[k] / total * 100) + '%').join(', '));
  assert.ok(count.square > count.diagonal && count.square > count.chicane && count.square > count.sweeper, 'mostly square corners');
  assert.ok(count.diagonal / total > 0.1 && count.chicane / total > 0.04 && count.sweeper / total > 0.06, 'and some of each of the others');
  assert.ok(late > early * 1.3, 'more turning per metre further on: ' + (late / early).toFixed(2));
  assert.ok(Math.abs(later / late - 1) < 0.1, 'and no harder after HARD_KM');
  for (const k of ['CORNER_R', 'SWEEP_R', 'BLOCK', 'CHICANE_R']) assert.ok(CT[k][2][0] <= CT[k][1][0] && CT[k][1][0] < CT[k][0][0] && CT[k][2][1] <= CT[k][1][1] && CT[k][1][1] < CT[k][0][1], k);
});

test('city road: as drivable as the mountain pass, and about as hard for the test drivers', () => {
  const s = rich(), car = s.cars[0], far = { pass: 0, city: 0 };
  for (const build of [0, 3, D.PART_MAX]) {
    for (const p of D.PARTS) car.parts[p.id] = build;
    const setup = C.carSetup(s, car);
    for (let seed = 1; seed <= 4; seed++) {   // a careful driver gets past RAMP_KM on every city road
      const run = go(C.newRoad(G.seeded(seed), 'city'), setup);
      for (let i = 0; i < HZ * 1200 && !run.done && run.dist < T.RAMP_KM * 1000; i++) C.step(run, C.steady(run), 1 / HZ);
      assert.ok(!run.done && run.dist >= T.RAMP_KM * 1000, 'build ' + build + ', city road ' + seed + ' ended at ' + (run.dist / 1000).toFixed(1) + ' km');
    }
    for (const style of ['pass', 'city']) {
      for (let seed = 1; seed <= 10; seed++) {
        const run = go(C.newRoad(G.seeded(seed), style), setup);
        drive(run, (r) => C.drifter(r, 0.55), 900);
        far[style] += run.dist / 1000;
      }
    }
  }
  console.log(`   drifter test driver, average run: Mountain Pass ${(far.pass / 30).toFixed(2)} km, Neon City Downtown ${(far.city / 30).toFixed(2)} km`);
  near(far.city / far.pass, 1, 0.2);
});

test('street maps: both open from the start, records kept per map, and a map can be locked by rank or venue', () => {
  const s = rich();
  assert.deepEqual(D.STREET_MAPS.map((m) => [m.id, m.name, m.road]), [['pass', 'Mountain Pass', 'pass'], ['downtown', 'Neon City Downtown', 'city']]);
  assert.ok(D.STREET_MAPS.every((m) => G.streetMapOpen(teamStart(G.newState(0)), m.id)), 'open from the start');
  assert.equal(G.streetMapOpen(s, 'nope'), false);
  // records: a Downtown run keeps its own best score and distance
  const car = s.cars[0];
  s.street.best.pass = { score: 50000, dist: 9000 };
  const run = go(C.newRoad(G.seeded(2), 'city'), C.carSetup(s, car));
  run.map = 'downtown';
  drive(run, (r) => C.drifter(r, 0.55), 60);
  const res = C.collect(s, car, run);
  assert.equal(res.map, 'downtown');
  assert.ok(res.bestScore && res.bestDist, 'a first Downtown run sets both records');
  assert.deepEqual(s.street.best.downtown, { score: res.score, dist: res.dist });
  assert.deepEqual(s.street.best.pass, { score: 50000, dist: 9000 }, 'the Mountain Pass records are untouched');
  assert.deepEqual(G.load(G.serialize(s), 0).street.best.downtown, s.street.best.downtown, 'saved and loaded');
  // locking, for later: by street cred rank, or by owning a venue
  const m = D.STREET_MAPS[1], keep = m.unlock;
  try {
    m.unlock = { rank: 5 };
    const t = teamStart(G.newState(0));
    assert.equal(G.streetMapOpen(t, 'downtown'), false);
    G.addCred(t, D.RANKS[5].cred);
    assert.ok(G.streetMapOpen(t, 'downtown'));
    m.unlock = { place: 'neon' };
    assert.equal(G.streetMapOpen(t, 'downtown'), false);
    t.placeOwned = D.VENUES.findIndex((v) => v.id === 'neon');
    assert.ok(G.streetMapOpen(t, 'downtown'));
  } finally { m.unlock = keep; }
});

test('street handling: the countdown holds the car, steering right turns right, the nose leads the slide', () => {
  const { setup } = stock();
  const run = C.newRun(straight(500), setup);
  const z0 = run.z;
  assert.equal(z0, T.START_OFFSET);
  C.step(run, 1, 1);
  assert.equal(run.z, z0, 'held during the countdown');
  drive(run, () => 0, 5);
  assert.ok(run.z > z0 + 5 && Math.abs(run.x) < 1e-9 && run.slip === 0);
  assert.equal(run.score, 0, 'driving straight scores nothing');
  drive(run, () => 1, 0.75);
  assert.ok(run.h < 0 && run.x < 0, 'right is towards -x when heading downhill (+z)');
  assert.ok(run.slip < 0 && Math.abs(run.slip) > T.DRIFT_MIN, 'the nose is ahead of the direction of travel');
  assert.ok(Math.abs(run.slip) <= setup.maxSlip + 1e-9);
  assert.ok(run.drifting && run.score > 0 && run.mult > 1);
  assert.ok(run.speed < setup.top, 'sliding costs speed');
});

test('street handling: the tightest turn is the same at any speed, so fast cars can still make the bends', () => {
  const { s, car } = stock();
  const radius = (parts) => {
    Object.assign(car.parts, parts);
    const run = go(straight(1e6), C.carSetup(s, car));
    drive(run, () => 0, 8);
    const h0 = run.h, t0 = run.t;
    drive(run, () => 1, 0.5);
    return run.speed / (Math.abs(run.h - h0) / (run.t - t0));
  };
  const slow = radius({ engine: 0, turbo: 0 }), fast = radius({ engine: 5, turbo: 5 });
  assert.ok(Math.abs(fast / slow - 1) < 0.2, slow.toFixed(1) + ' m vs ' + fast.toFixed(1) + ' m');
  assert.ok(slow < T.RADIUS_MIN[1], 'tighter than the tightest bend the road makes');
});

test('street scoring: the multiplier builds with unbroken drifting and resets after a straight', () => {
  const { setup } = stock();
  const run = go(straight(500), setup);
  drive(run, (r) => Math.cos(r.t * 3.2), 6);
  assert.equal(run.hits, 0);
  assert.ok(run.bestMult > 1.5, 'weaving down a straight keeps a drift going: x' + run.bestMult.toFixed(2));
  const score = run.score;
  drive(run, () => 0, 3);
  assert.equal(run.mult, 1, 'straightening up resets the multiplier');
  assert.ok(run.score - score < score, 'and stops the scoring');
});

test('street barriers: a touch resets the multiplier and keeps the car on the road; the third ends the run', () => {
  const { setup } = stock();
  const road = straight(T.HALF_WIDTH), run = go(road, setup);
  assert.equal(C.hitsLeft(run), T.MAX_HITS);
  drive(run, (r) => Math.cos(r.t * 3.2), 2);
  assert.ok(run.mult > 1);
  const limit = road.halfW - T.CAR_HALF;
  for (let hit = 1; hit <= T.MAX_HITS; hit++) {
    const dir = hit % 2 ? 1 : -1;
    let ev = [];
    for (let i = 0; i < HZ * 6 && !ev.includes('hit'); i++) { ev = C.step(run, dir, 1 / HZ); assert.ok(Math.abs(run.lateral) <= limit + 1e-6); }
    assert.ok(ev.includes('hit'));
    assert.equal(run.hits, hit);
    assert.equal(run.mult, 1);
    assert.equal(C.hitsLeft(run), T.MAX_HITS - hit);
    assert.equal(run.done, hit === T.MAX_HITS);
    assert.equal(ev.includes('out'), hit === T.MAX_HITS);
  }
  const frozen = { x: run.x, z: run.z, score: run.score, t: run.t };
  assert.deepEqual(C.step(run, 1, 1), [], 'nothing happens after the run is over');
  assert.deepEqual({ x: run.x, z: run.z, score: run.score, t: run.t }, frozen);
});

test('street distance: each kilometre raises the multiplier cap, the pay rate and the speed', () => {
  const { setup } = stock();
  let run = go(straight(500), setup);
  assert.equal(C.multCap(run), T.COMBO_MAX);
  let ev = drive(run, (r) => Math.cos(r.t * 3.2) * 0.6, 200);
  const kms = ev.filter((e) => e === 'km').length;
  assert.ok(kms >= 2 && run.km === kms && run.dist >= kms * 1000);
  assert.equal(C.multCap(run), T.COMBO_MAX + kms * T.COMBO_MAX_PER_KM);
  assert.ok(run.bestMult > T.COMBO_MAX, 'the multiplier went past the first cap: x' + run.bestMult.toFixed(1));
  assert.equal(run.kmMarks.length, kms, 'the score is noted at every marker');
  for (let k = 1; k < kms; k++) assert.ok(run.kmMarks[k] > run.kmMarks[k - 1]);
  // the pace: +SPEED_PER_KM a kilometre up to HARD_KM, then SPEED_PER_KM_LATE a kilometre for good
  const road = straight(500);
  near(C.paceAt(road, 0), 1); near(C.paceAt(road, 3000), 1 + 3 * T.SPEED_PER_KM);
  near(C.paceAt(road, T.HARD_KM * 1000), 1 + T.HARD_KM * T.SPEED_PER_KM);
  near(C.paceAt(road, (T.HARD_KM + 5) * 1000), 1 + T.HARD_KM * T.SPEED_PER_KM + 5 * T.SPEED_PER_KM_LATE);
  assert.ok(T.SPEED_PER_KM_LATE > 0 && T.SPEED_PER_KM_LATE < T.SPEED_PER_KM, 'it never stops rising, so every run ends');
  const fast = go(road, setup);
  drive(fast, () => 0, 30);
  const v0 = fast.speed;
  drive(fast, () => 0, 200);
  assert.ok(fast.dist > 5000 && v0 < fast.speed);
  assert.ok(Math.abs(fast.speed / (setup.top * C.paceAt(road, fast.dist)) - 1) < 0.02, 'flat out, the car runs at its top speed times the pace');
  // a venue track: its own starting speed and a faster rise per kilometre, to the same HARD_KM
  for (const id of DT.tracks.ids) {
    const r = C.trackRoad(id);
    assert.deepEqual(r.speed, { top: T.TRACK_SPEED[id], perKm: T.TRACK_SPEED_PER_KM });
    assert.ok(T.TRACK_SPEED[id] > 0.8 && T.TRACK_SPEED_PER_KM > T.SPEED_PER_KM, id + ' speeds up faster than the street');
  }
});

test('drift pay rises with every kilometre: short runs pay little, long runs a lot', () => {
  // the rates: x1 in the first kilometre, rising every kilometre, holding from the last entry
  assert.equal(C.payRate(0), 1);
  for (let k = 1; k < T.PAY_PER_KM.length; k++) assert.ok(C.payRate(k) > C.payRate(k - 1), 'km ' + (k + 1));
  assert.equal(C.payRate(T.PAY_PER_KM.length + 5), T.PAY_PER_KM[T.PAY_PER_KM.length - 1]);
  assert.equal(T.PAY_PER_KM.length, T.HARD_KM, 'pay stops rising where the road stops getting harder');
  // each kilometre's points pay at its own rate
  const { s, car, setup } = stock();
  const run = go(straight(500), setup);
  Object.assign(run, { score: 9000, kmMarks: [2000, 5000], km: 2, dist: 2500 });
  const res = C.payout(s, run), inc = G.expectedIncome(s);
  near(res.seconds, (2000 * C.payRate(0) + 3000 * C.payRate(1) + 4000 * C.payRate(2)) / T.POINTS_PER_SECOND);
  near(C.paySeconds(run), res.seconds);
  assert.deepEqual(res.perKm.map((k) => [k.km, k.points, k.rate]), [[1, 2000, 1], [2, 3000, C.payRate(1)], [3, 4000, C.payRate(2)]]);
  near(res.perKm.reduce((t, k) => t + k.cash, 0), res.cash);
  near(res.cash, res.seconds * inc);
  assert.equal(res.rate, C.payRate(2));
});

test('drift pay keeps the intended pace: an average test driver in each venue\'s own car earns about that venue\'s drift rate', () => {
  // each venue is priced for a player who earns `drift` times its income while drifting (tools/sim.js --bar plays at
  // exactly that). The driver's car is the venue's newest model with every part at the venue's cap.
  const RANK = [1, 4, 7, 10, 13, 15, 18], OVERHEAD = 8;   // about the rank a player has there; seconds between runs
  const earn = (model, stage, rank) => {
    const s = richMine(), car = s.cars[0];
    car.model = model;
    for (const p of D.PARTS) car.parts[p.id] = stage;
    s.street.cred = D.RANKS[rank].cred;
    const setup = C.carSetup(s, car);
    let seconds = 0, time = 0, km = 0;
    for (let seed = 1; seed <= 12; seed++) {
      const run = go(C.newRoad(G.seeded(seed), seed % 2 ? 'pass' : 'city'), setup);
      drive(run, (r) => C.drifter(r, 0.7), 1500);
      seconds += C.paySeconds(run); time += run.t + OVERHEAD; km += run.dist / 12000;
    }
    return { rate: seconds / time, km };
  };
  const first = earn('kumo', 0, 0), out = [];
  D.VENUES.forEach((v, i) => {
    assert.ok(v.drift > 0 && (!i || v.drift > D.VENUES[i - 1].drift), v.id + ' is priced for more drift income than the venue before');
    const got = earn(v.cars[v.cars.length - 1], v.stage, RANK[i]), next = D.VENUES[i + 1] ? D.VENUES[i + 1].drift : v.drift * 1.15;
    out.push(`${v.name} x${got.rate.toFixed(1)} of x${v.drift} (${got.km.toFixed(1)} km)`);
    // the finished car of a venue should earn between that venue's rate and a bit past the next one's
    assert.ok(got.rate > v.drift * 0.65 && got.rate < next * 1.5, v.id + ': x' + got.rate.toFixed(1) + ' against x' + v.drift + ' to x' + next);
    assert.ok(Math.abs(got.km / v.bar - 1) < 0.4, v.id + ': the run to aim for (' + v.bar + ' km) is about what this driver does (' + got.km.toFixed(1) + ' km)');
  });
  console.log(`   an average test driver's drift income: first runs in a stock Kumo x${first.rate.toFixed(1)} (${first.km.toFixed(1)} km); in each venue's finished car: ${out.join(', ')}`);
  assert.ok(first.rate > D.VENUES[0].drift * 0.5 && first.rate < D.VENUES[0].drift, 'the first runs pay a little under the Parking Lot\'s rate');
});

test('street runs: test drivers get a good way down every road, and a built car scores faster than a stock one', () => {
  const s = rich(), car = s.cars[0];
  const rate = {};
  for (const build of [0, 3, 5]) {
    for (const p of D.PARTS) car.parts[p.id] = build;
    const setup = C.carSetup(s, car);
    let t = 0, score = 0, dist = 0;
    for (let seed = 1; seed <= 10; seed++) {
      const run = go(C.newRoad(G.seeded(seed)), setup);
      drive(run, (r) => C.drifter(r, 0.7), 900);
      assert.ok(run.done && run.hits === T.MAX_HITS, 'every run ends on the last allowed touch');
      t += run.t; score += run.score; dist += run.dist;
    }
    rate[build] = score / t;
    console.log(`   ${D.PART_STAGES[build].padEnd(6)} car: lasts ${(t / 10).toFixed(0)} s, ${(dist / 10000).toFixed(1)} km, ${(score / 10).toFixed(0)} points, ${rate[build].toFixed(0)} points a second (averages over 10 roads)`);
    assert.ok(dist / 10 > 1000, 'the road is drivable');
  }
  assert.ok(rate[3] > rate[0] * 1.3 && rate[5] > rate[3], 'upgrades pay on the street');
});

test('power counts at every stage; the angle kit\'s latest stages change the steering only a little', () => {
  assert.equal(C.handling(T.HANDLING_STAGES), T.HANDLING_STAGES);
  near(C.handling(T.HANDLING_STAGES + 1), T.HANDLING_STAGES + T.HANDLING_EXTRA);
  for (let st = 0; st <= T.HANDLING_STAGES; st++) assert.equal(C.handling(st), st);
  const s = rich(), car = s.cars[0], at = (n) => { for (const p of D.PARTS) car.parts[p.id] = n; return C.carSetup(s, car); };
  const works = at(T.HANDLING_STAGES), top = at(D.PART_MAX), late = D.PART_MAX - T.HANDLING_STAGES;
  near(top.push - works.push, T.PUSH * late * (T.ENGINE.push + T.TURBO.push), 1e-9);
  near(top.top - works.top, T.TOP_SPEED * late * (T.ENGINE.top + T.TURBO.top), 1e-9);
  near(top.lock / works.lock, (T.LOCK + T.LOCK_PER_ANGLE * C.handling(D.PART_MAX)) / (T.LOCK + T.LOCK_PER_ANGLE * T.HANDLING_STAGES), 1e-9);
  assert.ok(top.grip > works.grip && top.response > works.response && top.bonus > works.bonus, 'tires, suspension and the score bonus count in full too');
});

test('street setup: parts, the model and the driver change the car on the road', () => {
  const s = rich(), car = s.cars[0];
  car.model = 'kumo';
  const a = C.carSetup(s, car);
  near(a.top, T.TOP_SPEED); near(a.push, T.PUSH); near(a.grip, T.GRIP); near(a.spin, T.SPIN);
  near(a.lock, T.LOCK * (1 + T.AGILE_LOCK * G.model('kumo').drive.agile));
  // each part has a job: Engine and Turbo are power, Tires, Suspension and the Angle kit are control, Stance is score
  const only = (id, n) => { for (const p of D.PARTS) car.parts[p.id] = p.id === id ? n : 0; return C.carSetup(s, car); };
  const e = only('engine', 2), t = only('turbo', 2), ti = only('tires', 2), su = only('suspension', 2), an = only('angle', 2), st = only('stance', 2);
  near(e.push / a.push, 1 + 2 * T.ENGINE.push); near(e.top / a.top, 1 + 2 * T.ENGINE.top);
  near(t.push / a.push, 1 + 2 * T.TURBO.push); near(t.top / a.top, 1 + 2 * T.TURBO.top);
  assert.ok(T.ENGINE.push > T.TURBO.push && T.TURBO.top > T.ENGINE.top, 'the engine is acceleration, the turbo top speed');
  assert.ok(e.spin > a.spin && t.spin > a.spin, 'power alone spins more of itself away in a slide');
  near(ti.grip / a.grip, 1 + 2 * T.GRIP_PER_TIRES); assert.ok(ti.spin < a.spin);
  near(su.response / a.response, 1 + 2 * T.RESPONSE_PER_SUSP);
  near(an.maxSlip - a.maxSlip, 2 * T.SLIP_PER_ANGLE); assert.ok(an.lock > a.lock);
  near(ti.bonus / a.bonus, 1 + 2 * T.BONUS_PER_TIRES); near(st.bonus / a.bonus, 1 + 2 * T.BONUS_PER_STANCE);
  for (const u of [e, t, su, an]) near(u.bonus, a.bonus);
  for (const u of [ti, su, an, st]) { near(u.push, a.push); near(u.top, a.top); }
  // models: each newer one has more power out of the box, and its own character
  only('engine', 0);
  let last = a;
  for (const m of D.MODELS.slice(1)) {
    car.model = m.id;
    const u = C.carSetup(s, car);
    assert.ok(u.push > last.push && u.top > last.top, m.name + ' has more power than the model before it');
    assert.ok(u.grip > a.grip && u.response >= a.response * (1 - T.AGILE_RESPONSE), m.name + ' brings some control with its power');
    last = u;
  }
  car.model = 'kaiju';
  near(C.carSetup(s, car).push, T.PUSH * (1 + T.ENGINE.push * 4), 1e-9);   // a stock Kaiju pulls like a Kumo with Engine 4
  car.model = 'hachi'; const nimble = C.carSetup(s, car);
  car.model = 'kaze'; const steady = C.carSetup(s, car);
  assert.ok(nimble.lock > steady.lock && nimble.response > steady.response, 'a small car turns in and answers quicker');
  assert.ok(steady.grip > nimble.grip, 'a long one holds its line better');
  assert.ok(Math.abs(nimble.lock / steady.lock - 1) < 0.1 && Math.abs(nimble.response / steady.response - 1) < 0.15, 'but the character is mild');
  // the bars in the Drift menu
  car.model = 'kumo';
  assert.deepEqual(C.bars(only('engine', 0)), { power: 0, control: 0 });
  car.model = 'kaiju'; for (const p of D.PARTS) car.parts[p.id] = D.PART_MAX;
  const best = C.bars(C.carSetup(s, car));
  assert.equal(best.power, 1); assert.ok(best.control > 0.85);
  const pw = C.bars(only('turbo', D.PART_MAX)), ct = C.bars(only('tires', D.PART_MAX));
  assert.ok(pw.power > ct.power && ct.control > pw.control);
  // the driver: skill and flair add to the score
  car.model = 'kumo';
  const b = only('engine', 0);
  G.driverOf(s, car).skill += 40;
  assert.ok(C.carSetup(s, car).bonus > b.bonus);
});

test('street speed: the car pulls away from a slow roll, builds speed on the straight and loses it in the drift', () => {
  const { s, car, setup } = stock();
  const run = go(straight(500), setup);
  assert.equal(run.speed, T.START_SPEED);
  assert.ok(T.START_SPEED < setup.top * 0.3, 'a slow roll');
  drive(run, () => 0, 1);
  const v1 = run.speed;
  assert.ok(v1 > T.START_SPEED + setup.push * 0.8 && run.accel > 0, 'it pulls away');
  drive(run, () => 0, 30);
  assert.ok(Math.abs(run.speed / (setup.top * C.paceAt(run.road, run.dist)) - 1) < 0.03 && Math.abs(run.accel) < 0.3, 'and runs out near its top speed: ' + (run.speed * 3.6).toFixed(0) + ' km/h');
  // a slide scrubs speed off, more so the bigger the angle
  const top = run.speed;
  drive(run, (r) => Math.cos(r.t * 3.2), 0.5);
  assert.ok(run.accel < -2 && run.speed < top, 'thrown sideways at speed, it slows hard');
  const shallow = C.driftSpeed(setup, 0.3), deep = C.driftSpeed(setup, 0.6);
  assert.ok(deep < shallow && shallow < setup.top * 0.9 && deep > setup.top * 0.45, (shallow * 3.6).toFixed(0) + ' and ' + (deep * 3.6).toFixed(0) + ' km/h');
  // straightening up, it pulls again
  drive(run, (r) => Math.cos(r.t * 3.2), 4);
  const slow = run.speed;
  drive(run, () => 0, 2.5);
  assert.ok(run.speed > slow + 3, 'out of the slide it accelerates: ' + (slow * 3.6).toFixed(0) + ' to ' + (run.speed * 3.6).toFixed(0) + ' km/h');
  // a built car: about twice the push, a higher top speed, and more speed held sideways
  for (const p of D.PARTS) car.parts[p.id] = D.PART_MAX;
  const built = C.carSetup(s, car);
  assert.ok(built.push > setup.push * 1.8 && built.top > setup.top * 1.15);
  assert.ok(C.driftSpeed(built, 0.6) > deep * 1.2, 'held in a deep drift: ' + (deep * 3.6).toFixed(0) + ' km/h stock, ' + (C.driftSpeed(built, 0.6) * 3.6).toFixed(0) + ' built');
  const a = go(straight(500), setup), b = go(straight(500), built);
  drive(a, () => 0, 3); drive(b, () => 0, 3);
  assert.ok(b.speed > a.speed * 1.25, 'three seconds from the start: ' + (a.speed * 3.6).toFixed(0) + ' km/h stock, ' + (b.speed * 3.6).toFixed(0) + ' built');
  // power without tyres spins away in the slide; tyres put it down
  for (const p of D.PARTS) car.parts[p.id] = ['engine', 'turbo'].includes(p.id) ? D.PART_MAX : 0;
  const bare = C.carSetup(s, car);
  assert.ok(bare.spin > built.spin && C.driftSpeed(bare, 0.6) < C.driftSpeed(built, 0.6));
});

test('angle on a built car: it sits at a bigger angle on the same line, eased in, and a quick turn of the wheel swings the tail out', () => {
  const { s, car, setup } = stock();
  assert.equal(setup.gain, 1); assert.equal(setup.swing, 0);   // a stock car has neither
  const F = T.FEEL, only = (ids, n) => { for (const p of D.PARTS) car.parts[p.id] = ids.includes(p.id) ? n : 0; return C.carSetup(s, car); };
  assert.deepEqual(G.feel(s), F);
  near(only(['angle'], 3).gain, 1 + F.angle * 3 * T.GAIN_PER_ANGLE); near(only(['engine', 'turbo'], 2).gain, 1 + F.angle * 4 * T.GAIN_PER_POWER);
  near(only(['angle'], 3).swing, F.swing * 3 * T.SWING_PER_ANGLE); near(only(['engine'], 2).swing, F.swing * 2 * T.SWING_PER_POWER);
  assert.equal(only(['tires', 'suspension', 'stance'], D.PART_MAX).gain, 1, 'the other parts leave the angle alone');
  const all = D.PARTS.map((p) => p.id);
  // the feel sliders (testing tools): how much of each is used, kept in the save
  assert.deepEqual(G.setFeel(s, 'angle', 1), { angle: 1, swing: F.swing });
  near(only(all, D.PART_MAX).gain, 1 + T.GAIN_PER_ANGLE * C.handling(D.PART_MAX) + T.GAIN_PER_POWER * 2 * D.PART_MAX);
  G.setFeel(s, 'swing', 5); assert.equal(G.feel(s).swing, 1, 'kept in range');
  assert.deepEqual(G.feel(G.load(G.serialize(s), 0)), { angle: 1, swing: 1 });
  G.setFeel(s, 'angle', 0); G.setFeel(s, 'swing', 0);
  const flat = only(all, D.PART_MAX);
  assert.equal(flat.gain, 1); assert.equal(flat.swing, 0);
  delete s.settings.feel;
  // the same steering on the same car, with and without the gain: the same line and speed, a bigger angle
  const built = only(all, D.PART_MAX), plain = Object.assign({}, built, { gain: 1 });
  const a = go(straight(500), built), b = go(straight(500), plain);
  let big = 0, small = 0;
  for (let i = 0; i < HZ * 8; i++) {
    const st = Math.cos(a.t * 2.4) * 0.5;
    C.step(a, st, 1 / HZ); C.step(b, st, 1 / HZ);
    big = Math.max(big, Math.abs(a.slip)); small = Math.max(small, Math.abs(b.slip));
    assert.ok(Math.abs(a.slip) <= built.maxSlip + 1e-9);
    near(a.nose, a.va + a.slip);
  }
  near(a.x, b.x); near(a.z, b.z); near(a.speed, b.speed); near(a.lag, b.lag);
  assert.ok(a.score > b.score * 1.1, 'and it scores more for it');
  assert.ok(big > small * 1.15 && big < small * 2, 'biggest angle: ' + (small * 57.3).toFixed(0) + ' deg without, ' + (big * 57.3).toFixed(0) + ' with');
  // the extra angle eases in: thrown sideways, the nose is at first where the steering puts it, then rotates out
  const c = go(straight(500), built), d = go(straight(500), plain);
  drive(c, () => 0, 3); drive(d, () => 0, 3);
  drive(c, () => 1, 0.12); drive(d, () => 1, 0.12);
  assert.ok(Math.abs(c.slip) < Math.abs(d.slip) * 1.25, 'a quick flick is hardly amplified');
  drive(c, () => 0.45, 1.5); drive(d, () => 0.45, 1.5);
  assert.ok(Math.abs(c.slip) > Math.abs(d.slip) * 1.3, 'a held slide is: ' + (Math.abs(d.slip) * 57.3).toFixed(0) + ' deg to ' + (Math.abs(c.slip) * 57.3).toFixed(0));
  // swing: a sudden turn of the wheel turns the car further than the same turn without it
  const quick = go(straight(500), Object.assign({}, built, { swing: 0.03 })), slow = go(straight(500), Object.assign({}, built, { swing: 0 }));
  drive(quick, () => 0, 3); drive(slow, () => 0, 3);
  const h0 = quick.h;
  drive(quick, () => 1, 0.25); drive(slow, () => 1, 0.25);
  assert.ok(Math.abs(quick.h - h0) > Math.abs(slow.h - h0) * 1.05 && Math.abs(quick.lag) > Math.abs(slow.lag), 'the nose is thrown further');
});

test('upgrades make the street easier: for drivers with human faults a built car gets further, and a newer model is no harder', () => {
  const s = rich(), car = s.cars[0];
  const drivers = [(r) => C.human(r), (r) => C.human(r, C.LATE), (r) => C.drifter(r, 0.7)];
  const far = (model, n) => {
    car.model = model;
    for (const p of D.PARTS) car.parts[p.id] = n;
    const setup = C.carSetup(s, car);
    return drivers.map((drv) => {
      let d = 0;
      for (let seed = 1; seed <= 8; seed++) {
        const run = go(C.newRoad(G.seeded(seed)), setup);
        for (let i = 0; i < HZ * 900 && !run.done && run.dist < 14000; i++) C.step(run, drv(run), 1 / HZ);
        d += run.dist / 8000;
      }
      return d;
    });
  };
  const gm = (a, b) => Math.exp(a.reduce((t, x, i) => t + Math.log(x / b[i]), 0) / a.length);
  const stockKm = far('kumo', 0), half = far('kumo', 4), built = far('kumo', D.PART_MAX), last = far('kaiju', 0), lastBuilt = far('kaiju', D.PART_MAX);
  const show = (a) => a.map((x) => x.toFixed(1)).join(' / ');
  console.log(`   three test drivers, km: stock Kumo ${show(stockKm)}, half built ${show(half)}, fully built ${show(built)} (x${gm(built, stockKm).toFixed(2)}); stock Kaiju ${show(last)}, fully built ${show(lastBuilt)}`);
  assert.ok(gm(half, stockKm) > 1.2, 'half built gets further');
  assert.ok(gm(built, stockKm) > 1.4 && gm(built, stockKm) < 2.2, 'fully built gets about half as far again or more: x' + gm(built, stockKm).toFixed(2));
  assert.ok(gm(last, stockKm) > 0.9, 'the last model, stock, is no harder than the first');
  assert.ok(gm(lastBuilt, last) > 1.3);
});

test('each car keeps its own furthest run on each map', () => {
  const s = richMine();
  G.buyMyCar(s, 'hachi');
  const [a, b] = G.myCars(s);
  const finish = (car, dist, map) => { const run = go(C.newRoad(G.seeded(1)), C.carSetup(s, car)); Object.assign(run, { score: 100, t: 10, dist, done: true, map }); return C.collect(s, car, run); };
  assert.ok(finish(a, 2400, 'pass').carBest);
  assert.ok(!finish(a, 1800, 'pass').carBest, 'a shorter run is no best');
  assert.ok(finish(a, 900, 'downtown').carBest, 'kept per map');
  const first = finish(b, 1200, 'pass');
  assert.ok(first.carBest && !first.bestDist, 'a best for this car, though not for you');
  assert.deepEqual(a.best, { pass: 2400, downtown: 900 });
  assert.deepEqual(b.best, { pass: 1200 });
  const back = G.load(G.serialize(s), 0);
  assert.deepEqual(G.myCars(back).map((c) => c.best), G.myCars(s).map((c) => c.best), 'saved and loaded');
});

test('street payout: points buy seconds of team income, the driver gets double seat time, records are kept', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0], d = G.driverOf(s, car);
  const run = C.newRun(C.newRoad(G.seeded(1)), C.carSetup(s, car));
  Object.assign(run, { score: 7000, t: 50, hits: 3, dist: 1234, done: true });
  const income = G.expectedIncome(s);
  const res = C.payout(s, run);
  near(res.seconds, 7000 * C.payRate(0) / T.POINTS_PER_SECOND, 1e-9);   // never reached a marker: all of it at the first kilometre's rate
  near(res.cash, income * res.seconds);
  assert.ok(res.out);
  const cash = s.cash, xp = G.totalXP(d);
  const got = C.collect(s, car, run);
  near(s.cash - cash, got.cash);
  near(G.totalXP(d) - xp, 50 * T.XP_MULT);
  assert.equal(got.levels, d.level - 1);
  assert.ok(got.bestScore && got.bestDist);
  assert.equal(got.cred, 12 * D.CRED_PER_100M + Math.floor(7 * D.CRED_PER_1000_POINTS) + 2 * D.CRED_NEW_BEST, 'distance + points + two records');
  assert.deepEqual(s.street, { runs: 1, cred: got.cred, best: { pass: { score: 7000, dist: 1234 } } });
  run.score = 5000; run.dist = 2000;
  const next = C.collect(s, car, run);
  assert.ok(!next.bestScore && next.bestDist);
  assert.equal(next.cred, 20 + Math.floor(5 * D.CRED_PER_1000_POINTS) + D.CRED_NEW_BEST);
  assert.deepEqual(s.street, { runs: 2, cred: got.cred + next.cred, best: { pass: { score: 7000, dist: 2000 } } });
  // records are kept per map: the first run on another map sets both of its records
  run.map = 'track:lot'; run.score = 100; run.dist = 300;
  const other = C.collect(s, car, run);
  assert.ok(other.bestScore && other.bestDist);
  assert.deepEqual(s.street.best, { pass: { score: 7000, dist: 2000 }, 'track:lot': { score: 100, dist: 300 } });
  assert.deepEqual(G.load(G.serialize(s), 0).street, s.street);
});

test('venue pace: each venue has a run to aim for, and a stock car\'s first runs are worth having', () => {
  for (let i = 0; i < D.VENUES.length; i++) {
    const v = D.VENUES[i];
    assert.ok(v.bar > 0 && v.cash > 0, v.id);
    if (i) assert.ok(v.bar >= D.VENUES[i - 1].bar, v.id + ' asks for runs at least as long as the venue before');
  }
  const { s, car, setup } = stock();
  let seconds = 0, time = 0;
  for (let seed = 1; seed <= 10; seed++) {
    const run = go(C.newRoad(G.seeded(seed)), setup);
    drive(run, (r) => C.drifter(r, 0.7), 90);   // the first minute and a half
    seconds += C.payout(s, run).seconds; time += run.t;
  }
  console.log(`   a stock-car test driver's first minute and a half is worth ${(seconds / time).toFixed(1)} times the venue's income`);
  assert.ok(seconds / time > 0.3 && seconds / time < 5);
});

/* ---------- Street cred and cosmetics ---------- */

test('street cred: ranks only go up, each needs more than the last, and a new rank reports what it puts on sale', () => {
  const creds = D.RANKS.map((r) => r.cred);
  assert.equal(creds[0], 0);
  assert.deepEqual(creds, creds.slice().sort((a, b) => a - b));
  assert.equal(new Set(creds).size, creds.length);
  assert.equal(G.rankOf(0).index, 0);
  assert.equal(G.rankOf(D.RANKS[1].cred - 1).index, 0);
  assert.equal(G.rankOf(D.RANKS[1].cred).index, 1);
  near(G.rankOf((D.RANKS[1].cred + D.RANKS[2].cred) / 2).progress, 0.5);
  const top = G.rankOf(1e9);
  assert.equal(top.index, D.RANKS.length - 1);
  assert.equal(top.next, null);
  const s = teamStart(G.newState(0));
  let r = G.addCred(s, D.RANKS[1].cred - 1);
  assert.equal(r.after.index, 0);
  assert.deepEqual(r.unlocked, []);
  r = G.addCred(s, D.RANKS[3].cred);
  assert.equal(r.before.index, 0);
  assert.equal(r.after.index, 3);
  // a rank puts whole tiers on sale, with all their items
  const want = Object.keys(D.COSMETIC_TIERS).flatMap((k) => D.COSMETIC_TIERS[k].filter((t) => t.rank >= 1 && t.rank <= 3).map((t) => k + ':' + t.id)).sort();
  assert.deepEqual(r.unlocked.map((u) => u.kind + ':' + u.tier.id).sort(), want);
  assert.ok(want.length > 0);
  for (const u of r.unlocked) assert.ok(u.items.length > 0 && u.items.every((c) => c.tier === u.tier.id && c.rank === u.tier.rank), u.tier.id);
  G.addCred(s, -50);
  assert.equal(G.rank(s).index, 3, 'cred never goes down');
  // idling earns none
  const cred = s.street.cred;
  G.earn(s, 1e9); G.awayXP(s, 3600);
  assert.equal(s.street.cred, cred);
});

test('cosmetics data: set prices, dearer at higher ranks, every rank needed exists, new cars use free paint', () => {
  for (const list of [D.PAINTS, D.RIMS, D.KITS]) {
    assert.equal(new Set(list.map((c) => c.id)).size, list.length);
    for (const c of list) assert.ok(c.cost >= 0 && c.rank >= 0 && c.rank < D.RANKS.length, c.id);
    const paid = list.filter((c) => c.cost > 0);
    for (let i = 1; i < paid.length; i++) assert.ok(paid[i].rank >= paid[i - 1].rank && paid[i].cost >= paid[i - 1].cost, 'later unlocks cost more: ' + paid[i].id);
  }
  for (const id of D.FACTORY_PAINTS) assert.equal(G.cosmetic('paint', id).cost, 0);
  const s = rich();
  for (let i = 0; i < 4; i++) { G.buySlot(s); G.buyCar(s, 'kumo'); }
  assert.equal(new Set(s.cars.map((c) => c.paint)).size, 5, 'five cars, five different factory paints');
  for (const c of s.cars) { assert.equal(c.color, G.cosmetic('paint', c.paint).color); assert.equal(c.rims, 'steel'); assert.equal(c.kit, 'stock'); }
});

test('cosmetics: locked until the rank, bought once with cash; looks add venue style and nothing else', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0];
  const before = { style: G.carStyle(s, car), crash: G.carCrashRate(s, car), setup: C.carSetup(s, car), income: G.expectedIncome(s) };
  s.cash = 1e12;
  assert.ok(!G.cosmeticUnlocked(s, 'paint', 'midnight'));
  assert.equal(G.buyCosmetic(s, car.id, 'paint', 'midnight'), false, 'rank too low');
  assert.equal(G.applyCosmetic(s, car.id, 'paint', 'midnight'), false, 'not owned');
  G.addCred(s, D.RANKS[D.RANKS.length - 1].cred);
  s.cash = 100;
  assert.equal(G.buyCosmetic(s, car.id, 'paint', 'midnight'), false, 'not enough cash');
  s.cash = 1e12;
  const cost = G.cosmeticCost('paint', 'midnight');
  assert.ok(G.buyCosmetic(s, car.id, 'paint', 'midnight'));
  near(1e12 - s.cash, cost);
  assert.equal(car.paint, 'midnight');
  assert.equal(car.color, G.cosmetic('paint', 'midnight').color);
  assert.equal(G.buyCosmetic(s, car.id, 'paint', 'midnight'), false, 'already owned');
  assert.ok(G.buyCosmetic(s, car.id, 'rims', 'bronze') && G.buyCosmetic(s, car.id, 'kit', 'drift'));
  assert.equal(car.rims, 'bronze'); assert.equal(car.kit, 'drift');
  // upgrades do not change a cosmetic's price
  for (const p of D.PARTS) car.parts[p.id] = D.PART_MAX;
  assert.equal(G.cosmeticCost('paint', 'midnight'), cost);
  assert.equal(G.cosmeticCost('kit', 'pro', car.model), G.cosmetic('kit', 'pro').cost * G.model(car.model).kitScale);
  for (const p of D.PARTS) car.parts[p.id] = 0;
  // looks: the bonuses of paint, rims and kit add up on the style this car scores at the venue...
  const looks = 1 + G.cosmetic('paint', 'midnight').style + G.cosmetic('rims', 'bronze').style + G.cosmetic('kit', 'drift').style;
  near(G.looksMult(car), looks);
  near(G.carStyle(s, car) / before.style, looks);
  assert.ok(looks > 1.2);
  // ...and change nothing else: crash rate and how the car drives and scores on the street stay the same
  assert.deepEqual({ crash: G.carCrashRate(s, car), setup: C.carSetup(s, car) }, { crash: before.crash, setup: before.setup });
  // the bonus is the best tier owned, whatever the car wears: free looks keep it
  G.applyCosmetic(s, car.id, 'paint', 'red'); G.applyCosmetic(s, car.id, 'rims', 'steel'); G.applyCosmetic(s, car.id, 'kit', 'stock');
  near(G.looksMult(car), looks);
  near(G.carStyle(s, car) / before.style, looks);
  // a second item of the same tier adds nothing; a better tier replaces the bonus (it doesn't stack)
  assert.equal(G.cosmetic('paint', 'burnt').tier, G.cosmetic('paint', 'midnight').tier);
  assert.equal(G.cosmeticCost('paint', 'burnt'), cost, 'same tier, same price');
  assert.ok(G.buyCosmetic(s, car.id, 'paint', 'burnt'));
  near(G.looksMult(car), looks);
  assert.ok(G.buyCosmetic(s, car.id, 'paint', 'gold'));
  G.applyCosmetic(s, car.id, 'paint', 'white');   // not owned: refused, the car keeps gold
  assert.equal(car.paint, 'gold');
  G.applyCosmetic(s, car.id, 'paint', 'midnight');
  near(G.looksMult(car), looks - G.cosmetic('paint', 'midnight').style + G.cosmetic('paint', 'gold').style);
  assert.equal(G.bestTier(car, 'paint').id, 'custom');
  assert.equal(G.bestTier(car, 'glow'), null);
  for (const [k, list] of [['paint', D.PAINTS], ['rims', D.RIMS], ['kit', D.KITS], ['glow', D.GLOWS]]) {
    assert.ok(list.filter((c) => c.cost === 0).every((c) => !c.style && !c.tier), 'free items give nothing');
    const tiers = D.COSMETIC_TIERS[k];
    for (const c of list.filter((x) => x.cost > 0)) {
      const t = G.cosmeticTier(k, c.tier);
      assert.ok(t, c.id + ' has a tier');
      assert.deepEqual([c.style, c.cost, c.rank], [t.style, t.cost, t.rank], c.id + ' takes its tier\'s numbers');
    }
    for (let i = 0; i < tiers.length; i++) {
      assert.ok(list.some((c) => c.tier === tiers[i].id), tiers[i].id + ' has items');
      if (i) assert.ok(tiers[i].style > tiers[i - 1].style && tiers[i].cost > tiers[i - 1].cost && tiers[i].rank > tiers[i - 1].rank, 'better tiers cost more and come later: ' + tiers[i].id);
    }
  }
});

test('cosmetics are bought per car and made for one model: a trade-up starts the car on free looks', () => {
  const s = rich();
  G.addCred(s, 1e6);
  G.buySlot(s); G.buyCar(s, 'kumo');
  const [a, b] = s.cars;
  for (const [k, id] of [['paint', 'black'], ['rims', 'six'], ['kit', 'street'], ['glow', 'cyan']]) assert.ok(G.buyCosmetic(s, a.id, k, id), k);
  assert.deepEqual(a.owned, { paint: ['black'], rims: ['six'], kit: ['street'], glow: ['cyan'] });
  assert.deepEqual(b.owned, { paint: [], rims: [], kit: [], glow: [] });
  s.cash = 1e12;   // small enough for exact sums
  let cash = s.cash;
  // the other car does not own them: it cannot just wear them, and buying them costs the full price again
  for (const [k, id] of [['paint', 'black'], ['rims', 'six'], ['kit', 'street'], ['glow', 'cyan']]) {
    assert.ok(!G.ownsCosmetic(b, k, id) && G.ownsCosmetic(a, k, id));
    assert.equal(G.applyCosmetic(s, b.id, k, id), false, k + ' is not this car\'s');
    assert.ok(G.buyCosmetic(s, b.id, k, id));
    near(cash - s.cash, G.cosmeticCost(k, id, b.model)); cash = s.cash;
  }
  // free items are everyone's, and a car swaps between what it owns for nothing
  assert.ok(G.applyCosmetic(s, b.id, 'paint', 'blue') && G.applyCosmetic(s, b.id, 'kit', 'stock') && G.applyCosmetic(s, b.id, 'paint', 'black'));
  assert.equal(s.cash, cash, 'applying is free');
  // a trade-up: every look was made for the old model, so the car starts on free ones and loses their bonus
  const styleBefore = G.carStyle(s, a), ratio = G.tradeStyle(s, a.id, 'hachi');
  assert.ok(G.tradeCar(s, a.id, 'hachi'));
  assert.deepEqual([a.paint, a.rims, a.glow, a.kit], ['red', 'steel', 'none', 'stock']);
  assert.equal(a.color, G.cosmetic('paint', 'red').color, 'a paid paint falls back to Factory Red');
  assert.deepEqual(a.owned, { paint: [], rims: [], kit: [], glow: [] });
  assert.equal(G.looksMult(a), 1);
  near(G.carStyle(s, a) / styleBefore, ratio, 1e-9, 'tradeStyle is the style straight after the trade');
  assert.ok(ratio > 1, 'the new car beats the old one even with its looks gone');
  assert.ok(G.ownsCosmetic(b, 'kit', 'street') && G.ownsCosmetic(b, 'paint', 'black'), 'the other car keeps its own looks');
  // every kind is priced for the model, the same way
  for (const [k, id] of [['paint', 'black'], ['rims', 'six'], ['kit', 'street'], ['glow', 'cyan']]) {
    near(G.cosmeticCost(k, id, 'hachi'), G.cosmetic(k, id).cost * G.model('hachi').kitScale, 1e-9, k);
    assert.ok(G.cosmeticCost(k, id, 'hachi') > G.cosmeticCost(k, id, 'kumo'), k + ' costs more on a better car');
    cash = s.cash;
    assert.ok(G.buyCosmetic(s, a.id, k, id));
    near(cash - s.cash, G.cosmeticCost(k, id, 'hachi'));
  }
  // a free factory colour stays through a trade-up
  G.applyCosmetic(s, b.id, 'paint', 'blue');
  assert.ok(G.tradeCar(s, b.id, 'hachi'));
  assert.equal(b.paint, 'blue');
  // saved and loaded; anything a car does not own falls back
  const back = G.load(G.serialize(s), 0);
  assert.deepEqual(back.cars.map((c) => [c.paint, c.rims, c.kit, c.glow, c.owned]), s.cars.map((c) => [c.paint, c.rims, c.kit, c.glow, c.owned]));
  const raw = JSON.parse(G.serialize(s));
  raw.cars[0].paint = 'blood'; raw.cars[0].rims = 'neon'; raw.cars[0].kit = 'pro'; raw.cars[0].owned.paint.push('nope', 'red');
  const fixed = G.load(raw, 0);
  assert.deepEqual([fixed.cars[0].paint, fixed.cars[0].rims, fixed.cars[0].kit], [D.FACTORY_PAINTS[0], 'steel', 'stock']);
  assert.deepEqual(fixed.cars[0].owned.paint, ['black'], 'unknown and free ids are dropped');
  // a save from when cosmetics belonged to the team: every car keeps them, and the kits of its model
  const old = JSON.parse(G.serialize(s));
  old.cars.forEach((c) => delete c.owned);
  old.owned = { paints: ['red', 'black', 'gold'], rims: ['steel', 'six'], glows: ['none', 'cyan'], kits: { kumo: ['street'], hachi: ['drift'] } };
  old.cars[0].paint = 'gold'; old.cars[0].kit = 'drift'; old.cars[1].model = 'kumo';
  const conv = G.load(old, 0);
  assert.deepEqual(conv.cars[0].owned, { paint: ['black', 'gold'], rims: ['six'], glow: ['cyan'], kit: ['drift'] });
  assert.deepEqual(conv.cars[1].owned, { paint: ['black', 'gold'], rims: ['six'], glow: ['cyan'], kit: ['street'] });
  assert.deepEqual([conv.cars[0].paint, conv.cars[0].kit, conv.cars[1].kit], ['gold', 'drift', 'stock']);   // the second car was wearing its stock body
  assert.equal(conv.owned, undefined);
});

/* ---------- Venues ---------- */

test('venue ladder: each venue costs more, has at least as many pits, more style, a new car and a higher part stage', () => {
  const V = D.VENUES;
  assert.equal(V[0].cost, 0);
  assert.equal(V[0].style, 1);
  for (let i = 1; i < V.length; i++) {
    assert.ok(V[i].cost > V[i - 1].cost * 10 && V[i].pits >= V[i - 1].pits && V[i].style > V[i - 1].style && V[i].crowd > V[i - 1].crowd, V[i].id);
    assert.ok(V[i].scale > V[i - 1].scale && V[i].stage > V[i - 1].stage && V[i].cars.length > 0, V[i].id);
  }
  assert.ok(V[LAST].stage <= D.PART_MAX && V[LAST].pits <= G.MAX_SLOTS);
  // every car model is put on sale by exactly one venue, in order
  const listed = V.flatMap((v) => v.cars);
  assert.equal(new Set(listed).size, listed.length);
  assert.deepEqual(listed, D.MODELS.slice(0, listed.length).map((m) => m.id));
  assert.equal(G.modelPlace('kumo'), 0);
  assert.equal(G.modelPlace(V[1].cars[0]), 1);
});

test('a venue limits pits, car models, part stages and upgrade levels', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0], lot = D.VENUES[0], next = D.VENUES[1];
  s.cash = 1e18;
  for (let i = 0; i < 10; i++) G.buySlot(s);
  assert.equal(s.slots, lot.pits);
  assert.equal(G.rosterCap(s), lot.pits + D.RESERVE_SEATS);
  assert.ok(G.modelUnlocked(s, 'hachi') && !G.modelUnlocked(s, next.cars[0]));
  assert.equal(G.buyCar(s, next.cars[0]), false, 'not on sale here');
  assert.equal(G.tradeCar(s, car.id, next.cars[0]), false);
  assert.ok(G.tradeCar(s, car.id, 'hachi'));
  for (let i = 0; i < 10; i++) G.buyPart(s, car.id, 'engine');
  assert.equal(car.parts.engine, lot.stage);
  assert.equal(G.partCap(s), lot.stage);
  for (const v of D.VENUE) {
    for (let i = 0; i < 30; i++) G.buyVenue(s, v.id);
    assert.equal(s.venue[v.id], D.VENUE_MAX[v.id]);
    assert.equal(G.venueCost(s, v.id), Infinity);
  }
  assert.ok(G.venueMaxed(s));
});

test('venues are kept: buying adds one, each keeps its own upgrade levels, and the team moves between them', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0], lot = D.VENUES[0], next = D.VENUES[1];
  assert.equal(G.movePlace(s), false, 'nowhere else to go yet');
  assert.equal(G.movePlace(s, 1), false, 'not bought yet');
  s.cash = next.cost - 1;
  assert.equal(G.buyPlace(s), false);
  s.cash = next.cost + 5e7;
  assert.equal(G.buyPlace(s), false, 'not until the Parking Lot is fully built');
  car.parts.engine = 2; Object.assign(s.venue, maxed()); s.mech.level = 2;
  G.addCred(s, 500); G.buyCosmetic(s, car.id, 'paint', 'black');
  const cash = s.cash, driver = car.driver, style = G.carStyle(s, car), cred = s.street.cred, lotIncome = G.expectedIncome(s);
  assert.ok(G.buyPlace(s));
  near(cash - s.cash, next.cost);
  assert.equal(s.place, 0, 'bought, but the team has not moved');
  assert.equal(s.placeOwned, 1);
  assert.ok(G.ownsPlace(s, 0) && G.ownsPlace(s, 1) && !G.ownsPlace(s, 2));
  // owning it already puts its car, pits and part stage on sale
  assert.ok(G.modelUnlocked(s, next.cars[0]) && G.partCap(s) === next.stage && G.maxPits(s) === next.pits);
  assert.equal(G.nextPlace(s), D.VENUES[2] || null);
  // move there: its levels start at zero, the old venue keeps its own
  assert.ok(G.movePlace(s));
  assert.equal(G.place(s), next);
  assert.deepEqual(s.venue, zero());
  assert.equal(s.venue, s.levels[1]);
  assert.deepEqual(s.levels[0], maxed());
  assert.deepEqual([car.parts.engine, car.driver, car.paint, s.mech.level, s.street.cred], [2, driver, 'black', 2, cred]);
  near(G.carStyle(s, car) / style, next.style / G.lineMult(maxed(), 'style'), 1e-9);
  near(G.crowdCap(s), next.crowd);
  assert.equal(G.venueCost(s, 'stands'), Math.ceil(D.VENUE[0].cost * next.scale));
  s.cash = 1e12; G.buyVenue(s, 'prep');
  // and back again: the Parking Lot is as it was left, the Docks keep what was just bought
  assert.equal(G.movePlace(s, 1), false, 'already there');
  assert.ok(G.movePlace(s, 0));
  assert.equal(G.place(s), lot);
  assert.deepEqual(s.venue, maxed());
  near(G.expectedIncome(s), lotIncome, 1e-9);
  assert.equal(G.venueCost(s, 'stands'), Infinity, 'maxed at the Parking Lot');
  assert.deepEqual(s.levels[1], zero({ prep: 1 }));
  assert.ok(G.modelUnlocked(s, next.cars[0]), 'what is on sale follows the best venue owned, not the one the team is at');
  // saved and loaded
  G.movePlace(s, 1);
  const back = G.load(G.serialize(s), 0);
  assert.deepEqual([back.place, back.placeOwned, back.levels], [1, 1, s.levels]);
  assert.equal(back.venue, back.levels[1]);
  // a save from before venues were kept: only the current venue's levels were stored
  const old = JSON.parse(G.serialize(s));
  delete old.levels; old.venue = { stands: 2, sponsors: 1, prep: 1 }; old.street = { runs: 4, cred: 77, bestScore: 900, bestDist: 450 };
  const conv = G.load(old, 0);
  assert.deepEqual(conv.levels, [zero(), zero({ stands: 2, sponsors: 1, prep: 1 })]);
  assert.deepEqual(conv.street, { runs: 4, cred: 77, best: { pass: { score: 900, dist: 450 } } });
  // with every venue owned there is nothing more to buy
  own(s, LAST); s.cash = 1e30;
  assert.equal(G.nextPlace(s), null);
  assert.equal(G.buyPlace(s), false);
});

test('late looks: eight more ranks run into the Carrier, and the late items are priced for the late venues', () => {
  assert.equal(D.RANKS.length, 20);
  for (let i = 1; i < D.RANKS.length; i++) assert.ok(D.RANKS[i].cred > D.RANKS[i - 1].cred, D.RANKS[i].name);
  const kinds = { paint: D.PAINTS, rims: D.RIMS, kit: D.KITS, glow: D.GLOWS };
  for (const k of Object.keys(kinds)) {
    for (const c of kinds[k]) {
      assert.ok(c.rank >= 0 && c.rank < D.RANKS.length, k + ' ' + c.id + ' goes on sale at a real rank');
      if (c.rank >= 12) assert.ok(c.cost >= 1e8, k + ' ' + c.id + ' is priced for the late game');
    }
    assert.ok(kinds[k].some((c) => c.rank >= 12), k + ' has late items');
  }
  for (const f of ['matte', 'pearl', 'chrome', 'shift']) assert.ok(D.PAINTS.some((p) => p.finish === f), 'a ' + f + ' paint');
  assert.ok(D.PAINTS.filter((p) => p.finish === 'shift').every((p) => p.color2));
  for (const id of ['widebody', 'timeattack', 'kaido']) assert.ok(G.cosmetic('kit', id), id);
  // fully dressed in the best of everything: about +150% style or more, against +68% before
  const s = rich(), car = s.cars[0];
  G.addCred(s, 1e6);
  for (const [k, id] of [['paint', 'inferno'], ['rims', 'forged'], ['kit', 'kaido'], ['glow', 'rainbow']]) assert.ok(G.buyCosmetic(s, car.id, k, id), k);
  const looks = G.looksMult(car) - 1;
  console.log('   fully dressed late-game car: +' + Math.round(looks * 100) + '% style');
  assert.ok(looks >= 1.45 && looks <= 1.8);
  near(looks, 0.36 + 0.38 + 0.7 + 0.22, 1e-9);   // the top tiers keep the best items' old bonuses
});

test('underglow: on sale by rank, adds style, kept in the save', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0];
  assert.equal(car.glow, 'none');
  assert.ok(G.ownsCosmetic(car, 'glow', 'none'));
  s.cash = 1e13;
  assert.equal(G.buyCosmetic(s, car.id, 'glow', 'cyan'), false, 'not on sale at rank 0');
  const r = G.addCred(s, D.RANKS[G.cosmetic('glow', 'cyan').rank].cred);
  assert.ok(r.unlocked.some((u) => u.kind === 'glow' && u.items.some((c) => c.id === 'cyan')), 'the new rank lists its tier');
  const style = G.carStyle(s, car), cash = s.cash;
  assert.ok(G.buyCosmetic(s, car.id, 'glow', 'cyan'));
  near(cash - s.cash, G.cosmetic('glow', 'cyan').cost);
  near(G.carStyle(s, car) / style, (G.looksMult(car)) / (G.looksMult(car) - G.cosmetic('glow', 'cyan').style), 1e-9);
  const back = G.load(G.serialize(s), 0);
  assert.equal(back.cars[0].glow, 'cyan');
  assert.deepEqual(back.cars[0].owned.glow, ['cyan']);
  const old = JSON.parse(G.serialize(s)); old.cars.forEach((c) => { delete c.glow; delete c.owned; });
  assert.ok(G.load(old, 0).cars.every((c) => c.glow === 'none'), 'older saves load with no underglow');
});

test('drift steering sensitivity: a setting that defaults to 1, stays in range, and is kept in the save', () => {
  const s = teamStart(G.newState(0)), [lo, hi] = T.STEER_SENS;
  assert.equal(G.steerSens(s), 1);
  assert.ok(lo < 1 && hi > 1);
  assert.equal(G.setSteerSens(s, 0.8), 0.8);
  assert.equal(G.setSteerSens(s, 9), hi);
  assert.equal(G.setSteerSens(s, 0.1), lo);
  assert.equal(G.setSteerSens(s, 'nope'), 1, 'nonsense falls back to the default');
  G.setSteerSens(s, 1.25);
  assert.equal(G.load(G.serialize(s), 0).settings.steer, 1.25);
  const old = JSON.parse(G.serialize(s)); delete old.settings;
  assert.equal(G.load(old, 0).settings.steer, 1, 'older saves get the default');
  // the wheel follows the finger more gently than before: about an eighth of a second to get most of the way
  const run = go(straight(500), stock().setup);
  for (let i = 0; i < HZ / 8; i++) C.step(run, 1, 1 / HZ);
  assert.ok(run.steer > 0.6 && run.steer < 0.7, 'steer after 1/8 s: ' + run.steer.toFixed(2));
});

test('testing tools: fill the pits, own every venue, a Legendary tryout, skip an hour, start a run further down the road', () => {
  const s = teamStart(G.newState(0)), rng = G.seeded(4);
  // fill the pits: every pit at the best venue owned, the best car on sale, a driver in every seat
  own(s, 2);
  G.testFillPits(s, rng);
  const best = D.MODELS.filter((m) => G.modelUnlocked(s, m.id)).pop().id;
  assert.equal(s.slots, G.maxPits(s));
  assert.equal(s.cars.length, s.slots);
  assert.ok(s.cars.every((c) => c.model === best && c.driver != null));
  assert.equal(new Set(s.cars.map((c) => c.driver)).size, s.cars.length, 'one driver per car');
  assert.equal(s.cars[0].driver, s.drivers.find((d) => d.name.includes('Rookie')).id, 'the driver already there keeps the seat');
  // own every venue, gate or not
  G.testUnlockVenues(s);
  assert.equal(s.placeOwned, D.VENUES.length - 1);
  assert.ok(s.levels.length === D.VENUES.length && s.levels.every((l) => l && l.stands === 0));
  // a Legendary tryout, free and at once; refused while one is open
  const cash = s.cash;
  assert.ok(G.testLegendaryTryout(s, 0, rng));
  assert.equal(s.cash, cash);
  assert.equal(s.prospects.length, D.TRYOUT_SIZE);
  assert.ok(s.prospects.every((p) => p.rarity === 'legendary' && p.skill >= G.rarity('legendary').min));
  assert.equal(G.testLegendaryTryout(s, 0, rng), false);
  // skip an hour: pays the long-run rate for it, and the seat time
  const before = s.cash, inc = G.expectedIncome(s), xp = G.totalXP(G.driverOf(s, s.cars[0]));
  const info = G.testSkipTime(s, 3600);
  near(s.cash - before, inc * 3600, 1e-6);
  near(info.cash, inc * 3600);
  assert.ok(G.totalXP(G.driverOf(s, s.cars[0])) > xp);
  // a Drift run started 5 km down the road: at the 5 km marker with nothing scored, paying the 6th kilometre's rate
  const run = C.skipAhead(go(C.newRoad(G.seeded(3)), stock().setup), 5);
  assert.ok(Math.abs(run.dist - 5000) < 2 && run.km === 5 && run.score === 0);
  assert.deepEqual(run.kmMarks, [0, 0, 0, 0, 0]);
  assert.equal(C.payout(s, run).rate, C.payRate(5));
  for (let i = 0; i < HZ * 20 && !run.done; i++) C.step(run, C.steady(run), 1 / HZ);
  assert.ok(run.dist > 5200 && C.payout(s, run).perKm.slice(-1)[0].rate === C.payRate(5), 'it drives on from there');
  // the tools can be hidden; the setting is kept
  // the tools are hidden by default; turned on, they stay on through a save; an old save (shown by default then) starts hidden
  assert.equal(G.newState(0).settings.tools, false);
  s.settings.tools = true;
  assert.equal(G.load(G.serialize(s), 0).settings.tools, true);
  const old = JSON.parse(G.serialize(s)); delete old.settings.tools; old.settings.testing = true;
  assert.equal(G.load(old, 0).settings.tools, false);
});

/* ---------- Tap bubbles ---------- */

test('bubbles: the gap is inside its range, kinds come by weight, and a running effect does not come again', () => {
  const rng = G.seeded(3), s = teamStart(G.newState(0)), counts = {};
  for (let i = 0; i < 500; i++) { const g = G.bubbleGap(rng); assert.ok(g >= D.BUBBLE_GAP[0] && g <= D.BUBBLE_GAP[1]); }
  for (let i = 0; i < 6000; i++) { const id = G.rollBubble(s, rng); counts[id] = (counts[id] || 0) + 1; }
  const total = D.BUBBLES.reduce((t, b) => t + b.weight, 0);
  for (const b of D.BUBBLES) assert.ok(Math.abs(counts[b.id] / 6000 - b.weight / total) < 0.03, b.id);
  assert.ok(counts.meet < counts.wave && counts.wave < counts.perfect, 'the meet is the rare one');
  G.popBubble(s, 'meet');
  for (let i = 0; i < 500; i++) assert.notEqual(G.rollBubble(s, rng), 'meet');
});

test('bubbles: a perfect drift pays cash at once; a wave and a meet lift the venue for a while and then end', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0];
  for (const p of D.PARTS) car.parts[p.id] = 3;   // more style than the crowd can cheer
  const base = G.incomeRate(s), income = G.expectedIncome(s), cash = s.cash;
  assert.ok(base.full);
  assert.deepEqual(G.boost(s), { crowd: 1, cash: 1, train: false });
  near(G.popBubble(s, 'perfect'), G.bubble('perfect').cash * income);
  near(s.cash - cash, G.bubble('perfect').cash * income);
  assert.deepEqual(s.fx, []);
  const wave = G.bubble('wave'), meet = G.bubble('meet');
  assert.equal(G.popBubble(s, 'wave'), 0);
  near(G.incomeRate(s).cap, base.cap * wave.crowd);
  near(G.incomeRate(s).cash, Math.min(base.style, base.cap * wave.crowd) * G.cashMult(s) * wave.boost);
  assert.equal(G.boost(s).train, false);
  G.popBubble(s, 'meet');
  assert.deepEqual(G.boost(s), { crowd: wave.crowd * meet.crowd, cash: wave.boost * meet.boost, train: true });
  near(G.expectedIncome(s), income, 1e-9);   // away earnings and Street Drifting payouts ignore the effects
  assert.deepEqual(G.tickFx(s, wave.time - 1), []);
  near(G.fxLeft(s, 'wave'), 1);
  G.popBubble(s, 'wave');
  near(G.fxLeft(s, 'wave'), wave.time, 1e-9);   // tapping again restarts the clock; it does not stack
  assert.equal(s.fx.length, 2);
  assert.deepEqual(G.tickFx(s, wave.time + 0.5), ['wave']);   // the meet has half a second left
  assert.ok(G.boost(s).train);
  assert.deepEqual(G.tickFx(s, 1), ['meet']);
  assert.equal(G.boost(s).train, false);
  assert.deepEqual(s.fx, []);
  near(G.incomeRate(s).cash, base.cash);
  // effects are not carried across a reload
  G.popBubble(s, 'meet');
  assert.deepEqual(G.load(G.serialize(s), 0).fx, []);
});

/* ---------- Track layouts and Track drifting ---------- */
const TR = globalThis.DT.tracks;

test('track layouts: every venue has one; it closes, fits the lot, and keeps its distance from itself', () => {
  for (const v of D.VENUES) assert.ok(TR.LAYOUTS[v.id], v.id + ' has a layout');
  for (const id of TR.ids) {
    const t = TR.trace(id), st = TR.LAYOUTS[id].start;
    assert.ok(Math.hypot(t.end.x - st[0], t.end.z - st[1]) < 1e-6, id + ' ends where it starts');
    near(t.end.th, 2 * Math.PI, 1e-9);   // one full clockwise turn
    const s = TR.sample(id, 500).pts, n = s.length;
    let tight = Infinity, turns = 0;
    for (let i = 0; i < n; i++) {
      assert.ok(Math.abs(s[i].x) <= 14 && Math.abs(s[i].z) <= 30, id + ' stays on the asphalt');
      if (s[i].k) tight = Math.min(tight, 1 / Math.abs(s[i].k));
      if (Math.sign(s[i].k) !== Math.sign(s[(i + 1) % n].k) && s[(i + 1) % n].k !== 0) turns++;
      for (let j = i + 1; j < n; j++) {
        const along = Math.min(j - i, n - (j - i)) * t.length / n;
        if (along >= 16) assert.ok(Math.hypot(s[i].x - s[j].x, s[i].z - s[j].z) >= 6.5, id + ' sections stay apart');
      }
    }
    assert.ok(tight >= 4.2, id + ' has no corner tighter than a car can drive');
    assert.ok(s.some((p) => p.k > 0) && s.some((p) => p.k < 0), id + ' turns both ways');
    assert.ok(turns >= 8, id + ' has plenty of corners: ' + turns);
  }
});

test('track drifting: a venue track is an endless lapped road, and test drivers get round it', () => {
  const { s, car, setup } = stock();
  for (const id of TR.ids) {
    const road = C.trackRoad(id), lap = road.loop.lap;
    near(lap * road.ds, TR.trace(id).length * D.TRACK_SCALE, 1e-6);
    C.extendRoad(road, lap * 3 + 50);
    for (let i = 0; i < lap + 50; i++) {   // the next lap is the same place, one full turn on
      const a = road.pts[i], b = road.pts[i + lap];
      assert.ok(a.x === b.x && a.z === b.z && a.k === b.k);
      near(a.h - b.h, 2 * Math.PI, 1e-9);
    }
    for (let i = 1; i < lap * 2; i++) {    // evenly spaced, no jumps, heading matches the direction of travel
      const a = road.pts[i - 1], b = road.pts[i], d = Math.hypot(b.x - a.x, b.z - a.z);
      assert.ok(Math.abs(d - road.ds) < 0.02, id + ' step ' + i);
      assert.ok(Math.abs(C.wrapPi(Math.atan2(b.x - a.x, b.z - a.z) - a.h)) < 0.08, id + ' heading ' + i);
    }
    assert.ok(Math.max(...road.loop.base.map((p) => Math.abs(p.k))) < 1 / 20, id + ' has no bend tighter than about 23 m to drive');
    const run = go(road, setup);
    assert.equal(C.lapsDone(run), 0);
    drive(run, (r) => C.autopilot(r), 400);
    console.log(`   ${id.padEnd(8)} lap ${lap} m: the road-following driver did ${C.lapsDone(run)} laps, ${(run.dist / 1000).toFixed(1)} km`);
    assert.ok(C.lapsDone(run) >= 2, id + ' can be lapped');
    assert.equal(C.payout(s, run).laps, C.lapsDone(run));
    run.map = 'track:' + id;
    C.collect(s, car, run);
    assert.ok(s.street.best['track:' + id].dist > 0);
  }
});

test('letting a driver go: gone for good, the best reserve takes the seat, never the last driver', () => {
  const s = rich();
  for (let i = 0; i < 2; i++) { G.buySlot(s); G.buyCar(s, 'kumo'); }
  let seed = 7; const rng = () => ((seed = (seed * 16807) % 2147483647) / 2147483647);
  while (s.drivers.length < 5) s.drivers.push(G.rollDriver(s, rng, s.drivers.map((d) => d.name), 'common'));
  // seat the first three, the rest are reserves
  s.cars.forEach((c, i) => (c.driver = s.drivers[i].id));
  const [seated] = s.drivers, car = G.carOfDriver(s, seated.id);
  const bench = G.benchDrivers(s), best = bench.slice().sort((a, b) => G.driverMult(b) - G.driverMult(a))[0];
  const xp = s.drivers.map((d) => JSON.stringify(d));
  const r = G.releaseDriver(s, seated.id);
  assert.equal(r.driver, seated);
  assert.ok(!G.getDriver(s, seated.id), 'gone');
  assert.equal(car.driver, best.id, 'the best reserve takes the seat');
  assert.equal(r.replacement, best);
  assert.deepEqual(s.drivers.map((d) => JSON.stringify(d)), xp.slice(1), 'no experience passed on');
  // a reserve: no seat changes
  const seats = s.cars.map((c) => c.driver);
  assert.ok(G.releaseDriver(s, G.benchDrivers(s)[0].id));
  assert.deepEqual(s.cars.map((c) => c.driver), seats);
  // with no reserve, the car stands empty
  const c2 = s.cars[1];
  G.releaseDriver(s, c2.driver);
  assert.equal(c2.driver, null);
  assert.equal(G.carStyle(s, c2), 0);
  // never the last one
  while (s.drivers.length > 1) assert.ok(G.releaseDriver(s, s.drivers[0].id));
  assert.equal(G.releaseDriver(s, s.drivers[0].id), false);
  assert.equal(s.drivers.length, 1);
  assert.equal(G.releaseDriver(s, 12345), false);
  const back = G.load(G.serialize(s), 0);
  assert.equal(back.drivers.length, 1);
});

test('body kits: four tiers with two to four kits each, unlocking at ranks 5, 8, 12 and 17', () => {
  const T = D.COSMETIC_TIERS.kit;
  assert.deepEqual(T.map((t) => [t.id, t.style, t.rank]), [['street', 0.12, 5], ['amateur', 0.22, 8], ['pro', 0.35, 12], ['top', 0.7, 17]]);
  const by = (tier) => D.KITS.filter((k) => k.tier === tier).map((k) => k.id);
  assert.deepEqual(by('street'), ['street', 'rally', 'trackday', 'clean']);
  assert.deepEqual(by('amateur'), ['drift', 'twinturbo', 'boosted']);
  assert.deepEqual(by('pro'), ['pro', 'widebody']);
  assert.deepEqual(by('top'), ['timeattack', 'kaido']);
  assert.equal(D.COSMETIC_TIERS.glow[0].rank, 11, 'the first underglow moved to rank 11, so rank 12 puts only the Pro kits on sale');
  // every kit of a tier costs the same, priced for the model
  for (const tier of ['street', 'amateur']) {
    const ids = by(tier), cost = G.cosmeticCost('kit', ids[0], 'hachi');
    assert.ok(ids.every((id) => G.cosmeticCost('kit', id, 'hachi') === cost));
  }
  // a car can wear each new kit, and gets its tier's bonus
  const s = rich(), car = s.cars[0];
  G.addCred(s, D.RANKS[8].cred);
  assert.ok(!G.cosmeticUnlocked(s, 'kit', 'pro'));
  for (const id of ['rally', 'trackday', 'clean', 'twinturbo', 'boosted']) assert.ok(G.buyCosmetic(s, car.id, 'kit', id), id);
  near(G.looksBonus(car, 'kit'), 0.22);
});

test('cosmetic tiers and old saves: a car keeps everything it owns and gets the bonus of the best tier among them', () => {
  const s = rich(), car = s.cars[0];
  G.addCred(s, 1e6);
  for (const [k, id] of [['paint', 'gunmetal'], ['paint', 'teal'], ['rims', 'five'], ['kit', 'drift']]) assert.ok(G.buyCosmetic(s, car.id, k, id), id);
  G.applyCosmetic(s, car.id, 'paint', 'gunmetal');
  const back = G.load(G.serialize(s), 0), c = back.cars[0];
  assert.deepEqual(c.owned.paint, ['gunmetal', 'teal']);
  assert.equal(c.paint, 'gunmetal');
  // the Drift kit is an Amateur kit now: a car that owns it gets the Amateur bonus
  near(G.looksMult(c), 1 + G.cosmeticTier('paint', 'custom').style + G.cosmeticTier('rims', 'sport').style + G.cosmeticTier('kit', 'amateur').style);
  assert.ok(G.tierOwned(c, 'paint', 'street') && G.tierOwned(c, 'paint', 'custom') && !G.tierOwned(c, 'paint', 'show'));
});

test('trading up always pays in style, even from a car with every top look onto a bare new one', () => {
  const s = rich();
  G.addCred(s, 1e9);
  const car = s.cars[0];
  for (let i = 0; i < D.MODELS.length - 1; i++) {
    car.model = D.MODELS[i].id;
    for (const [k, list] of [['paint', D.PAINTS], ['rims', D.RIMS], ['kit', D.KITS], ['glow', D.GLOWS]]) car.owned[k] = [list.filter((c) => c.cost > 0).pop().id];
    const r = G.tradeStyle(s, car.id, D.MODELS[i + 1].id);
    assert.ok(r >= 1.5, D.MODELS[i].id + ' -> ' + D.MODELS[i + 1].id + ': x' + r.toFixed(2));
  }
  // and the looks on sale show what more a bare car could get
  car.owned = { paint: [], rims: [], kit: [], glow: [] };
  const all = Object.keys(D.COSMETIC_TIERS).reduce((t, k) => t + D.COSMETIC_TIERS[k][D.COSMETIC_TIERS[k].length - 1].style, 0);
  near(G.looksToBuy(s, car), all);
  assert.equal(G.looksToBuy(teamStart(G.newState(0)), teamStart(G.newState(0)).cars[0]), 0, 'nothing on sale at the first rank');
});

/* ---------- You and your own cars ---------- */

test('you: a new game starts with your Kumo in pit 1 and you at the wheel, levelling up with street cred', () => {
  const s = G.newState(0), car = s.cars[0];
  assert.equal(s.cars.length, 1);
  assert.ok(car.mine && car.driver === G.YOU && car.model === 'kumo');
  assert.deepEqual(s.drivers, [], 'no team drivers to start with: no Rookie');
  assert.deepEqual(s.garage, []);
  const d = G.driverOf(s, car);
  assert.ok(d.you);
  assert.equal(d.name, D.YOU_NAME);
  assert.deepEqual([d.skill, d.control, d.flair], [D.YOU_STATS.skill, D.YOU_STATS.control, D.YOU_STATS.flair]);
  assert.equal(d.trait, null);
  assert.equal(d.level, 1);
  assert.equal(G.needsDriver(s), false, 'your car needs no tryout');
  // your level is your rank + 1, and it grows your stats like a team driver's level
  for (const r of [3, 10, D.RANKS.length - 1]) {
    G.addCred(s, D.RANKS[r].cred - s.street.cred);
    const me = G.driverOf(s, car);
    assert.equal(me.level, r + 1);
    assert.equal(G.driverStats(me).skill, Math.round(D.YOU_STATS.skill * (1 + D.LEVEL_STAT * r)));
  }
  console.log('   your stats at the top rank: ' + JSON.stringify(G.driverStats(G.you(s))));
  // nobody else drives your car, and you drive no team car
  const t = G.newState(0); t.cash = 1e9;
  G.buySlot(t); G.buyCar(t, 'kumo');
  const d2 = mk(t); t.drivers.push(d2); t.cars[1].driver = d2.id;
  assert.equal(G.assignDriver(t, t.cars[0].id, d2.id), false);
  assert.equal(t.cars[0].driver, G.YOU);
  assert.equal(G.rosterCap(t), 1 + D.RESERVE_SEATS, 'the roster is one per team pit plus reserves: you are not on it');
  // seat time levels up team drivers only; your level stays your rank
  G.awayXP(t, 3600);
  assert.ok(d2.level > 1 || d2.xp > 0);
  assert.equal(G.driverOf(t, t.cars[0]).level, 1);
});

test('your cars: buy each model once, in order, at list price; it starts stock and waits in your garage until you race it', () => {
  const s = richMine();
  G.addCred(s, 1e6);
  const kumo = s.cars[0];
  for (const p of D.PARTS) kumo.parts[p.id] = 3;
  assert.ok(G.buyCosmetic(s, kumo.id, 'paint', 'black'));
  assert.equal(G.myNextModel(s).id, 'hachi');
  assert.equal(G.buyMyCar(s, 'kaze'), false, 'only the next model');
  assert.equal(G.tradeCar(s, kumo.id, 'hachi'), false, 'your cars are not traded up');
  // what the Buy row shows: the next model with this car's parts, in free looks
  near(G.myNextStyle(s, kumo.id, 'hachi'), (G.model('hachi').base / G.model('kumo').base) / G.looksMult(kumo));
  s.cash = 1e12;   // small enough for exact sums
  let cash = s.cash;
  const hachi = G.buyMyCar(s, 'hachi');
  assert.ok(hachi);
  near(cash - s.cash, G.model('hachi').cost, 1e-3, 'list price');
  assert.ok(hachi.mine && hachi.driver === G.YOU);
  assert.ok(D.PARTS.every((p) => hachi.parts[p.id] === 0), 'stock parts');
  assert.deepEqual([hachi.rims, hachi.kit, hachi.glow], ['steel', 'stock', 'none']);
  assert.deepEqual(hachi.owned, { paint: [], rims: [], kit: [], glow: [] });
  assert.equal(s.cars[0], kumo, 'the Kumo still races');
  assert.deepEqual(s.garage, [hachi]);
  assert.deepEqual(G.myCars(s).map((c) => c.model), ['kumo', 'hachi']);
  assert.equal(G.myNextModel(s).id, 'kaze');
  assert.equal(G.buyMyCar(s, 'hachi'), false, 'one of each');
  // a car in your garage earns nothing, but takes parts and looks
  const inc = G.expectedIncome(s);
  assert.ok(G.buyPart(s, hachi.id, 'engine') && G.buyCosmetic(s, hachi.id, 'rims', 'six'));
  near(G.expectedIncome(s), inc, 1e-9);
  // racing it: it takes pit 1, the Kumo goes to your garage with everything it had
  assert.ok(G.raceMyCar(s, hachi.id));
  assert.equal(s.cars[0], hachi);
  assert.deepEqual(s.garage, [kumo]);
  assert.ok(D.PARTS.every((p) => kumo.parts[p.id] === 3) && kumo.paint === 'black', 'the Kumo keeps its parts and paint');
  assert.ok(G.expectedIncome(s) !== inc);
  assert.ok(G.raceMyCar(s, kumo.id) && s.cars[0] === kumo && s.garage[0] === hachi, 'and back');
  // your cars don't count toward the team's car prices, and the team's cars don't change yours
  const before = G.carCost(s, 'hachi');
  G.buyMyCar(s, 'kaze');
  near(G.carCost(s, 'hachi'), before);
  G.buySlot(s); G.buyCar(s, 'kaze');
  near(G.myCarCost(s, 'rotor'), G.model('rotor').cost);
  // saved and loaded: your garage comes back
  const back = G.load(G.serialize(s), 0);
  assert.deepEqual(back.garage, s.garage);
  assert.deepEqual(back.cars, s.cars);
});

test('Drift mode with your car: your stats drive it, and you gain street cred, not seat time', () => {
  const s = richMine(), car = s.cars[0];
  const setup = C.carSetup(s, car), me = G.driverStats(G.you(s));
  near(setup.bonus, (1 + T.BONUS_PER_STANCE * 0 + T.BONUS_PER_TIRES * 0) * (1 + me.skill / T.SKILL_DIV) * (1 + me.flair / T.FLAIR_DIV));
  const run = go(C.newRoad(G.seeded(4)), setup);
  run.map = 'pass';
  drive(run, (r) => C.drifter(r, 0.55), 90);
  const cred = s.street.cred, res = C.collect(s, car, run);
  assert.equal(res.levels, 0, 'no driver levels from seat time');
  assert.ok(res.driver.you);
  assert.ok(s.street.cred > cred, 'street cred instead');
});

test('old saves: pit 1 becomes your car, with its parts and looks, and its driver moves to an empty team car or the bench', () => {
  const s = rich(), car = s.cars[0], rookie = G.driverOf(s, car);
  for (const p of D.PARTS) car.parts[p.id] = 2;
  G.addCred(s, 1e6); G.buyCosmetic(s, car.id, 'paint', 'black');
  G.addXP(rookie, 300);
  G.buySlot(s); G.buyCar(s, 'hachi');
  const old = JSON.parse(G.serialize(s));
  delete old.garage;
  const back = G.load(old, 0), mine = back.cars[0];
  assert.ok(mine.mine && mine.driver === G.YOU);
  assert.ok(D.PARTS.every((p) => mine.parts[p.id] === 2) && mine.paint === 'black');
  const r = back.drivers.find((d) => d.id === rookie.id);
  assert.ok(r && G.carOfDriver(back, r.id) !== mine, 'the old driver no longer drives pit 1');
  assert.equal(r.level, rookie.level);
  assert.equal(back.cars[1].driver, r.id, 'and takes the empty team car');
  assert.ok(!back.cars[1].mine);
  assert.deepEqual(back.garage, []);
  // with no empty team car, they wait on the bench
  const solo = JSON.parse(G.serialize(rich()));
  delete solo.garage;
  const one = G.load(solo, 0);
  assert.ok(one.cars[0].mine && one.drivers.length === 1 && !G.carOfDriver(one, one.drivers[0].id), 'on the bench');
});

test('car prices: each car of a model costs more than the last, counting cars at that model or better', () => {
  const s = rich(), g = D.CAR_PRICE_GROWTH, kumo = G.model('kumo').cost, hachi = G.model('hachi').cost;
  assert.ok(g > 1);
  s.cars.forEach((c) => (c.model = 'kumo'));
  s.cash = 1e12;
  const n = s.cars.length;
  near(G.carCost(s, 'kumo'), kumo * Math.pow(g, n));
  near(G.carCost(s, 'hachi'), hachi, 1e-9, 'the first car of a model costs its list price');
  G.buySlot(s);
  let cash = s.cash;
  assert.ok(G.buyCar(s, 'hachi'));
  near(cash - s.cash, hachi);
  near(G.carCost(s, 'hachi'), hachi * g, 1e-9, 'the second costs more');
  near(G.carCost(s, 'kumo'), kumo * Math.pow(g, n + 1), 1e-9, 'a better car counts toward the cheaper model too');
  // a trade-up pays the same ladder as a new car, and trading the first one further up doesn't make the model cheaper
  cash = s.cash;
  const want = G.carCost(s, 'hachi');
  assert.ok(G.tradeCar(s, s.cars[0].id, 'hachi'));
  near(cash - s.cash, want);
  near(G.carCost(s, 'hachi'), hachi * g * g);
  assert.ok(G.tradeCar(s, s.cars[0].id, 'kaze'));
  near(G.carCost(s, 'hachi'), hachi * g * g, 1e-9, 'still two cars at Hachi or better');
  // price ratios stay sane for the economy: six of a model cost less than 4x six at list price
  let six = 0; for (let k = 0; k < 6; k++) six += Math.pow(g, k);
  assert.ok(six / 6 < 4);
});

test('pit stops: their length slides down with mechanic training, and they cost uptime', () => {
  const s = teamStart(G.newState(0)), car = s.cars[0], top = G.mechTopLevel();
  assert.deepEqual(G.pitTime(s, 0), D.PIT_TIME);
  assert.deepEqual(G.pitTime(s, top).map((x) => Math.round(x * 1e9) / 1e9), D.PIT_TIME_TRAINED);
  assert.deepEqual(D.PIT_TIME, [10, 20]); assert.deepEqual(D.PIT_TIME_TRAINED, [5, 15]); assert.deepEqual(D.PIT_EVERY, [120, 180]);
  const mid = G.pitTime(s, Math.floor(top / 2));
  assert.ok(mid[0] < 10 && mid[0] > 5 && mid[1] < 20 && mid[1] > 15);
  assert.ok(G.repairTime(s, top) <= D.REPAIR_MIN && G.repairTime(s, top - 1) > D.REPAIR_MIN, 'top level = repairs at their shortest');
  // a car that never crashes still loses its pit time
  const pitShare = (15 + D.PIT_OVERHEAD) / 150;
  const crashFree = 1 / (1 + pitShare);
  const r = G.carCrashRate(s, car), crash = r * (G.carRepairTime(s, car) + D.REJOIN_OVERHEAD);
  near(G.carUptime(s, car), 1 / (1 + crash + pitShare), 1e-9);
  assert.ok(crashFree > 0.85 && crashFree < 0.9);
  s.mech.level = top;
  assert.ok(G.carUptime(s, car) > 1 / (1 + crash + pitShare), 'training shortens stops');
});

test('part stages: every stage costs more than the last, the Parking Lot keeps its prices, and there is a price for each stage', () => {
  const k = D.PART_STAGE_COST;
  assert.equal(k.length, D.PART_MAX);
  assert.deepEqual(k.slice(0, 2), [1, 50], 'the Parking Lot\'s stages are unchanged');
  for (let i = 1; i < k.length; i++) assert.ok(k[i] > k[i - 1] * 20, 'stage ' + (i + 1) + ' costs well over the last');
  const car = teamStart(G.newState(0)).cars[0];
  car.parts.engine = D.PART_MAX;
  assert.equal(G.partCost(car, 'engine'), Infinity, 'nothing past the top stage');
});

test('upgrade gains: what a purchase adds to the long-run income, worked out on a copy', () => {
  const s = richMine();
  s.cash = 1e12;
  const car = s.cars[0], before = JSON.stringify(s);
  // a part, a grandstand, a sponsor, mechanic training: the gain matches really buying it
  const cases = [
    (t) => G.buyPart(t, t.cars[0].id, 'engine'),
    (t) => G.buyVenue(t, 'stands'),
    (t) => G.buyVenue(t, 'sponsors'),
    (t) => G.trainMech(t),
  ];
  for (const f of cases) {
    const g = G.gain(s, f);
    assert.equal(JSON.stringify(s), before, 'working out a gain never changes the team');
    const real = JSON.parse(before); real.cash = 1e30;
    const r = G.load(JSON.stringify(real), 0);
    const inc = G.expectedIncome(r);
    assert.ok(f(r));
    near(g, G.expectedIncome(r) - inc, 1e-6);
  }
  assert.equal(G.gain(s, () => false), null, 'a purchase that can\'t be made has no gain');
  // a full crowd (three cars at the Parking Lot with no grandstands): style upgrades earn nothing, crowd and cash upgrades do
  const f = teamStart(G.newState(0));
  f.cash = 1e9;
  G.buySlot(f); G.buyCar(f, 'kumo'); G.buySlot(f); G.buyCar(f, 'kumo');
  let seed = 3; const rng = () => ((seed = (seed * 16807) % 2147483647) / 2147483647);
  f.cars.forEach((c) => {
    if (c.driver == null) { const d = G.rollDriver(f, rng, f.drivers.map((x) => x.name)); f.drivers.push(d); c.driver = d.id; }
    for (const p of D.PARTS) c.parts[p.id] = G.partCap(f) - 1;
  });
  assert.ok(G.expectedFull(f));
  near(G.gain(f, (t) => G.buyPart(t, t.cars[0].id, 'engine')), 0, 1e-9);
  near(G.gain(f, (t) => G.buyVenue(t, 'prep')), 0, 1e-9);
  assert.ok(G.gain(f, (t) => G.buyVenue(t, 'stands')) > 0);
  assert.ok(G.gain(f, (t) => G.buyVenue(t, 'sponsors')) > 0);
  // room in the crowd: style upgrades earn
  f.venue.stands = 10; f.venue.lights = 5;
  assert.ok(!G.expectedFull(f));
  assert.ok(G.gain(f, (t) => G.buyVenue(t, 'prep')) > 0);
  assert.ok(G.gain(f, (t) => G.buyPart(t, t.cars[0].id, 'engine')) > 0);
});

test('your cars: pit 1 races the one with the most style, unless you race a weaker one by hand', () => {
  const s = richMine();
  G.addCred(s, 1e6);
  const kumo = s.cars[0], style = (c) => G.carStyle(s, c);
  for (const p of D.PARTS) kumo.parts[p.id] = 4;
  const hachi = G.buyMyCar(s, 'hachi');
  assert.ok(style(hachi) < style(kumo), 'a new car starts stock, so the built-up Kumo keeps racing');
  assert.equal(s.cars[0], kumo);
  assert.equal(G.bestMyCar(s), kumo);
  // parts for the Hachi: it takes over the moment it has more style, not before
  let swaps = 0;
  for (let lv = 0; lv < 6; lv++) for (const p of D.PARTS) {
    const was = s.cars[0];
    assert.ok(G.buyPart(s, hachi.id, p.id));
    assert.equal(s.cars[0], style(hachi) > style(kumo) ? hachi : kumo, 'the best one races');
    if (s.cars[0] !== was) swaps++;
  }
  assert.equal(swaps, 1);
  assert.equal(s.cars[0], hachi);
  assert.equal(s.myHand, false);
  // a tie keeps the car that is racing
  const twin = JSON.parse(JSON.stringify(hachi)); twin.id = s.nextId++;
  s.garage.push(twin);
  near(style(twin), style(hachi));
  assert.equal(G.bestMyCar(s), hachi);
  assert.equal(G.autoRaceBest(s), null);
  s.garage.pop();
  // racing the weaker Kumo by hand turns the automatic pick off, and purchases don't undo it
  assert.ok(G.raceMyCar(s, kumo.id));
  assert.equal(s.cars[0], kumo);
  assert.equal(s.myHand, true);
  assert.ok(G.buyPart(s, hachi.id, 'engine') && G.buyCosmetic(s, hachi.id, 'paint', 'black'));
  assert.equal(s.cars[0], kumo, 'still the Kumo');
  // and it survives a save
  const back = G.load(G.serialize(s), 0);
  assert.equal(back.myHand, true);
  assert.equal(back.cars[0].id, kumo.id);
  assert.equal(back.loadSwap, undefined);
  // racing your best again turns it back on
  assert.ok(G.raceMyCar(s, hachi.id));
  assert.equal(s.myHand, false);
  // ... and so does the car you picked becoming your best
  assert.ok(G.raceMyCar(s, kumo.id) && s.myHand);
  for (const kind of ['paint', 'rims', 'kit', 'glow']) {
    const list = { paint: D.PAINTS, rims: D.RIMS, kit: D.KITS, glow: D.GLOWS }[kind];
    const top = list.filter((x) => x.style && G.cosmeticUnlocked(s, kind, x.id)).sort((a, b) => b.style - a.style)[0];
    if (top) G.buyCosmetic(s, kumo.id, kind, top.id);
  }
  for (const p of D.PARTS) while (style(kumo) <= style(hachi) && kumo.parts[p.id] < G.partCap(s)) G.buyPart(s, kumo.id, p.id);
  assert.ok(style(kumo) > style(hachi), 'the Kumo overtook the Hachi');
  assert.equal(s.cars[0], kumo);
  assert.equal(s.myHand, false, 'your pick is your best again: the automatic pick is back on');
  for (const p of D.PARTS) while (style(hachi) <= style(kumo) && hachi.parts[p.id] < G.partCap(s)) G.buyPart(s, hachi.id, p.id);
  assert.ok(style(hachi) > style(kumo));
  assert.equal(s.cars[0], hachi, 'and it swaps again when the Hachi overtakes');
});

test('your cars: loading a save that races a weaker car of yours puts the best one in pit 1, once', () => {
  const s = richMine();
  const kumo = s.cars[0];
  for (const p of D.PARTS) kumo.parts[p.id] = 2;
  const hachi = G.buyMyCar(s, 'hachi');
  for (const p of D.PARTS) hachi.parts[p.id] = 2;   // set directly: no automatic pick has run
  assert.equal(s.cars[0], kumo);
  const back = G.load(G.serialize(s), 0);
  assert.equal(back.cars[0].id, hachi.id, 'the Hachi races');
  assert.equal(back.loadSwap.id, hachi.id, 'the UI is told');
  assert.ok(!('loadSwap' in JSON.parse(G.serialize(back))), 'not saved');
  assert.equal(G.load(G.serialize(back), 0).loadSwap, undefined, 'and only once');
});

test('sound settings: mute and the two volumes are saved, kept in range, and default for old saves', () => {
  const s = G.newState(0);
  assert.deepEqual(G.audioSettings(s), { mute: false, music: D.AUDIO.music, sfx: D.AUDIO.sfx });
  assert.deepEqual(G.setAudio(s, 'mute', true), { mute: true, music: D.AUDIO.music, sfx: D.AUDIO.sfx });
  assert.equal(G.setAudio(s, 'music', '0.25').music, 0.25, 'a slider gives a string');
  assert.equal(G.setAudio(s, 'sfx', 7).sfx, 1, 'capped');
  assert.equal(G.setAudio(s, 'sfx', -1).sfx, 0);
  assert.equal(G.setAudio(s, 'sfx', 'x').sfx, D.AUDIO.sfx, 'nonsense falls back to the default');
  G.setAudio(s, 'sfx', 0.4);
  const back = G.load(G.serialize(s), 0);
  assert.deepEqual(G.audioSettings(back), { mute: true, music: 0.25, sfx: 0.4 });
  // a save from before there was sound
  const old = JSON.parse(G.serialize(G.newState(0)));
  delete old.settings.mute; delete old.settings.music; delete old.settings.sfx;
  assert.deepEqual(G.audioSettings(G.load(JSON.stringify(old), 0)), { mute: false, music: D.AUDIO.music, sfx: D.AUDIO.sfx });
});

/* ---------- Car sounds: the profile from a car's build, and the rev model (no audio here) ---------- */
require('../src/carsound.js');
const CS = globalThis.DT.carSound;
const sounds = (model, parts, kit) => CS.profile({ model, parts: Object.assign({ engine: 0, turbo: 0, tires: 0, suspension: 0, stance: 0, angle: 0 }, parts), kit: kit || 'stock' });

test('car sound: the profile follows the model, the Engine and Turbo parts and the body kit', () => {
  // every model has an engine of its own
  for (const m of D.MODELS) assert.ok(CS.ENGINES[m.id], m.id + ' has an engine sound');
  assert.equal(new Set(D.MODELS.map((m) => JSON.stringify(CS.ENGINES[m.id]))).size, D.MODELS.length, 'no two alike');
  assert.equal(sounds('raijin').induction, null, 'the Raijin is a normal engine, not an electric whine');
  // a stock car has no turbo to hear; the Turbo part brings it in, stage by stage
  const stock = sounds('kumo');
  assert.equal(stock.induction, null);
  assert.equal(stock.pops, 0);
  const street = sounds('kumo', { turbo: 1 }), race = sounds('kumo', { turbo: 3 }), top = sounds('kumo', { turbo: 8 });
  assert.equal(street.induction, 'turbo');
  assert.ok(!street.blowOff && !street.flutter, 'Street: a faint spool, no blow-off');
  assert.ok(race.blowOff && !race.flutter, 'Race: a blow-off');
  assert.ok(top.flutter && top.pops > 0, 'the top stages flutter and pop');
  assert.ok(street.boost < race.boost && race.boost < top.boost);
  assert.ok(top.spoolUp < street.spoolUp, 'a bigger turbo spools more slowly');
  // the Engine part: deeper and louder
  const built = sounds('kumo', { engine: 6 });
  assert.ok(built.level > stock.level && built.drive > stock.drive && built.deep > stock.deep);
  // the Boosted kit is a supercharger: a whine, and no blow-off whatever the Turbo stage
  for (const turbo of [0, 3, 8]) {
    const b = sounds('kaze', { turbo }, 'boosted');
    assert.equal(b.induction, 'super');
    assert.ok(!b.blowOff && !b.flutter);
  }
  assert.ok(sounds('kaze', {}, 'boosted').boost < sounds('kaze', { turbo: 1 }, 'boosted').boost, 'faint on a stock Turbo part');
  // the Twin Turbo kit: two turbos, faint on a stock part, quick to spool, with pops
  const twin0 = sounds('kaze', {}, 'twinturbo'), twin4 = sounds('kaze', { turbo: 4 }, 'twinturbo');
  assert.deepEqual([twin0.induction, twin0.turbos], ['turbo', 2]);
  assert.ok(twin0.boost > 0 && twin0.boost < street.boost);
  assert.ok(twin4.flutter && twin4.pops > 0 && twin4.spoolUp > race.spoolUp);
  assert.equal(sounds('kaze', { turbo: 4 }).turbos, 1);
  // the other kits
  assert.ok(sounds('kumo', { turbo: 3 }, 'drift').whoosh > race.whoosh, 'Drift kit: more whoosh');
  const kaido = sounds('kumo', {}, 'kaido');
  assert.ok(kaido.straightPipe && kaido.pops > 0 && kaido.drive > stock.drive, 'Kaido Racer: straight pipes and crackles');
  assert.ok(sounds('kumo', {}, 'timeattack').antilag && !stock.antilag, 'Time Attack: anti-lag');
  for (const kit of ['pro', 'widebody']) assert.ok(sounds('kumo', {}, kit).intake > stock.intake, kit + ': intake roar');
  for (const kit of ['street', 'rally', 'trackday', 'clean']) assert.deepEqual(sounds('kumo', {}, kit), stock, kit + ' is body parts only');
  // tyres squeal more with Tires and the Angle kit
  assert.ok(sounds('kumo', { tires: 4 }).tyre > stock.tyre && sounds('kumo', { angle: 4 }).tyre > stock.tyre);
  // every kit in the game is known
  for (const k of D.KITS) assert.ok(CS.describe(sounds('kumo', { turbo: 5 }, k.id)).length > 0);
});

test('car sound: the rev model blips on the line, climbs through the gears, spins up in a slide and lifts on a flick', () => {
  const P = sounds('kumo', { turbo: 6 }), d = CS.driver(P, G.seeded(3)), dt = 1 / 60;
  const drive = (secs, inp) => { const out = { events: [], max: 0, min: 1e9, spool: 0, last: null }; for (let t = 0; t < secs; t += dt) { const o = d.step(dt, Object.assign({ maxSlip: 0.9, count: 2.4 }, typeof inp === 'function' ? inp(t) : inp)); out.events.push(...o.events); out.max = Math.max(out.max, o.rpm); out.min = Math.min(out.min, o.rpm); out.spool = Math.max(out.spool, o.spool); out.last = o; } return out; };
  // the countdown: three blips, no blow-off events
  const line = drive(2.4, (t) => ({ hold: 2.4 - t, speed: 0, slip: 0, drifting: false }));
  assert.ok(line.max > P.redline * 0.45 && line.max < P.redline * 0.8, 'blips');
  assert.equal(line.events.length, 0);
  // away: through the gears, each change a lift
  const pull = drive(5, (t) => ({ speed: 8 + t * 4, slip: 0, drifting: false }));
  assert.ok(pull.events.filter((e) => e.type === 'lift').length >= 2, 'gear changes');
  assert.ok(pull.spool > 0.5, 'on boost');
  assert.ok(pull.max <= P.redline * 1.01);
  // a long slide: the wheels spin up to the limiter, which chops the throttle
  let chopped = 0;
  const slide = drive(2, () => ({ speed: 24, slip: 0.85, drifting: true }));
  for (let t = 0; t < 1; t += dt) if (d.step(dt, { speed: 24, slip: 0.85, drifting: true, maxSlip: 0.9 }).throttle < 0.5) chopped++;
  assert.ok(slide.max > P.redline * 0.95, 'near the redline');
  assert.ok(chopped > 5 && chopped < 55, 'the limiter chops, it does not hold the throttle shut');
  // a flick the other way: a lift, with boost to blow off
  while (d.state.lift > 0 || !d.state.thr) d.step(dt, { speed: 24, slip: 0.85, drifting: true, maxSlip: 0.9 });   // not in the middle of a feathered lift
  const flick = drive(0.3, () => ({ speed: 24, slip: -0.85, drifting: true }));
  const lift = flick.events.find((e) => e.type === 'lift');
  assert.ok(lift && lift.spool > 0.25 && lift.rev > 0.55);
  // the run is over: back to idle, off the throttle
  const end = drive(3, () => ({ speed: 5, slip: 0, drifting: false, done: true }));
  assert.ok(end.last.rpm < P.idle * 1.2 && end.last.throttle === 0 && end.last.spool < 0.05);
  // anti-lag bangs only for the Time Attack kit, and only off the throttle
  const ta = CS.driver(sounds('kumo', { turbo: 3 }, 'timeattack'), G.seeded(5));
  let bangs = 0;
  for (let t = 0; t < 2; t += dt) bangs += ta.step(dt, { speed: 24, slip: t < 1 ? 0.8 : -0.8, drifting: true, maxSlip: 0.9 }).events.filter((e) => e.type === 'bang').length;
  assert.ok(bangs >= 1);
  assert.equal(slide.events.filter((e) => e.type === 'bang').length, 0);
});

test('venue sound: cars are heard only when the view is zoomed in on them, by where they are in it and what they are doing', () => {
  const V = CS.VENUE, mix = (v, o) => CS.venueMix(Object.assign({ state: 'run', sx: 0, sy: 0 }, v), Object.assign({ zoom: V.full, n: 1 }, o));
  // at the normal view and zoomed out there is no car sound at all, whatever the car is doing and wherever it is
  assert.ok(V.from > 1 && V.full > V.from);
  for (const zoom of [0.4, 0.75, 1, V.from]) {
    assert.equal(CS.venueHeard(zoom), 0, 'zoom ' + zoom);
    for (const st of ['run', 'spin', 'pitdrive', 'merge', 'queue', 'wait', 'repair', 'parked']) assert.equal(mix({ state: st }, { zoom }).gain, 0, st + ' at zoom ' + zoom);
  }
  // zooming in brings them up smoothly, to full
  let was = 0;
  for (let z = V.from; z <= V.full + 1e-9; z += 0.05) { const h = CS.venueHeard(z); assert.ok(h >= was && h <= 1); was = h; }
  assert.equal(CS.venueHeard(V.full), 1); assert.equal(CS.venueHeard(3.5), 1);
  assert.ok(CS.venueHeard((V.from + V.full) / 2) > 0.3 && CS.venueHeard((V.from + V.full) / 2) < 0.7);
  // zoomed in, the middle of the view is loudest; it fades towards the edge and beyond
  const mid = mix({}), edge = mix({ sx: 1 }), off = mix({ sx: 2.5 });
  assert.ok(Math.abs(mid.gain - V.level) < 1e-9, 'one car in the middle of a zoomed-in view is the venue level');
  assert.ok(edge.gain < mid.gain * 0.5 && off.gain < edge.gain * 0.5 && off.gain > 0);
  // left of the view is in the left ear, right in the right, the middle in both
  assert.ok(mix({ sx: -0.8 }).pan < -0.4 && mix({ sx: 0.8 }).pan > 0.4 && mid.pan === 0);
  assert.ok(Math.abs(mix({ sx: 9 }).pan) <= 0.85, 'never hard to one side');
  // far cars are muffled, near ones clear
  assert.ok(off.cutoff < edge.cutoff && edge.cutoff < mid.cutoff);
  // closer still: a little louder, never past the cap
  assert.ok(mix({}, { zoom: 3.5 }).gain > mid.gain && mix({}, { zoom: 3.5 }).gain <= V.max);
  // more cars: each a little quieter, all of them together still louder
  const six = mix({}, { n: 6 });
  assert.ok(six.gain < mid.gain && six.gain * Math.sqrt(6) > mid.gain);
  // a car with no driver is silent; one standing in the pits idles, quieter than a car at work
  assert.equal(mix({ state: 'parked' }).gain, 0);
  for (const st of ['wait', 'repair']) assert.ok(mix({ state: st }).gain > 0 && mix({ state: st }).gain < mid.gain * 0.6, st);
  // only the loudest few cars have a voice (the ones the view is zoomed in on): six cars across the view, two voices
  const six6 = [-2.4, -1.2, -0.3, 0.5, 1.4, 2.6].map((sx, id) => ({ id, state: 'run', sx, sy: 0 }));
  assert.equal(V.voices, 2);
  assert.deepEqual(CS.venuePick(six6, { zoom: 2 }, new Set()), [2, 3], 'the two nearest the middle, loudest first');
  assert.deepEqual(CS.venuePick(six6, { zoom: 1 }, new Set()), [], 'none at the normal view');
  assert.deepEqual(CS.venuePick(six6.map((v) => Object.assign({}, v, { state: 'parked' })), { zoom: 2 }, new Set()), [], 'none for cars with no driver');
  assert.deepEqual(CS.venuePick(six6.slice(0, 1), { zoom: 2 }, new Set()), [0], 'a lone car far off to the side still has one');
  // a car that has a voice keeps it until another is clearly louder
  const pair = [{ id: 'a', state: 'run', sx: 0.5, sy: 0 }, { id: 'b', state: 'run', sx: 0.4, sy: 0 }, { id: 'c', state: 'run', sx: 0.3, sy: 0 }];
  assert.deepEqual(CS.venuePick(pair, { zoom: 2 }, new Set()), ['c', 'b']);
  assert.deepEqual(CS.venuePick(pair, { zoom: 2 }, new Set(['a', 'b'])).sort(), ['a', 'b'], 'a little louder is not enough to take a voice');
  pair[2].sx = 0; pair[0].sx = 1.2;
  assert.ok(CS.venuePick(pair, { zoom: 2 }, new Set(['a', 'b'])).includes('c'), 'much louder is');
  // what the rev model is told: sliding on the track, trundling in the pit lane, standing still
  const run = CS.venueInput({ state: 'run', speed: 18, slip: -0.5, maxSlip: 0.8 });
  assert.ok(run.drifting && run.slip === -0.5 && run.speed === 18 && !run.done && !run.cruise);
  assert.ok(!CS.venueInput({ state: 'run', speed: 18, slip: 0.05, maxSlip: 0.8 }).drifting);
  for (const st of ['pitdrive', 'merge', 'queue']) assert.ok(CS.venueInput({ state: st, speed: 6 }).cruise, st);
  for (const st of ['wait', 'repair', 'spin']) assert.ok(CS.venueInput({ state: st, speed: 3 }).done, st);
  // the rev model in the pit lane: part throttle, revs between idle and half way; pulling in off the track is a lift
  const P = sounds('kumo', { turbo: 6 }), d = CS.driver(P, G.seeded(9)), dt = 1 / 60;
  for (let t = 0; t < 2; t += dt) d.step(dt, { speed: 20, slip: 0.7, drifting: true, maxSlip: 0.8 });
  while (d.state.lift > 0 || !d.state.thr) d.step(dt, { speed: 20, slip: 0.7, drifting: true, maxSlip: 0.8 });
  let lifts = 0, last = null;
  for (let t = 0; t < 3; t += dt) { last = d.step(dt, CS.venueInput({ state: 'pitdrive', speed: 6 })); lifts += last.events.filter((e) => e.type === 'lift').length; }
  assert.equal(lifts, 1, 'one lift as it comes off the track');
  assert.ok(last.rpm > P.idle * 1.1 && last.rpm < P.redline * 0.5 && last.throttle > 0 && last.throttle < 0.5);
  for (let t = 0; t < 3; t += dt) last = d.step(dt, CS.venueInput({ state: 'wait', speed: 0 }));
  assert.ok(last.rpm < P.idle * 1.1 && last.throttle === 0, 'idling in the pits');
});

test('car models: every part of every shaped car and body kit sits on the car, above the ground and clear of the wheels', () => {
  require('../src/carbody.js');
  const CB = globalThis.DT.carBody;
  // the check itself: a part 5 cm above the bonnet floats, one in a tyre hits a wheel, one under the car reaches the ground
  const T = CB.build('kumo', { kit: 'drift', track: true });
  T.geo.tag = 'TEST';
  T.geo.box('red', 1.1, T.topAt(1.1, 0) + 0.08, 0, 0.1, 0.05, 0.1);
  T.geo.box('red', T.wheelX, T.wheelY, T.wheelZ + T.track, 0.05, 0.05, 0.05);
  T.geo.box('red', 0, 0.01, 0, 0.3, 0.05, 0.3);
  const caught = CB.problems(T).join(' | ');
  assert.match(caught, /TEST.*floats/); assert.match(caught, /hits a wheel/); assert.match(caught, /reaches the ground/);
  // every kit in the shop has a shaped build, and every shaped model with every kit passes
  for (const k of D.KITS) assert.ok(CB.KITS[k.id], 'no shaped build for kit ' + k.id);
  // every model has a shape (there is no other build), as long and as wide as its data says (wide: at its widest)
  for (const m of D.MODELS) {
    assert.ok(CB.has(m.id), 'no shape for ' + m.id);
    assert.equal(!!m.mid, !!CB.SHAPES[m.id].engine, m.id + ': mid-engined in the data exactly when its shape has an engine cover');
    assert.ok(!CB.build(m.id, { kit: 'boosted' }).geo.groups.red, m.id + ': the Boosted kit has no red parts (its flares are in the body colour)');
    if (m.mid) for (const k of ['twinturbo', 'boosted']) {   // their own versions: scoops, snorkel and louvres, no metal blower or turbo housings
      const metal = CB.build(m.id, { kit: k, track: true }).geo.parts.filter((P) => /^bonnet: .*metal/.test(P.name));   // turbo housings, a blower case
      assert.equal(metal.length, 0, m.id + ' ' + k + ' has no turbos or blower showing');
      assert.ok(D.KITS.find((x) => x.id === k).blurbMid, k + ' has a description for mid-engined cars');
    }
    const B = CB.build(m.id);
    assert.ok(Math.abs(B.front - B.rear - m.body.len) < 0.01, m.id + ' length');
    const widest = 2 * Math.max(...CB.SHAPES[m.id].width.map((q) => q[1]));                     // at its widest
    assert.ok(Math.abs(widest - m.body.wid) < 0.06, m.id + ' width ' + widest.toFixed(2));
  }
  for (const model of Object.keys(CB.SHAPES)) {
    for (const k of D.KITS) {
      const B = CB.build(model, { kit: k.id, track: true });
      assert.deepEqual(CB.problems(B, CB.pods(model, true)), [], model + ' with the ' + k.name);
      // in proportion: no more than 0.6 m longer than the body (more for the Time Attack and Kaido kits), 0.45 m wider a side, 1.1 m above the roof
      const b = B.geo.parts.reduce((m, P) => P.t.reduce((m2, t) => t.reduce((m3, v) => [Math.min(m3[0], v[0]), Math.max(m3[1], v[0]), Math.max(m3[2], Math.abs(v[2])), Math.max(m3[3], v[1])], m2), m), [Infinity, -Infinity, 0, 0]);
      const len = B.front - B.rear;
      assert.ok(b[1] - b[0] < len + ({ kaido: 1.9, timeattack: 0.85 }[k.id] || 0.6), model + ' ' + k.id + ' length ' + (b[1] - b[0]).toFixed(2));
      assert.ok(b[2] < B.W + 0.45, model + ' ' + k.id + ' half width ' + b[2].toFixed(2));
      assert.ok(b[3] < B.roofY + 1.1, model + ' ' + k.id + ' height ' + b[3].toFixed(2));
    }
  }
});
