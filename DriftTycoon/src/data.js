/* Drift Tycoon — tuning data. Every number the game uses lives here. */
(function (root) {
  'use strict';
  const DT = (root.DT = root.DT || {});

  /* One knob for the price of every look, tuned with the pacing sim (tools/sim.js --bar) to a whole game of
     about 23 hours. */
  const LOOKS_PRICE = 11;
  DT.data = {
    /* Prices are set for a team that goes Street Drifting: a decent run pays several times what the
       venue earns over the same time, so a team that only idles moves about five times slower. */
    START_CASH: 150,

    /* Parts come in a few big stages, not many small levels. Each stage adds `per` to that part's
       multiplier (parts multiply each other). Buying stage n+1 costs the part's `cost` x PART_STAGE_COST[n]: the
       Parking Lot's two stages are 1x and 50x, and every later stage is priced for the venue that puts it on sale, so
       a full team's new stage takes about the first half of the time spent there. Parts belong to the
       pit, so they carry over when the car is traded up; their prices do not depend on the car.
       `crash` multiplies the car's crash rate once per stage. */
    PART_STAGE_COST: [1, 50, 1e4, 7.5e5, 6.25e7, 4.375e9, 1.875e11, 9.375e12],   // was 50x a stage: x4, x6, x10, x14, x12, x12 from the Docks on
    AUDIO: { music: 0.6, sfx: 0.8 },   // the Music and Sounds volumes a new game starts with (0..1)
    PART_MAX: 8,
    PART_STAGES: ['Stock', 'Street', 'Sport', 'Race', 'Pro', 'Works', 'Prototype', 'Unlimited', 'Legend'],
    PARTS: [
      { id: 'engine', name: 'Engine', blurb: 'Pulls harder out of every bend', per: 0.25, cost: 200, crash: 1.0 },
      { id: 'turbo', name: 'Turbo', blurb: 'Big boost, a little more risk', per: 0.3, cost: 800, crash: 1.07 },
      { id: 'tires', name: 'Tires', blurb: 'Puts the power down sideways and runs wide less', per: 0.12, cost: 60, crash: 0.9 },
      { id: 'suspension', name: 'Suspension', blurb: 'Answers the wheel quicker, for fast changes of direction', per: 0.08, cost: 110, crash: 0.75 },
      { id: 'stance', name: 'Stance', blurb: 'Low and wide. The crowd loves it', per: 0.15, cost: 320, crash: 1.0 },
      { id: 'angle', name: 'Angle kit', blurb: 'More steering lock, bigger angle', per: 0.2, cost: 500, crash: 1.0 },
    ],

    /* Cars are fictional. `base` is style points a second before parts and driver.
       Each model scores 4x the last and costs 100x the last: prices have to outrun what they
       earn, or the game snowballs. `body` drives the low-poly model. `drive` is how the model drives in Drift
       mode: `power` is its own power, counted as extra Engine stages (each newer model has more), and `agile` its
       character, from -1 (long or heavy: steady, slower to change direction) to 1 (small and light: quick to
       turn in and to answer). */
    MODELS: [
      { id: 'kumo', kitScale: 1, drive: { power: 0, agile: 0.2 }, name: 'Kumo 180', blurb: 'Light pop-up-lamp coupe. Every team starts here.', cost: 800, base: 2,
        body: { len: 4.1, wid: 1.75, cabLen: 2.0, cabOff: -0.35, cabH: 0.58, tf: 0.55, tr: 0.75, wing: 0 } },
      { id: 'hachi', kitScale: 6, drive: { power: 0.57, agile: 1 }, name: 'Hachi Coupe', blurb: 'Boxy little hatch that punches up.', cost: 60000, base: 8,
        body: { len: 3.9, wid: 1.7, cabLen: 2.1, cabOff: -0.45, cabH: 0.62, tf: 0.5, tr: 0.3, wing: 0 } },
      { id: 'kaze', kitScale: 40, drive: { power: 1.14, agile: -0.6 }, name: 'Kaze Tourer', blurb: 'Four doors, straight six, endless smoke.', cost: 1.5e7, base: 32,
        body: { len: 4.6, wid: 1.8, cabLen: 2.4, cabOff: -0.2, cabH: 0.6, tf: 0.55, tr: 0.55, wing: 0 } },
      { id: 'rotor', kitScale: 250, drive: { power: 1.71, agile: 0.8 }, name: 'Rotor Seven', blurb: 'Screaming rotary with a long nose.', cost: 1.5e9, base: 128,
        body: { len: 4.3, wid: 1.85, cabLen: 1.8, cabOff: -0.5, cabH: 0.52, tf: 0.7, tr: 0.8, wing: 1 } },
      { id: 'skyward', kitScale: 1500, drive: { power: 2.29, agile: -0.2 }, name: 'Skyward R', blurb: 'Wide-body legend with round tail lamps.', cost: 1.5e11, base: 512,
        body: { len: 4.6, wid: 1.95, cabLen: 2.1, cabOff: -0.3, cabH: 0.58, tf: 0.6, tr: 0.6, wing: 1 } },
      { id: 'shogun', kitScale: 10000, drive: { power: 2.86, agile: -0.7 }, name: 'Shogun GT', blurb: 'A thousand horsepower and a wing to match.', cost: 1.5e13, base: 2048,
        body: { len: 4.7, wid: 2.0, cabLen: 2.0, cabOff: -0.4, cabH: 0.54, tf: 0.75, tr: 0.9, wing: 2 } },
      { id: 'raijin', kitScale: 6e4, drive: { power: 3.43, agile: 0.4 }, name: 'Raijin RS', blurb: 'Low, wide and electric blue at heart. Built for the city at night.', cost: 1.5e15, base: 8192,
        body: { len: 4.5, wid: 2.0, cabLen: 1.9, cabOff: -0.35, cabH: 0.5, tf: 0.7, tr: 0.85, wing: 2 } },
      { id: 'kaiju', kitScale: 4e5, drive: { power: 4, agile: -1 }, name: 'Kaiju X', blurb: 'A monster of a car. Nobody quite knows what is under the bonnet.', cost: 1.5e17, base: 32768,
        body: { len: 4.9, wid: 2.1, cabLen: 1.8, cabOff: -0.45, cabH: 0.48, tf: 0.8, tr: 1.0, wing: 2 } },
    ],

    /* Cosmetics. Bought per car with cash at a set price that never changes. The crowd likes a good-looking car.
       Paid items come in tiers (COSMETIC_TIERS below): every item of a tier costs the same, goes on sale at the
       same street cred `rank`, and gives the same `style` bonus at the venue. A car gets, in each category
       (paint, rims, kit, underglow), the bonus of the best tier it owns, whatever it is wearing, so the look is free
       to choose. Bonuses of the four categories add up. Looks do nothing on the street.
       Looks are made for one car model (price x the model's kitScale): a traded-up car starts with free ones. A paint's `finish` changes how it is drawn:
       matte, pearl, chrome, or shift (it slides between `color` and `color2`). */
    PAINTS: [
      { id: 'red', name: 'Factory Red', color: '#ff5a36', cost: 0, rank: 0 },
      { id: 'blue', name: 'Factory Blue', color: '#19b3f5', cost: 0, rank: 0 },
      { id: 'yellow', name: 'Factory Yellow', color: '#ffd23f', cost: 0, rank: 0 },
      { id: 'green', name: 'Factory Green', color: '#7ed957', cost: 0, rank: 0 },
      { id: 'violet', name: 'Factory Violet', color: '#b56bff', cost: 0, rank: 0 },
      { id: 'pink', name: 'Factory Pink', color: '#ff6fb5', cost: 0, rank: 0 },
      { id: 'white', name: 'Pearl White', color: '#f4f6fa', tier: 'street' },
      { id: 'black', name: 'Gloss Black', color: '#20242e', tier: 'street' },
      { id: 'gunmetal', name: 'Gunmetal', color: '#6b7386', tier: 'street' },
      { id: 'forest', name: 'Forest Green', color: '#1f6b4a', tier: 'street' },
      { id: 'midnight', name: 'Midnight Blue', color: '#1c2f8f', tier: 'street' },
      { id: 'burnt', name: 'Burnt Orange', color: '#d9651a', tier: 'street' },
      { id: 'grape', name: 'Midnight Purple', color: '#4b2a8c', tier: 'custom' },
      { id: 'teal', name: 'Lagoon Teal', color: '#12a59a', tier: 'custom' },
      { id: 'gold', name: 'Champagne Gold', color: '#d8b45a', tier: 'custom' },
      { id: 'magenta', name: 'Hot Magenta', color: '#e0177f', tier: 'custom' },
      { id: 'silver', name: 'Liquid Silver', color: '#c9d2e0', tier: 'custom' },
      { id: 'blood', name: 'Blood Red', color: '#a30f1f', tier: 'custom' },
      { id: 'matteblack', name: 'Matte Black', color: '#24262d', finish: 'matte', tier: 'show' },
      { id: 'pearlfrost', name: 'Pearl Frost', color: '#e8eefc', finish: 'pearl', tier: 'show' },
      { id: 'chrome', name: 'Mirror Chrome', color: '#c9d3e2', finish: 'chrome', tier: 'show' },
      { id: 'shiftviolet', name: 'Violet Shift', color: '#6a2cff', color2: '#19e0c8', finish: 'shift', tier: 'legend' },
      { id: 'goldchrome', name: 'Gold Chrome', color: '#f2c14e', finish: 'chrome', tier: 'legend' },
      { id: 'inferno', name: 'Inferno Shift', color: '#ff3a1a', color2: '#ffd23f', finish: 'shift', tier: 'legend' },
    ],
    FACTORY_PAINTS: ['red', 'blue', 'yellow', 'green', 'violet', 'pink'],   // free; new cars arrive in one of these
    /* Rims: `spokes` 0 is a plain disc; `r` is the rim's radius in metres (the tire is 0.4). */
    RIMS: [
      { id: 'steel', name: 'Steelies', color: '#dfe5ee', spokes: 0, r: 0.22, cost: 0, rank: 0 },
      { id: 'five', name: 'Silver Five-Spoke', color: '#e6ebf2', spokes: 5, r: 0.3, tier: 'sport' },
      { id: 'six', name: 'White Six-Spoke', color: '#ffffff', spokes: 6, r: 0.3, tier: 'sport' },
      { id: 'bronze', name: 'Bronze Mesh', color: '#b07a3c', spokes: 10, r: 0.3, tier: 'sport' },
      { id: 'dish', name: 'Black Deep Dish', color: '#2a2f3b', spokes: 0, r: 0.31, tier: 'sport' },
      { id: 'goldfive', name: 'Gold Five-Spoke', color: '#e8b730', spokes: 5, r: 0.31, tier: 'pro' },
      { id: 'neon', name: 'Neon Six-Spoke', color: '#2ff5e0', spokes: 6, r: 0.31, tier: 'pro' },
      { id: 'carbon', name: 'Carbon Ten-Spoke', color: '#3a404e', spokes: 10, r: 0.32, tier: 'show' },
      { id: 'chromedish', name: 'Chrome Deep Dish', color: '#eef2f8', spokes: 0, r: 0.32, tier: 'show' },
      { id: 'goldmesh', name: 'Gold Mesh', color: '#e8b730', spokes: 14, r: 0.32, tier: 'show' },
      { id: 'pinkfive', name: 'Neon Pink Twin-Five', color: '#ff4fd8', spokes: 10, r: 0.33, tier: 'legend' },
      { id: 'forged', name: 'Forged Titanium', color: '#a9b4cc', spokes: 7, r: 0.34, tier: 'legend' },
    ],
    KITS: [
      { id: 'stock', name: 'Stock body', blurb: 'As it left the factory.', cost: 0, rank: 0 },
      { id: 'street', name: 'Street kit', blurb: 'Front lip, side skirts and a lip spoiler.', tier: 'street' },
      { id: 'rally', name: 'Rally kit', blurb: 'Mud flaps, round spotlights on the front bumper and a roof vent.', tier: 'street' },
      { id: 'trackday', name: 'Track Day kit', blurb: 'Red tow hooks, bonnet pins, a small ducktail and number roundels on the doors.', tier: 'street' },
      { id: 'clean', name: 'Clean kit', blurb: 'A body-coloured splitter and skirts, a ducktail and a sun strip across the windscreen.', tier: 'street' },
      { id: 'drift', name: 'Drift kit', blurb: 'Wide arches, a front-mount intercooler and a GT wing.', tier: 'amateur' },
      { id: 'twinturbo', name: 'Twin Turbo kit', blurb: 'Two big turbos through the bonnet, a vented bumper, a short ducktail with a low wing and side-exit exhausts.', tier: 'amateur' },
      { id: 'boosted', name: 'Boosted kit', blurb: 'A big supercharger through the bonnet, with its drive belt and a scoop on top, a lip wing and red arch flares.', tier: 'amateur' },
      { id: 'pro', name: 'Pro kit', blurb: 'Full wide-body: canards, a bonnet scoop and a roof scoop, a diffuser and a big wing.', tier: 'pro' },
      { id: 'widebody', name: 'Widebody', blurb: 'Bolt-on overfenders, a front lip, a carbon bonnet scoop, finned skirts and a ducktail with a tall wing.', tier: 'pro' },
      { id: 'timeattack', name: 'Time Attack', blurb: 'A huge two-element wing on tall end plates, a deep splitter, canards, a vented bonnet and a finned diffuser.', tier: 'top' },
      { id: 'kaido', name: 'Kaido Racer', blurb: 'A long chin spoiler, a big bonnet scoop, boxy flares, exhaust pipes raked up past the roof and a towering wing.', tier: 'top' },
    ],
    /* Underglow: a coloured light under the car. The rainbow cycles through every colour. */
    GLOWS: [
      { id: 'none', name: 'No underglow', color: '#2a3142', cost: 0, rank: 0 },
      { id: 'cyan', name: 'Cyan Glow', color: '#3cf0ff', tier: 'glow' },
      { id: 'pink', name: 'Pink Glow', color: '#ff4fd8', tier: 'glow' },
      { id: 'violet', name: 'Violet Glow', color: '#a06bff', tier: 'glow' },
      { id: 'gold', name: 'Gold Glow', color: '#ffd23f', tier: 'show' },
      { id: 'rainbow', name: 'Rainbow Cycle', color: '#ff5a36', rainbow: true, tier: 'show' },
    ],

    /* Cosmetic tiers, by kind, cheapest first. An item's `tier` names one of these; the tier's style, cost and
       rank are copied onto the item when the data loads. The cost is for a Kumo: every look costs that times the car
       model's kitScale. The four kinds are priced alike: a tier costs about what the body kit that goes on sale at
       the same rank would. */
    COSMETIC_TIERS: {
      paint: [
        { id: 'street', name: 'Street paints', style: 0.06, cost: 25000 * LOOKS_PRICE, rank: 1 },
        { id: 'custom', name: 'Custom paints', style: 0.18, cost: 2.5e6 * LOOKS_PRICE, rank: 6 },
        { id: 'show', name: 'Show paints', style: 0.27, cost: 2e9 * LOOKS_PRICE, rank: 13 },
        { id: 'legend', name: 'Legend paints', style: 0.36, cost: 1e11 * LOOKS_PRICE, rank: 17 },
      ],
      rims: [
        { id: 'sport', name: 'Sport rims', style: 0.08, cost: 6e4 * LOOKS_PRICE, rank: 2 },
        { id: 'pro', name: 'Pro rims', style: 0.2, cost: 6e6 * LOOKS_PRICE, rank: 7 },
        { id: 'show', name: 'Show rims', style: 0.3, cost: 2e9 * LOOKS_PRICE, rank: 13 },
        { id: 'legend', name: 'Legend rims', style: 0.38, cost: 1e11 * LOOKS_PRICE, rank: 17 },
      ],
      kit: [
        { id: 'street', name: 'Street kits', style: 0.12, cost: 1e6 * LOOKS_PRICE, rank: 5 },
        { id: 'amateur', name: 'Amateur kits', style: 0.22, cost: 1.5e7 * LOOKS_PRICE, rank: 8 },
        { id: 'pro', name: 'Pro kits', style: 0.35, cost: 7e8 * LOOKS_PRICE, rank: 12 },
        { id: 'top', name: 'Top kits', style: 0.7, cost: 1e11 * LOOKS_PRICE, rank: 17 },
      ],
      glow: [
        { id: 'glow', name: 'Underglow', style: 0.12, cost: 2.7e8 * LOOKS_PRICE, rank: 11 },
        { id: 'show', name: 'Show underglow', style: 0.22, cost: 4e10 * LOOKS_PRICE, rank: 16 },
      ],
    },

    /* Drivers. Base stats are rolled evenly inside the rarity's range. Seat time earns experience;
       every level adds LEVEL_STAT of the base stats, up to the rarity's level cap.
       `trait` is the chance that a driver of that rarity has a trait. */
    RARITIES: [
      { id: 'common', name: 'Common', weight: 60, min: 8, max: 30, cap: 10, trait: 0.35, color: '#8d99ad' },
      { id: 'rare', name: 'Rare', weight: 28, min: 25, max: 50, cap: 15, trait: 0.6, color: '#2f9bff' },
      { id: 'epic', name: 'Epic', weight: 10, min: 45, max: 75, cap: 20, trait: 1, color: '#b05cff' },
      { id: 'legendary', name: 'Legendary', weight: 2, min: 70, max: 100, cap: 25, trait: 1, color: '#ffab00' },
    ],
    TRAITS: [
      { id: 'showboat', name: 'Showboat', blurb: '+25% style, but crashes 30% more often', style: 1.25, crash: 1.3 },
      { id: 'steady', name: 'Safe Hands', blurb: 'Crashes half as often', crash: 0.5 },
      { id: 'learner', name: 'Quick Learner', blurb: 'Gains experience 60% faster', xp: 1.6 },
      { id: 'fanfav', name: 'Crowd Favourite', blurb: '+10% crowd while they have a seat', crowd: 0.1 },
      { id: 'sponsor', name: 'Sponsor Magnet', blurb: '+8% cash while they have a seat', cash: 0.08 },
      { id: 'gearhead', name: 'Gearhead', blurb: 'Their car is repaired 35% faster', repair: 0.65 },
      { id: 'tandem', name: 'Tandem Ace', blurb: '+6% style for every other car with a driver', perCar: 0.06 },
    ],
    SKILL_DIV: 25,     // style x (1 + skill / 25)
    FLAIR_DIV: 200,    // style x (1 + flair / 200)
    CONTROL_HALF: 40,  // crash rate / (1 + control / 40)
    LEVEL_STAT: 0.08,  // each level adds 8% of the base stats
    /* You: the driver of your own cars. Your level is your street cred rank + 1 (1 to 20), each adding LEVEL_STAT of these
       base stats, like a team driver's level. YOU_NAME stands in until players choose a username. */
    YOU_STATS: { skill: 19, control: 19, flair: 19 }, YOU_NAME: 'You', YOU_HELMET: '#ff6b2c',
    XP_BASE: 90,       // seconds of drifting for level 2
    XP_GROWTH: 1.25,   // each level needs this much more than the last
    MENTOR_SHARE: 0.5, // a retiring driver passes this share of their experience to their replacement

    /* Tryouts: pay, three prospects show up, sign one or none. One driver per pit plus the reserve. */
    TRYOUT_SIZE: 3,
    TRYOUT_COST: 150, TRYOUT_GROWTH: 1.45,
    TRYOUT_COOLDOWN: 180,   // seconds between tryouts (waived while a car has nobody to drive it)
    RESERVE_SEATS: 1,
    FIRST_NAMES: ['Kenji', 'Tasha', 'Dmitri', 'Lena', 'Marco', 'Aiko', 'Jax', 'Priya', 'Sven', 'Rosa', 'Tobi', 'Mika',
      'Dara', 'Luca', 'Nia', 'Hiro', 'Zane', 'Ines', 'Otto', 'Yuki', 'Cole', 'Farah', 'Remy', 'Sora'],
    LAST_NAMES: ['Mori', 'Vance', 'Volkov', 'Kowalski', 'Santos', 'Tanaka', 'Reyes', 'Lindqvist', 'Okafor', 'Bianchi',
      'Park', 'Hale', 'Nakamura', 'Duarte', 'Fischer', 'Quinn', 'Abara', 'Leclair', 'Ito', 'Marsh'],
    NICKNAMES: ['Sideways', 'Smokey', 'Clutch-Kick', 'Wall-Tap', 'Backwards', 'Full-Lock', 'Handbrake', 'Limiter',
      'Tandem', 'Zip-Tie', 'Manji', 'Feint'],
    HELMETS: ['#ff5a36', '#19b3f5', '#ffd23f', '#7ed957', '#b56bff', '#ff6fb5', '#ffffff', '#20283a'],

    /* Crashes and mechanics. */
    BASE_CRASH: 1 / 80,   // crashes a second for a car with no control and stock parts
    REPAIR_BASE: 14,      // seconds
    REPAIR_STEP: 0.87,    // x per training level: 14 levels from REPAIR_BASE down to REPAIR_MIN
    REPAIR_MIN: 2,
    REJOIN_OVERHEAD: 4,   // seconds a crash costs besides the repair (spin, mechanic's run, rejoin)
    /* Mechanics: one per pit. Pit 1 comes with one; each pit opened lets the team hire one more, for MECH_HIRE_SHARE of
       that pit's price. Mechanics work the pits in order; a pit without its own waits for a free mechanic, and its
       repairs and pit stops take UNSTAFFED_SLOW times as long.
       Crew training: TRAIN_PER_VENUE levels go on sale at each venue (the best one owned), the first at
       MECH_TRAIN x the venue's scale x MECH_TRAIN_LEVELS[0], the second x MECH_TRAIN_LEVELS[1]. */
    MECH_MAX: 6,
    MECH_HIRE_SHARE: 0.2,
    UNSTAFFED_SLOW: 2,
    MECH_TRAIN: 2500, MECH_TRAIN_LEVELS: [10, 60], TRAIN_PER_VENUE: 2,
    MECH_NAMES: ['Gus', 'Bea', 'Mo', 'Tilly', 'Rex', 'Kit'],
    /* Pit stops: every car drives into its pit now and then to be worked on by a mechanic. It earns nothing
       meanwhile. Each car rolls its own times: the next stop comes after PIT_EVERY seconds of drifting, and the
       stop lasts PIT_TIME seconds, sliding down to PIT_TIME_TRAINED as the mechanics are trained to the top.
       PIT_OVERHEAD is the time a stop costs besides the work (driving in, the mechanic's walk, waiting to rejoin). */
    PIT_EVERY: [120, 180],
    PIT_TIME: [10, 20],
    PIT_TIME_TRAINED: [5, 15],
    PIT_OVERHEAD: 6,

    /* Each car of a model costs CAR_PRICE_GROWTH times more than the one before: the price is the model's cost x
       CAR_PRICE_GROWTH ^ (cars the team already has at that model or a better one). Trade-ups and new cars alike. */
    CAR_PRICE_GROWTH: 1.3,

    /* Venue. Pits = how many cars can run. */
    SLOT_COSTS: [0, 1200, 80000, 2e7, 2e9, 2e11],
    /* Venue upgrade lines. Every venue has all of them, each with its own levels; the next venue goes on sale
       only once every line at the best venue owned is at its top level. Each level multiplies one thing by `per`:
         crowd  how much style the crowd can cheer (it caps income)
         cash   cash for every point of style cheered
         style  every car's style
         media  tap bubbles come more often (gap x (1 - per x level)) and pay more (x (1 + 2 per x level))
       A level costs cost x the venue's `scale` x growth^level, so the top levels are a real share of what the
       next venue costs and arrive late in a venue's life. Every level shows on the venue. */
    VENUE: [
      { id: 'stands', name: 'Grandstands', blurb: 'Seats for more fans.',
        effect: 'crowd', per: Math.SQRT2, max: 10, cost: 3500, growth: 2 },
      { id: 'sponsors', name: 'Sponsors', blurb: 'Banners, an arch, flags, a blimp.',
        effect: 'cash', per: 1.09, max: 10, cost: 3300, growth: 2 },
      { id: 'prep', name: 'Track prep', blurb: 'Cones, kerbs, barriers, marshals.',
        effect: 'style', per: 1.054, max: 10, cost: 2600, growth: 2 },
      { id: 'lights', name: 'Lighting', blurb: 'Floodlights, lit kerbs, a light show.',
        effect: 'crowd', per: 1.5, max: 5, cost: 12000, growth: 3.5 },
      { id: 'surface', name: 'Track surface', blurb: 'Fresh tarmac, run-off paint, drift lines.',
        effect: 'style', per: 1.08, max: 5, cost: 18000, growth: 3.5 },
      { id: 'fans', name: 'Fan zone', blurb: 'Food stalls, merch, a big screen, fireworks.',
        effect: 'cash', per: 1.1, max: 5, cost: 24000, growth: 3.5 },
      { id: 'media', name: 'Media', blurb: 'Camera towers, a drone, a helicopter.',
        effect: 'media', per: 0.08, max: 5, cost: 9000, growth: 3.5 },
    ],

    /* The venue ladder. Every venue the team buys is kept, with its own grandstands, sponsors and track prep.
       The team runs at one venue at a time and can move between the ones it owns. What is on sale (pits, car
       models, part stages) follows the best venue owned; style, crowd and upgrade prices follow the venue
       the team is at. Each owned venue's track can also be driven in Drift mode.
         cost    price of the venue: about 25 minutes of Street Drifting at the venue before, fully built
         pits    most cars it can run          cars    car models it puts on sale
         style   multiplier on all style there  crowd   style a second the crowd can cheer with no grandstands
         scale   multiplier on the price of its grandstands, sponsors and track prep
         stage   highest part stage on sale there (an index into PART_STAGES), so parts last the whole ladder
       `track` (the drift line) and `theme` are for the 3D view. */
    /* The venue ladder. `drift` is the pace the venue is priced for: how many times its income a player earns
       while drifting (the pacing sim plays at exactly this; pay is set so an average test driver in the venue's
       own car earns about this). `bar` is the run (km) to aim for there, shown in the Drift menu: about what that
       driver does. `cash` is the venue's cash per style next to the others; it sets the pace of buying (drift pay
       is tied to income, so it scales both). The first three
       venues are the hook: they come quickly and ask for short runs. */
    VENUES: [
      { id: 'lot', name: 'Parking Lot', blurb: 'An empty car park behind the team shed. Everyone starts somewhere.',
        cost: 0, pits: 3, cars: ['kumo', 'hachi'], style: 1, crowd: 20, scale: 0.4, stage: 2, bar: 3.5, drift: 2.5, cash: 1.7 },
      { id: 'docks', name: 'Docks', blurb: 'Container stacks, cranes and a quay that is closed at night.',
        cost: 4e7, pits: 4, cars: ['kaze'], style: 4, crowd: 3000, scale: 250, stage: 3, bar: 4, drift: 5.1, cash: 1.15},
      { id: 'airfield', name: 'Airfield', blurb: 'A disused runway with room to go properly sideways.',
        cost: 6e9, pits: 5, cars: ['rotor'], style: 16, crowd: 1.2e5, scale: 3e4, stage: 4, bar: 4.5, drift: 7.5, cash: 1.3},
      { id: 'pro', name: 'Pro Circuit', blurb: 'A real race circuit, hired by the day: pit garages, kerbs and a proper grandstand.',
        cost: 7e11, pits: 6, cars: ['skyward'], style: 64, crowd: 5e6, scale: 2.5e6, stage: 5, bar: 5, drift: 10.1, cash: 1.1},
      { id: 'stadium', name: 'Stadium', blurb: 'A football stadium turned arena for the night: floodlights and sixty thousand seats.',
        cost: 6e13, pits: 6, cars: ['shogun'], style: 256, crowd: 2e8, scale: 1.5e8, stage: 6, bar: 5, drift: 12.1, cash: 0.75},
      { id: 'neon', name: 'Neon City', blurb: 'Downtown after dark, closed off for one night only. Every block is lit up.',
        cost: 2e15, pits: 6, cars: ['raijin'], style: 1024, crowd: 8e9, scale: 1e10, stage: 7, bar: 5, drift: 13.8, cash: 0.78, night: true },
      { id: 'carrier', name: 'Aircraft Carrier', blurb: 'The flight deck of a carrier at sea. Mind the edge.',
        cost: 8e16, pits: 6, cars: ['kaiju'], style: 4096, crowd: 3.2e11, scale: 2.5e11, stage: 8, bar: 5, drift: 15.2, cash: 0.45},
    ],
    VENUE_CASH: 2,                       // cash for every point of style the crowd cheers, before sponsors

    /* Street Drifting: the drive-it-yourself run down an endless mountain road. The code calls it "touge".
       Distances in metres, angles in radians. Where a value has two numbers, the road moves from the first
       to the second over the first RAMP_KM kilometres. */
    TOUGE: {
      STEP: 1, HALF_WIDTH: 6.2, CAR_HALF: 1.1, SLOPE: 0.11,
      START_STRAIGHT: 60,
      START_OFFSET: 18,                       // the car starts this far down the road, so there is road behind it
      LAP_LINE: 34,                           // a track's start line is this far ahead of the car's starting spot
      // The street gets harder in two stretches: from the start to RAMP_KM, then on to HARD_KM, where it stops.
      // Each pair below is [at the start, at RAMP_KM, at HARD_KM].
      RAMP_KM: 6, HARD_KM: 10,
      TURN_MIN: [0.6, 0.95, 1.05], TURN_MAX: [1.3, 1.4, 1.45],   // how far a bend swings the road away from straight downhill
      RADIUS_MIN: [23, 18, 16], RADIUS_MAX: [43, 28, 23],
      STRAIGHT_MIN: [13, 5, 4], STRAIGHT_MAX: [46, 13, 10],   // early straights are long enough to feel the car pull
      // The pace: the car's push and top speed grow SPEED_PER_KM a kilometre up to HARD_KM (twice as quick there),
      // then SPEED_PER_KM_LATE a kilometre for as long as the run lasts, so even the best car's run ends.
      SPEED_PER_KM: 0.1, SPEED_PER_KM_LATE: 0.03,
      // The Neon City Downtown street map: city streets instead of mountain bends. Each pair is [at the start,
      // at RAMP_KM, at HARD_KM], like the mountain road's; the chances are per feature.
      CITY: {
        CORNER_R: [[24, 36], [20, 30], [18, 25]],       // square corners at street-corner radius (metres)
        SWEEP_R: [[45, 70], [36, 55], [32, 48]],        // a highway-ramp sweeper instead, SWEEP_CHANCE of the time
        BLOCK: [[13, 34], [6, 16], [5, 12]],            // the straight block after each corner
        CHICANE_R: [[22, 30], [18, 24], [16, 21]], CHICANE_GAP: [[6, 10], [4, 8], [4, 6]], CHICANE_TURN: 0.5,
        SWEEP_CHANCE: 0.2, DIAG_CHANCE: 0.18, CHICANE_CHANCE: 0.14,
      },
      // A venue track keeps its layout, so it is made harder with speed instead: the car's top speed is
      // multiplied by TRACK_SPEED for that track, and grows TRACK_SPEED_PER_KM a kilometre up to HARD_KM.
      TRACK_SPEED: { lot: 1, docks: 1, airfield: 1.15, pro: 0.96, stadium: 1.03, neon: 0.88, carrier: 1.11 }, TRACK_SPEED_PER_KM: 0.14,
      // Part stages past HANDLING_STAGES change the car's handling here by only HANDLING_EXTRA of a stage each,
      // so the latest stages keep cars drivable (they still add their full style at the venue and score bonus).
      HANDLING_STAGES: 5, HANDLING_EXTRA: 0.4,
      MAX_HITS: 1,                            // barrier touches that end the run
      // Steering by finger: a slide of STEER_DRAG x the screen width (up to 520 px) gives full lock, divided by the
      // player's sensitivity setting; the wheel follows the finger at STEER_RESPONSE (higher is quicker).
      STEER_DRAG: 0.245, STEER_RESPONSE: 8, STEER_SENS: [0.6, 1.5],   // sensitivity setting: lowest, highest (1 is the default)
      COUNTDOWN: 2.4, START_SPEED: 6,         // the run starts from a slow roll, so the car pulls away down the start straight
      // Speed. The engine pushes the car all the time: PUSH m/s2 from low speed, fading out as the car nears its
      // TOP_SPEED (x (1 - (speed / top) ^ PUSH_FADE)). Sliding tyres scrub speed off, and much more so at speed:
      // SCRUB x sin(drift angle) x speed x (speed / SCRUB_REF) ^ SCRUB_POW, so angle is the brake and a fast car
      // thrown sideways sheds its extra speed quickly. A sliding car also spins some of its push away
      // (wheelspin x sin(angle); the wheelspin is SPIN, plus SPIN_PER_POWER for each Engine and Turbo stage, less
      // SPIN_PER_TIRES for each Tires stage, up to SPIN_MAX): power needs tyres to hold its speed sideways. So a car
      // builds speed on the straights and loses it in the drift, and a stronger car holds more speed sideways.
      TOP_SPEED: 29.5, PUSH: 5.9, PUSH_FADE: 3, SCRUB: 0.33, SCRUB_REF: 17, SCRUB_POW: 2, SPIN: 0.4, SPIN_PER_POWER: 0.03, SPIN_MAX: 0.9,
      // What each part stage adds, as a share of the stock value. Engine and Turbo are power, Tires and Suspension
      // are control; all PART_MAX stages count. (The Angle kit is LOCK_PER_ANGLE and SLIP_PER_ANGLE below.)
      ENGINE: { push: 0.09, top: 0.008 }, TURBO: { push: 0.035, top: 0.022 },
      GRIP: 2.3, GRIP_PER_TIRES: 0.055,       // how fast the car's direction of travel catches up with its nose (the car runs wide less)
      SPIN_PER_TIRES: 0.07,                   // each Tires stage takes this off the wheelspin: more of the push reaches the road in a slide
      RESPONSE_PER_SUSP: 0.085,               // how fast the front wheels follow the finger (STEER_RESPONSE): quicker changes of direction
      // A car model (MODELS[].drive): `power` counts as that many extra Engine stages, and as MODEL_TIRES and
      // MODEL_SUSP times as many Tires and Suspension stages, so a newer model is quicker and no harder to drive. `agile` is its
      // character, from -1 (steady) to 1 (nimble): nimble cars turn in and answer quicker, steady ones hold their line.
      MODEL_TIRES: 0.3, MODEL_SUSP: 0.8, AGILE_LOCK: 0.03, AGILE_RESPONSE: 0.05, STEADY_GRIP: 0.03,
      LOCK: 0.105, LOCK_PER_ANGLE: 0.005,     // tightest turn at full lock, as 1 / radius in metres: the nose turns faster the faster the car goes, so quick cars can still make the bends
      MAX_SLIP: 0.72, SLIP_PER_ANGLE: 0.1,    // biggest drift angle; the angle kit adds to it
      // Angle on a built car. A stock car has neither of these; they grow with the Angle kit and with power.
      // gain: the car sits at a bigger angle on the same line. Its drift angle is the gap between the steering
      //   heading and the direction of travel, times up to `gain` (1 + GAIN_PER_ANGLE for each Angle kit stage and
      //   GAIN_PER_POWER for each Engine and Turbo stage), in full once that gap is well past ANGLE_KNEE. The line,
      //   the speed and the scrub come from the gap itself, so the car is no harder to place.
      // swing: turning the wheel quickly throws the nose round (seconds of extra turning for a full change of
      //   steering), so a hard turn-in swings the tail out and a quick turn back catches it.
      //   The extra angle eases in over ANGLE_EASE seconds, so a quick correction doesn't whip the nose about; a
      //   slide that is held rotates out to its full angle.
      // FEEL is how much of each is used (0 none, 1 all of the numbers here); the testing tools have a slider for
      // each (kept in the save as settings.feel) to find the sweet spot by driving.
      GAIN_PER_ANGLE: 0.2, GAIN_PER_POWER: 0.02, ANGLE_KNEE: 0.15, ANGLE_EASE: 0.35, SWING_PER_ANGLE: 0.003, SWING_PER_POWER: 0.00075,
      FEEL: { angle: 0.4, swing: 0.3 },
      HIT_KEEP: 0.5, HIT_KEEP_PER_SUSP: 0.06, // share of speed kept after touching a barrier
      BOUNCE: 0.35,
      DRIFT_MIN: 0.17, MIN_SPEED: 7,          // a slide counts as a drift past this angle and speed
      SCORE_RATE: 12,                         // points = speed x angle x this x multiplier, per second
      COMBO_TIME: 3,                          // the multiplier gains 1 for every COMBO_TIME seconds of unbroken drifting
      COMBO_MAX: 5, COMBO_MAX_PER_KM: 1,      // its cap, and how much the cap rises each kilometre
      COMBO_GRACE: 0.8,                       // seconds straight before the multiplier resets
      BONUS_PER_STANCE: 0.06, BONUS_PER_TIRES: 0.04, SKILL_DIV: 400, FLAIR_DIV: 600,
      // Pay: the points scored in each kilometre pay at that kilometre's rate. At pay x1, POINTS_PER_SECOND
      // points pay one second of the team's income. The rate rises every kilometre and holds from the last entry
      // on, so the money is still further down the road. Set with the test drivers (tests/game.test.js, "drift
      // pay keeps the intended pace"): an average driver in each venue's own car earns about that venue's `drift`
      // times its income while driving. (Before the driving rework the rates ran x1 to x31 at 330 points a
      // second; built cars now get further and score several times as much, so the rates are gentler.)
      POINTS_PER_SECOND: 140,
      PAY_PER_KM: [1, 1.2, 1.4, 1.6, 1.8, 2, 2.25, 2.5, 2.75, 3],
      XP_MULT: 2,                             // the driver's seat time counts double
    },

    /* Drift mode, Street: roads to drift down. One for now; more maps go here. */
    /* Street maps: endless roads for Street drifting, all with the same rules. `road` is how the road is laid out
       (tougecore.js newRoad). `unlock` (left out: open from the start) is for locking a map later. */
    STREET_MAPS: [
      { id: 'pass', name: 'Mountain Pass', road: 'pass', blurb: 'An endless mountain road at dusk. It gets tighter and faster the further you go.' },
      { id: 'downtown', name: 'Neon City Downtown', road: 'city', blurb: 'Endless city streets at night: square corners, diagonal avenues, chicanes and highway ramps under the neon. It gets tighter and faster the further you go.' },
    ],
    TRACK_SCALE: 5.5,   // Drift mode, Track: a venue's drift line is this many times bigger when you drive it

    /* Street cred: a rank earned only by Street Drifting. It never goes down and is never spent. */
    CRED_PER_100M: 1, CRED_PER_1000_POINTS: 0.25, CRED_NEW_BEST: 10,   // points count for less since built cars score several times as much (1 cred per 4,000 points)
      // a new best score and a new best distance each pay CRED_NEW_BEST
    RANKS: [
      { name: 'Unknown', cred: 0 }, { name: 'Newcomer', cred: 40 }, { name: 'Local', cred: 100 }, { name: 'Regular', cred: 200 },
      { name: 'Known', cred: 350 }, { name: 'Respected', cred: 550 }, { name: 'Notorious', cred: 800 }, { name: 'Street Hero', cred: 1100 },
      { name: 'Mountain Ace', cred: 1500 }, { name: 'Street King', cred: 2000 }, { name: 'Legend', cred: 2700 }, { name: 'Myth', cred: 3600 },
      // late ranks: from about the end of the Pro Circuit to late on the Aircraft Carrier
      { name: 'Icon', cred: 5500 }, { name: 'Phenom', cred: 8500 }, { name: 'Titan', cred: 12000 }, { name: 'Immortal', cred: 16500 },
      { name: 'Untouchable', cred: 22000 }, { name: 'Hall of Famer', cred: 29000 }, { name: 'Living Legend', cred: 37000 }, { name: 'The GOAT', cred: 46000 },
    ],

    /* Tap bubbles: they float up over the venue while you are watching it and vanish if ignored.
         cash   pays this many seconds of the team's long-run income at once
         crowd  multiplies how much style the crowd can cheer, for `time` seconds
         boost  multiplies the venue's cash, for `time` seconds
         train  the cars bunch up into a tandem train while it lasts */
    BUBBLE_GAP: [30, 60],     // seconds of watching between bubbles
    BUBBLE_LIFE: 10,          // seconds before an ignored bubble goes
    BUBBLES: [
      { id: 'perfect', name: 'Perfect drift', weight: 62, cash: 20 },
      { id: 'wave', name: 'Crowd wave', weight: 30, crowd: 2, boost: 1.25, time: 30 },
      { id: 'meet', name: 'Tandem', weight: 8, crowd: 2, boost: 2, time: 60, train: true },
    ],

    OFFLINE_MIN: 30,          // seconds away before away-earnings are paid
    OFFLINE_CAP: 4 * 3600,
  };
  /* Copy each cosmetic tier's style, cost and rank onto its items. */
  [['paint', 'PAINTS'], ['rims', 'RIMS'], ['kit', 'KITS'], ['glow', 'GLOWS']].forEach(([kind, key]) => {
    const tiers = DT.data.COSMETIC_TIERS[kind];
    DT.data[key].forEach((c) => {
      if (!c.tier) { c.style = 0; return; }
      const t = tiers.find((x) => x.id === c.tier);
      if (!t) throw new Error('No ' + kind + ' tier ' + c.tier);
      c.style = t.style; c.cost = t.cost; c.rank = t.rank;
    });
  });
  DT.data.VENUE_MAX = {};   // the top level of each venue upgrade line, by id
  DT.data.VENUE.forEach((v) => (DT.data.VENUE_MAX[v.id] = v.max));
})(typeof window !== 'undefined' ? window : globalThis);
