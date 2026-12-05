# Drift Tycoon (prototype)

An idle tycoon about a drift team, played in portrait on a phone. It is a separate project from BanditBaller and
only shares this repository for now; the folder can be moved out as it is.

You watch your cars drift a parking-lot course from a fixed, tilted 3D view. Style points from the cars turn into
cash, and cash buys parts, drivers, mechanics and venue upgrades, all of which show up in the view.

## Play

- Open `index.html` in a browser (it needs internet once, for Three.js and the fonts), or
- `node tools/build.js` writes `dist/drift-tycoon.html`, one file with the game's own code inlined.

Progress saves in the browser (`localStorage`). The menu button (top right) has "Reset all progress", the Drift
steering setting, and testing tools (hidden by default; "Show testing tools" in the menu turns them on): add $500T, max street cred, max the current
venue, fill all pits with the best car and a driver each, unlock all venues, a free Legendary tryout, skip an hour
of away earnings, start a Drift run at 5 km, and put every part on your cars at its top stage or back to stock
(to compare a stock and a built car in Drift mode).

## What is built (first slice)

- **Cars:** eight fictional models (Kumo 180 → Kaiju X). Each pit's car has six parts: engine, turbo, tires,
  suspension, stance, angle kit. A part has big stages (Stock → Street → Sport → Race → Pro → Works →
  Prototype → Unlimited → Legend; one more goes on sale at each venue). Each stage has its own price (`PART_STAGE_COST`): the Parking Lot's are 1× and 50× the
  part's base cost, and every later stage is priced for its venue so that a full team's new stage takes about the first
  half of the time there (pacing sim: half the new parts by about 12–36% of a venue's time, the last at about 40–53%;
  it used to be all of them within 8–35%). This made the whole game about 9% longer (29–30½ hours). Upgrades are
  occasional and each one shows: stance lowers the car, the angle
  kit widens its drift angle, tires add smoke, engine and turbo add wings, an intercooler and exhaust flames.
  Trading a team car up to the next model keeps its parts and driver (your own cars are bought new instead; see
  **You**). **Each team car of a model costs more than the last:** the price is the model's list price ×
  `CAR_PRICE_GROWTH` (1.3) for every team car already at that model or a better one, for trade-ups and new cars alike (the sixth car of a model costs about 3.7× list). This made the
  whole game about 10% slower together with pit stops (pacing sim: about 27–28 hours, from 24–26). In Drift mode every stage of Engine, Turbo, Tires
  and Suspension counts in full (see "How the car drives" below); only the Angle kit's stages past Works count for
  0.4 of a stage each (`HANDLING_EXTRA`).
- **You:** pit 1's car is always yours and you drive it, shown as "You" (a stand-in until players choose usernames).
  You start at 19 skill / 19 control / 19 flair (`YOU_STATS`, the middle of the Common range) with no trait, and
  your level is your street cred rank + 1 (1 to 20), each level adding 8% of those stats like a team driver's
  level: about 48 each at the top rank. A new game starts with your Kumo and no team drivers (there is no Rookie).
  - **Your cars:** every car you buy is yours to keep, one of each model, in order (the next model up once it is on
    sale), at the model's list price (`myCarCost`): they don't count toward the team's rising car prices. A new car
    of yours starts on stock parts and free looks and waits in your garage (`state.garage`). Pit 1's Garage page has
    a "Your cars" strip to look at any of them, with parts and looks to buy for each and a "Race it" button that puts
    it in pit 1 (the car there goes back to your garage, with everything it had). The "Next car" row says what the new
    model would score at equal parts ("+300% style at equal parts · starts stock") and has Preview and Buy. Your cars
    are never traded up; team cars still trade up and keep their parts.
  - **Your best car races:** pit 1 races whichever of your cars has the most style/s (model, parts and looks; you
    drive them all, so the driver doesn't change the order). `autoRaceBest` checks after buying one of your cars, a
    part or a looks tier, and when a save loads; on a tie the car racing stays. A swap happens at once, also while
    the car is crashed or pitting, with the message "Your Hachi Coupe now has the most style. It's racing." A new car
    says "It races once it has the most style."
  - **Racing a weaker car by hand:** "Race it" on a car with less style than your best asks first ("The Kumo 180
    makes 245 style/s, less than your Hachi Coupe's 251. About $X/s less income. Race it anyway?", Race it / Cancel).
    Confirming turns the automatic pick off (`state.myHand`, saved): purchases never swap cars while it is off, the
    best car's page shows a green "Most style · race it" line, and a new car says "Race it from its page." It turns
    back on when you race your best car again, or when the car you picked becomes your best. The pacing sim now lets
    the automatic pick race the next car (it used to race it by hand) and the pace is unchanged (24 h 10 min).
  - Only your cars can be driven in Drift mode; you don't gain seat time, you gain street cred. You aren't on the
    roster (it is one driver per team pit plus a reserve), can't be moved or let go, and nobody else drives your car.
  - Pacing sim: the player buys their next car together with parts to match their current car's stages when that
    pays back fastest, then races it. The whole game takes about 23 h 38 min (23 h 36 min to 23 h 40 min over three
    seeds), from about 23 h before: about 3% longer. (With the Amateur kits since: about 23 h 51 min.) The longest wait with something left to buy is 27 minutes.
  - Saves from before: pit 1's car becomes yours with its parts and looks; its driver keeps their level and takes
    an empty team car, or waits on the bench.
- **Drivers:** a small team, one driver per team pit plus one reserve. Each has a rarity (Common, Rare, Epic,
  Legendary), three stats and sometimes a trait (Showboat, Safe Hands, Tandem Ace, …). Skill and flair raise
  style; control lowers the crash rate.
  - **Seat time:** drivers level up while their car drifts, and each level grows their stats. Rarity sets how far
    they can go (level 10, 15, 20 or 25).
  - **Tryouts:** hiring is a tryout day: pay, three prospects show up, sign one or send them home. There is a
    three-minute wait between tryouts (none while a car has nobody to drive it).
  - **Mentoring:** with a full team, a signing replaces a driver. They retire and pass half their experience to
    the newcomer, who takes their seat.
  - **Letting a driver go:** the × on a driver's tile in the Team tab, then one confirmation. The driver leaves for
    good and passes no experience on. If they had a seat, the best reserve driver takes it, otherwise the car stands
    empty. The last driver can't be let go, so the team is never empty.
  - **Empty cars:** a car with nobody to drive it earns nothing. A "Needs a driver" bubble floats over it in its
    pit until the seat is filled (also after letting its driver go), the Team tab shows a red dot, and the car's
    Garage status reads "Needs a driver". Tapping the bubble opens the Team tab and makes the tryout's button pulse.
  - **Pits on the map:** only the pits the team has opened are drawn (a new game shows just pit 1); opening one makes
    its garage pop up out of the ground. An opened pit with no car has a "Needs a car" bubble over it, and the
    Garage button a red dot; tapping the bubble opens the Garage on that empty pit, where the cars are on sale.
    Once its car has a driver, a pit with no mechanic of its own gets a "Needs a mechanic" bubble (a wrench) over
    its garage and the Team button a red dot; tapping it opens the Team tab at the Mechanics card with the Hire
    button pulsing. It shows even before the team can afford the hire. So a pit goes: needs a car, a driver, a
    mechanic.
  - **Rarity at a glance:** wherever a driver is picked or named in a list, a small square in the rarity colour and
    the driver's level sit beside the name: the driver picker, the car picker (its title and each "Swaps with"
    line), each car in the Garage, and Drift mode's car picker.
- **Crashes and mechanics:** a drifting car can spin out. A mechanic runs to it, repairs it and it rejoins
  when the track around it is clear.
  - **One mechanic per pit:** pit 1 comes with one, and each pit opened lets the team hire one more (up to 6), for
    20% of that pit's price (`MECH_HIRE_SHARE`): $240, $16K, $4M, $400M and $40B for mechanics 2 to 6, at the
    venues where their pits open. Each mechanic waits by their own pit's garage and works that pit first. A pit
    without a mechanic of its own waits for a free one, and its repairs and pit stops take twice as long
    (`UNSTAFFED_SLOW`); the long-run income counts that, so a hire's "+$X/s" shows its worth. The Team tab reads
    "Crew: 2 of 3 pits staffed".
  - **Crew training:** 14 levels, two going on sale at each venue (the best one owned), each priced for its venue
    (`MECH_TRAIN` × the venue's scale × 10, then × 60): $10K and $60K at the Parking Lot up to $6.25Qa and $37.5Qa on
    the Aircraft Carrier. Each level takes 13% off repairs (`REPAIR_STEP` 0.87), from 14 s to the 2 s floor at the
    last level, and pit stops shorten along the way. Before this there were 5 mechanics and 6 training levels, all
    cheap enough to finish at the first venue. Old saves keep their mechanics, and their training level is
    converted to the new level with the same repairs or better.
  - Pacing sim: the player hires and trains when it pays back fastest; the whole game went from about 23 h 51 min
    to 24 h 19 min (24 h 10 min to 24 h 35 min over three seeds). Hires come at the Parking Lot, the Docks, the
    Airfield and the Pro Circuit, and training runs through every venue.
- **Pit stops:** every car drives into its own pit now and then (each car rolls its own times: every 2–3 minutes
  of drifting, `PIT_EVERY`), a mechanic walks over and works on it for 10–20 seconds (`PIT_TIME`), sliding down to
  5–15 seconds as the mechanics are trained to the top (`PIT_TIME_TRAINED`). If its mechanic is busy the car
  waits in its pit. Then it waits for a gap and rejoins, as after a crash. A car in the pit earns nothing, and the
  away and Street payouts count that too (`carUptime` includes the pit share). A crash repair also resets the
  car's pit timer. They are part of the scene only: no bonus afterwards.
- **Venue footprints:** every venue is twice its original size (about 68 × 144 m; `FOOTPRINT` in `world.js`). The lot,
  the track's points and every placement along the lot are spread out while the pieces keep their size, so there is
  room, not bigger things. Every venue has:
  - a pit lane with a garage per pit (shutters down until a pit is opened), dressed for the venue: container
    colours at the Docks, hangars at the Airfield, white and blue pit boxes at the Pro Circuit, the Stadium's blue,
    neon roofs in Neon City and hangar grey on the Carrier. A car due a pit stop turns into the lane as it passes
    the entry, drives down to its garage, and afterwards on to the lane's far end, where it waits for a gap;
  - cars 40% faster than on the original lot (`BIG_SPEED`), so a lap doesn't take twice as long;
  - one extra touch: a car park at the Parking Lot, a truck park at the Docks, light aircraft along the Airfield's
    apron, a paddock with team trucks at the Pro Circuit, a car and coach park outside the Stadium, parked cars and
    traffic in Neon City, and parked jets with deck crew by the Carrier's island.
  The default view frames the track's middle with the pits (cars about three-quarters of their old size on screen);
  pinch out to see the whole venue. Drift mode's tracks are unchanged (the layouts in `tracks.js` are the same; only
  the venue view scales them).
- **Garage view** (`src/garage.js`): the Garage tab shows one pit's garage in 3D in the top part of the screen, in
  the venue's garage colours with its "PIT N" sign, with a copy of that pit's car and its driver standing beside it in
  their helmet colour. The floor is dark shop concrete, tinted a little with the venue's colour, so a car's underglow
  shows on it (it adds its colour to the floor, so a light floor hid it), and the lights are kept a little under full
  brightness so light walls keep their colour. The real car keeps drifting and earning; the venue keeps running but isn't drawn meanwhile.
  Drag on the view to turn round the car (with a little tilt), pinch or the wheel to zoom; after a few idle seconds
  it turns slowly by itself; Re-centre resets it. Whatever wall is between the camera and the car is hidden, with
  everything standing along it. The panel below shows just that pit: swipe on it, or tap the arrows or the pit dots,
  to switch. It opens on pit 1; after the last car comes the next pit, empty (buy a car) or locked (shutter down,
  "Open pit"). Parts, looks, trade-ups and driver changes show on the car as they happen.
  - **Customise** opens inside the panel, so the car stays in view. Tapping a look the car owns fits it at once;
    tapping any other look shows it on the car first: a "Preview · not bought" tag over the view, a dashed outline
    on the tile, and a bar at the top of the panel with its Buy button (or the rank that puts it on sale) and a ×.
    The trade-up row has a Preview button too: the next model on free looks. The row and the preview bar show the
    style the trade gives this car at once ("+190% style for this car"), never what it leaves behind.
    A preview is never saved; switching pits, going back, closing the Garage or buying clears it.
- **Venue camera:** pinch (or the mouse wheel) to zoom, drag to scroll, also while a panel is open. The angle stays
  the same and the view stays inside the venue. It stays where you leave it until you press **Re-centre** (above the
  tabs, or in the top-right corner of the strip above an open panel). Each panel opens on its own default view and
  closing it goes back to the normal one; the game always opens on the normal view.
  - **The Venue menu** frames the track close up (about twice as close as the full view), so the upgrades show.
- **Upgrade cards say what a purchase does and what it earns now.** Upgrades raise one of three things, always in the
  same colour: **style** (orange; what the cars make: parts, Track prep, Surface, drivers, looks), **crowd** (blue; how
  much style can be cheered: Grandstands, Lighting) and **cash** (green; what each cheered point pays: Sponsors, Fan
  zone). The number goes in the same colour as its word ("+25% style" all orange), on the cards, the Customise
  screen, driver traits, the venue cards and each car's style/s. Each card's line reads, for example, "Stock → Street: +25% style · +$12/s", "Crowd 84.9 → 120 style/s ·
  +$35/s" or "+9% cash · +$8/s". The "+$/s" is the change in the long-run income (`G.gain`: the purchase made on a copy
  of the team, allowing for crashes and pit stops), refreshed every two seconds while a panel is open. A style upgrade
  reads "crowd full" when the crowd can't cheer any more. Trade-ups and new cars show it too ("needs a driver" if nobody
  can drive the car), as do mechanic hires, mechanic training and the cosmetic tiers. Media keeps its bubble line. The top meter fills orange (style) inside a
  blue ring (the crowd's limit) and reads "1.75K style/s · crowd cheers up to 2.43K", or "Crowd full · Build
  Grandstands and Lighting". Venue upgrade descriptions only say what gets built ("Seats for more fans.").
- **Three limits to upgrade:** pits (how many cars run), the cars themselves (style a second), and the crowd
  (how much style it can cheer for, which caps income). The venue's upgrade lines raise the crowd, cash and style.
- **Venue upgrades** (Venue tab): seven lines, 50 levels at every venue, and every level shows on the venue.

  The Venue tab opens with the venue (its blurb and the crowd's limit), then **Pits** (open the next one), then the
  upgrade progress ("Upgrades 5 / 50 · Max them all to unlock the Airfield"). The seven lines come in four groups,
  each with a one-line subtitle: **Crowd** (Grandstands, Lighting: how much style the crowd can cheer), **Style**
  (Track prep, Track surface: more style from every car), **Cash** (Sponsors, Fan zone: more cash from the same
  style) and **Bubbles** (Media: more tap bubbles, paying more).

  | Line | Levels | Does | You see |
  |---|---|---|---|
  | Grandstands | 10 | crowd x1.41 a level | a stand module each level, then roofs on half, then all |
  | Sponsors | 10 | cash x1.09 a level | far-fence banners, the start arch, near-fence banners, flags, a turning sponsor pylon, the blimp, a hot-air balloon |
  | Track prep | 10 | style x1.054 a level | tire walls, light towers, kerbs, the BIG ANGLE board, more towers, barriers, marshal posts, catch fencing, apex flags, a race control tower |
  | Lighting | 5 | crowd x1.5 a level | lamp posts, string lights over the pit lane, floodlight towers, glowing kerbs, a sweeping light show |
  | Track surface | 5 | style x1.08 a level | fresh tarmac, painted run-off, drift-line markings, logos painted on the track, glowing clipping points |
  | Fan zone | 5 | cash x1.1 a level | food stalls, merch tents, a big LIVE screen, a stage, fireworks |
  | Media | 5 | tap bubbles come 8% sooner and pay 16% more a level | a camera tower, a second one and a cameraman, the commentary box, a drone over the leading car, a TV helicopter |

  A fully built venue earns what it did with the old three lines (crowd x243, cash x3.8, style x2.5). Prices are
  set so purchases spread through a venue's life: in the simulator about half are bought by a quarter to a half
  of the time there, and the last at 60 to 85%. **The next venue goes on sale only once every line at the best
  venue owned is at its top level** (the Venue tab shows how far along it is). Saves from before keep their
  levels, so a venue that was maxed is now part built.

  **Unique top pieces:** at every venue three lines have a top level of their own instead of the shared one
  (Grandstands keep their roofs and add it):

  | Venue | Unique top pieces |
  |---|---|
  | Parking Lot | waving tube men (Sponsors), a ferris wheel by the road (Fan zone), a TV news van with a turning dish (Media) |
  | Docks | a giant crane swinging a sponsor banner (Sponsors), a container-stack grandstand full of fans (Grandstands), searchlights sweeping from the quayside (Lighting) |
  | Airfield | a plane towing a sponsor banner (Sponsors), a stunt biplane looping and trailing smoke (Media), chasing runway approach lights (Lighting) |
  | Pro Circuit | a sponsor bridge across the track (Sponsors), the winners' podium spraying champagne (Track prep), a cable cam following the leading car (Media) |
  | Stadium | a giant fans' flag across the far stands (Grandstands), strobes flashing along the stands (Lighting), confetti cannons (Fan zone) |
  | Neon City | rooftop lasers (Lighting), a turning hologram billboard (Sponsors), a news helicopter whose spotlight follows the leader (Media) |
  | Aircraft Carrier | a jet formation flying over (Media), landing lights chasing down the angled deck (Lighting), signal flags strung from the island (Fan zone) |
- **Away earnings:** up to four hours at the team's long-run rate, crashes included.
- **Drift mode** (the Drift button; the code calls it "touge"): the main way to earn. Drive any of your own cars
  (the one racing in pit 1 keeps earning at the venue meanwhile); the menu lists only yours, and you drive.
  The car drives itself; you slide one finger left and right to steer (arrow keys or A / D on a keyboard). The
  car's direction of travel lags behind its nose, so it slides through every bend.
  - **The car picker:** each of your cars shows where it is (racing in pit 1 or in your garage), its furthest run
    on the chosen map (`car.best`, per map; display only, no street cred), a **Power** bar and a **Control** bar
    (`bars` in `tougecore.js`: 0 is a stock Kumo 180, 1 the best of a fully built car) and its score bonus.
  - **How the car drives** (`step` and `carSetup` in `tougecore.js`, numbers in `TOUGE` in `src/data.js`). The
    controls never change; the car does.
    - **Speed:** the engine pushes all the time, hard from low speed and fading out near top speed
      (`PUSH`, `TOP_SPEED`, `PUSH_FADE`). Sliding tyres scrub speed off, much more so at speed (`SCRUB`,
      `SCRUB_POW`), so the car builds speed on a straight and loses it in the drift, and angle is the brake. A
      sliding car also spins some of its push away (`SPIN`). A run starts from a slow roll (`START_SPEED`), so the
      car pulls away down the start straight. A stock Kumo 180 does 106 km/h flat out and settles at about 64 km/h
      in a deep drift; fully built it is 132 and 81, with twice the push.
    - **Parts:** Engine is mostly acceleration, Turbo mostly top speed (`ENGINE`, `TURBO`; every stage counts).
      Power alone spins more of itself away sideways (`SPIN_PER_POWER`); **Tires** put it down (`SPIN_PER_TIRES`)
      and make the car follow its nose sooner, so it runs wide less (`GRIP_PER_TIRES`). **Suspension** makes the
      front wheels answer the finger quicker (`RESPONSE_PER_SUSP`), for fast changes of direction. The **Angle
      kit** adds steering lock and a bigger top angle, as before. Stance and Tires add to the score, as before.
    - **Models** (`MODELS[].drive`): `power` counts as extra Engine stages (a stock Kaiju X pulls like a Kumo 180
      with Engine 4) and brings a little grip and response with it, so a newer model is quicker and no harder.
      `agile` is a mild character: small cars (Hachi, Rotor) turn in and answer a little quicker, long or heavy
      ones (Kaze, Shogun, Kaiju) hold their line a little better.
    - **Upgrades make runs easier.** A faster car is harder to keep on the road, so control has to outrun power.
      Measured with three test drivers (`human`, a slower `human` with `LATE`, and `drifter`; `human` aims like a
      careful driver but reacts late and wanders): a stock Kumo gets 5.8 / 3.1 / 2.7 km, half built 13.1 / 4.7 /
      6.1, fully built 13.5 / 4.9 / 5.8 (twice as far on the geometric mean), and a stock Kaiju X 7.4 / 3.6 /
      3.2. On the old model a built car got about 20% less far than a stock one. **Power without control is
      harder:** Engine and Turbo at stage 4 with everything else stock gets about half as far as stock.
    - **Angle on a built car** (`gain` and `swing` in `carSetup`; a stock car has neither, they grow with the Angle
      kit and with power). With grip from the Tires, a maxed car held no more angle through a bend than a stock one
      (about 16°) while its top angle had nearly doubled (41° to 77°), so it felt flat.
      - **Gain:** the car sits at a bigger angle on the same line. `run.h` is where the steering points the car and
        `run.lag` the gap to the direction of travel; the line, the speed and the scrub come from that gap, as
        before. The drift angle (`run.slip`, and the nose, `run.nose`) is the gap plus an extra (`run.extra`) of up
        to `gain - 1` times the gap, in full once the car is properly sliding (`ANGLE_KNEE`). The extra eases in
        over `ANGLE_EASE` (0.35 s), so a quick correction doesn't whip the nose about and a held slide rotates out
        to its full angle. The score, the angle readout, the smoke and the picture all use the real angle.
        (Tried first and dropped: making the car follow its nose more slowly the further sideways it is. That
        gave only a few degrees and a fully built car got a tenth as far.)
      - **Swing:** turning the wheel quickly throws the nose round a little further (`SWING_PER_ANGLE`,
        `SWING_PER_POWER`), so a hard turn-in swings the tail out and a quick turn back catches it.
      - **How much of each** is `TOUGE.FEEL` (40% of the gain and 30% of the swing, chosen by driving). At 100% of both, with no
        easing, built cars felt too loose and twitchy; at 0% a maxed car felt flat. The testing tools have an
        **Angle** and a **Tail swing** slider (kept in the save as `settings.feel`, applied from the next run) to
        find the sweet spot by driving. Test drivers in a fully built Kumo, average angle and the big moments:
        14–18° and 26–35° at 0%; about 19–26° and 36–49° now; 29–40° and 55–77° at 100%. They get about 1.75 times
        as far as in a stock car now (2.0 at 100%, from the swing).
      - More angle is more points: the drifter test driver scores about 1,700 points a second in a fully built
        car, against 1,040 at 0% and 190 in a stock car. The pay table allows for it (see Payout).
    - **Feel:** the body squats under power and dips as a slide scrubs speed off, and the camera falls back and
      widens a little under power and at speed (`pull`, `camBack`, `camFov` in `touge.js`).
  The menu has two kinds of map:
  - **Street:** street maps (`STREET_MAPS` in `src/data.js`), endless roads generated as you go, both open from the
    start (a map's `unlock`, `{ rank }` or `{ place }`, can lock it later; the menu then shows what opens it):
    - **Mountain Pass:** a winding mountain road at dusk, always heading downhill.
    - **Neon City Downtown:** flat city streets at night (`TOUGE.CITY`, `planCity` in `tougecore.js`). The road only
      ever heads straight on or 45° or 90° either side, and swaps sides only through a block heading straight on, so
      it never crosses itself. Features over 20 km: about half square street corners, the rest 45° turns onto and off
      diagonal avenues, highway-ramp sweepers (a 90° turn at 32–70 m radius) and quick left-right chicanes, each
      followed by a block. Corners tighten and blocks shorten to 6 km and again to 10 km, like the pass. It is
      tuned to be about as hard: the drifter test driver averages 5.2 km here against 5.5 km on the pass (over
      stock, half-built and fully built cars), and a careful driver gets past 6 km on every road. Its points a second run about 75–85% of the pass's (more
      straight between corners). The look comes from the Neon City venue: towers with lit windows and neon along
      both pavements, a skyline ring, a kerb and pavement each side, concrete barriers with neon reflectors (they
      work like the guard rail), lane markings with a double yellow line, crosswalks and traffic lights at the
      corners, street lamps on both pavements, and at each square corner the cross street carrying on beyond it,
      closed off with striped police barriers and cones.
  - **Track:** the drift track of any venue you own, at full size (`TRACK_SCALE`, 5.5 times the venue view), flat
    and in daylight, with the venue's own scenery. It is lapped for ever; laps are counted at the start line.
    Laps are 1.07 km (Parking Lot), 1.22 km (Docks), 0.85 km (Airfield), 0.94 km (Pro Circuit), 1.12 km
    (Stadium), 0.96 km (Neon City, at night with headlights) and 0.83 km (Aircraft Carrier).
  Scoring, payout, street cred and the rules below are the same on both. Best score and distance are kept per map.
  - **Score:** speed x drift angle x a multiplier that builds while the drift is unbroken and resets after a
    straight or a barrier touch. The multiplier's cap starts at x5 and rises by 1 every kilometre.
  - **The road:** a street is different every run. Bends tighten and straights shorten over the first six
    kilometres, and again to 10 km, where the shape holds. The early straights are long enough to feel the car
    pull (13–46 m at the start; they were 10–35). **The pace** rises all the way: the car's push and top speed
    grow 10% a kilometre to 10 km (twice as quick there; `SPEED_PER_KM`) and 3% a kilometre after that for good
    (`SPEED_PER_KM_LATE`), so every run ends. It was 5% a kilometre to 10 km; the new model made runs so much
    longer that the pace had to rise faster to keep a stock car's run about as long as before (the three test
    drivers got 5.3 / 3.3 / 2.1 km in a stock car on the old model). A track keeps its layout, so it is made
    harder with pace alone: 14% a kilometre up to 10 km, and the Airfield track starts 15% faster (`TRACK_SPEED`).
  - **The end:** touching a barrier ends the run (`MAX_HITS` in `src/data.js`, now 1). "End run" banks it early. Either way you keep the score.
  - **Payout: the money is further down the road.** Points pay in seconds of the team's income, and each
    kilometre's points pay at that kilometre's rate (`PAY_PER_KM`): x1 in the first kilometre, then x1.2, x1.4,
    x1.6, x1.8, x2, x2.25, x2.5, x2.75, and x3 from the tenth kilometre on (at x1, 140 points pay one second;
    `POINTS_PER_SECOND`). The run's cash and the current rate show under "End run", and each kilometre marker
    announces the new rate. Runs are always in your own cars, so they earn street cred (your driver level) rather
    than seat time.
    - **Why the rates are gentle.** Before the driving rework they ran x1 to x31 at 330 points a second. Built cars
      now get further and score several times as much (more speed, more angle, longer combos), so that table paid
      an average test driver 19 times the venue's income at the Parking Lot and 56 times at the Aircraft Carrier,
      against the 2.5 and 15.2 the venues are priced for. Later kilometres are still worth much more: the rate
      rises, and so do the points (the multiplier cap rises every kilometre).
    - **The pace each venue is priced for** is `drift` on the venue (`VENUES` in `src/data.js`): 2.5 times its
      income while drifting at the Parking Lot, then 5.1, 7.5, 10.1, 12.1, 13.8 and 15.2 at the Aircraft Carrier.
      The pacing sim plays at exactly these. The test "drift pay keeps the intended pace" drives the average
      test driver (`drifter`) in each venue's finished car (its newest model, every part at the venue's cap) and
      checks the pay: x5.6, x7.5, x8.6, x10.4, x12.2, x13.7 and x14.4, at 4–5 km a run. A stock Kumo's first runs
      pay x1.4 at 2.6 km (they paid about x2.7 before), so the Parking Lot averages out near its x2.5. A good
      test driver earns about three times these, a slow-reacting one about half.
    - **The run to aim for** (`bar`, shown in the Drift menu) is about what that driver does: 3.5 km at the
      Parking Lot, 4, 4.5, then 5 km from the Pro Circuit on. It no longer climbs to 8 km: upgrades now carry a
      driver of the same skill further, and the rising pace holds runs to about that length.
    - **Street cred from points** is 1 for every 4,000 points (`CRED_PER_1000_POINTS` 0.25; it was 1 for every
      1,000), because built cars score several times as much. The average test driver earns about 0.25 cred a
      second in a stock car and 0.6 in a finished Aircraft Carrier car; the sim's rank pace assumes 0.2 to 0.8.
  - **Result card:** only what matters: the cash, the distance and the points (with "New best" tags), then the
    street cred earned in large gold figures over the rank bar, which grows from where it was (the part this run
    added glows). Over a rank-up the bar fills, flashes and starts again for the new rank, and a gold "New rank" card
    lists the tiers it put on sale, with a Customise button that leaves Drift mode and opens the first car's looks.
  - **Steering:** a slide of about a quarter of the screen width (`STEER_DRAG`, up to 520 px) gives full lock, and
    the wheel follows the finger in about an eighth of a second (`STEER_RESPONSE`). Menu → Drift steering sets the
    sensitivity from 60% (smoother, longer slides) to 150% (quicker); it is saved and survives a progress reset.
  - **Headlights:** on the street and on night tracks each headlight throws its own beam on the road. Light on
    the ground (beams, underglow) is drawn from vertex colours, not canvas textures: some browsers add noise to
    canvas pixels, which showed as coloured spots in the light.
  - **Your build matters:** engine and turbo raise top speed, the angle kit adds steering lock and drift angle,
    suspension keeps more speed after a touch, stance and tires raise the score, and so do the driver's skill and
    flair. Steering scales with speed, so fast cars can still make the bends.

- **Street cred:** a rank earned only in Drift mode (Street or Track): 1 cred per 100 m, 1 per 4,000 points, and 10 for each
  record a run sets (best score, best distance on that map). Twenty ranks, Unknown to The GOAT: the first twelve
  (to Myth, 3,600 cred) come during the hook venues, and the eight late ones (Icon 5,500 to The GOAT 46,000) run
  from about the end of the Pro Circuit to late on the Aircraft Carrier. It never goes down, is never spent, and
  gives no bonuses; it puts cosmetics on sale.
- **Cosmetics** (Garage → a car → Customise): paint, rims, body kits and underglow, bought with cash at set
  prices that never change. Paid items come in **tiers** (`COSMETIC_TIERS` in `data.js`): every item in a tier
  costs the same, goes on sale at the same street cred rank (a rank puts the whole tier on sale) and gives the same
  style bonus at the venue. In each category a car gets the bonus of the **best tier it owns, whatever it is
  wearing**, so the look is free to choose; the four categories add up. A car with a top-tier item in every
  category has +166% style.

  | Category | Tiers (bonus, rank, price each on a Kumo; × the model's kitScale on other cars) |
  |---|---|
  | Paint | Street +6% (rank 1, $275K): white, black, gunmetal, forest, midnight, burnt orange · Custom +18% (rank 6, $27.5M): purple, teal, gold, magenta, silver, blood red · Show +27% (rank 13, $22B): Matte Black, Pearl Frost, Mirror Chrome · Legend +36% (rank 17, $1.1T): Violet Shift, Gold Chrome, Inferno Shift |
  | Rims | Sport +8% (rank 2, $660K): five-spoke, six-spoke, bronze mesh, deep dish · Pro +20% (rank 7, $66M): gold five-spoke, neon six-spoke · Show +30% (rank 13, $22B): carbon, chrome dish, gold mesh · Legend +38% (rank 17, $1.1T): neon pink twin-five, forged titanium |
  | Body kits | Street +12% (rank 5, $11M): Street, Rally, Track Day, Clean · Amateur +22% (rank 8, $165M): Drift, Twin Turbo, Boosted · Pro +35% (rank 12, $7.7B): Pro, Widebody · Top +70% (rank 17, $1.1T): Time Attack, Kaido Racer |
  | Underglow | Underglow +12% (rank 11, $3B): cyan, pink, violet · Show +22% (rank 16, $44B): gold, rainbow |

  - **Car models.** Every model has a shape in `src/carbody.js`; nothing is built from boxes any more. Its body is lofted from cross-sections along the car, so the bonnet and screens slope, the sides
    tuck in towards the roof, the corners are chamfered, the wheel arches are cut out and the fenders rise over the
    wheels. It is still low poly and flat shaded.
    - **A shape is a few lines along the car** (`SHAPES`): the height of the centre line (bonnet, windscreen, roof,
      rear screen, boot), the shoulder, the waist and the underside, the half width, and where the cab, the screens
      and the doors are. `details()` adds what only that model has. The Kumo 180 is a wedge-nosed fastback coupe with
      a glass hatch, a lamp band across the tail and pop-up headlamps: shut in daylight, raised with lit lenses at a
      night venue and in Drift mode whenever the headlights are on (`setLamps` on the car's mesh).
    - **The other seven** (same lengths and widths as before; original designs):
      - Hachi Coupe: a small upright hatchback with square edges, black bumpers and square lamps.
      - Kaze Tourer: a long four-door saloon with a boot (shut lines round the lid), a chrome grille and wide lamps.
      - Rotor Seven: a long low nose, a small rounded cabin over a long rear screen, slim lamps and a ducktail.
      - Skyward R: a square-shouldered wide coupe with a boot, a low body-coloured wing and four round tail lamps.
      - Shogun GT: a big fastback GT with a long bonnet, a wide chrome grille and a big wing with end plates.
      - Raijin RS: cab-forward and mid-engined, with side intakes, a light bar across each end and a wing on the
        engine cover.
      - Kaiju X: the widest and lowest, mid-engined, with a huge intake, bonnet and side vents, slats on the engine
        cover, four exhausts and a carbon wing.
      - A shape can now set how crisp its roof edge and shoulders are, more than one door (handles on each), and where
        a mid-engined car's engine cover is (turbos and the supercharger go there). Lamps, grilles and bumpers are
        placed on the nose and tail and turned to lie along the surface (`endBox`, `endBand`, `endRound`).
      - Wheel size: 0.40 m (Hachi, Rotor, Kumo), 0.41 m (Kaze, Skyward, Raijin) or 0.42 m (Shogun, Kaiju).
      - Kits on them: the same 12 kits fit every car. The mid-engined Raijin and Kaiju (`mid` in the model data, an
        engine cover in the shape) have their own Twin Turbo and Boosted, showing how the air gets in rather than
        a turbo or a blower: Twin Turbo puts a carbon scoop on top of each rear fender, louvres across the engine
        cover and two big turbo exhaust tips in place of the car's own (no side exits); Boosted a chrome roof
        snorkel, mouth forward, running back over the rear glass to the engine cover, and chrome intake trumpets
        showing through an opening in the cover. The rest of each kit is the same (vented bumper, ducktail and low
        wing; intercooler and lip wing; arches). The shop shows these cars their own kit descriptions
        (`blurbMid`). Their cover vents go when a kit uses the cover. On the Hachi hatchback a wing's blade sits a little further forward over the hatch
        (`wingShift`), so it hangs off the back less. Street-level kits keep a model's stock wing (Skyward,
        Shogun, Raijin, Kaiju); the others replace it.
    - **On every shaped car:** side windows with pillars, door mirrors, door lines and handles, sills, a scuttle, a
      number plate and an exhaust tip.
    - **Wheels** (`carBody.wheel`): a tyre with rounded shoulders and a sidewall, a rim with a lip, a barrel set back
      behind the face with a brake disc in it, then the rim design (spokes, deep dish, steel with holes). The rim
      designs and colours are the ones on sale.
    - **Kits on a shaped car** (`fitKit` in `carbody.js`): every kit part is a shaped piece placed from the body
      itself (its nose, bonnet, roof, tail panel, sides and arches) and sized to the car, so the same kit fits any
      model. All 12 kits are built this way on the Kumo:
      - Fronts: a lip that tucks under the bumper and wraps round the corners, starting just ahead of the front
        wheels. Time Attack has a deep splitter (a carbon blade well ahead of the nose on two struts); Widebody has
        the smaller lip; Kaido a long body-coloured chin angled down and forward out of the bumper.
      - Arch flares follow the wheel arches and the wheels move out with them. Kaido has boxy riveted overfenders in
        five flat pieces; Widebody bolt heads. Boosted's flares are in the body colour (they were red). Skirts run between the arches and reach out to
        the flares on wide kits.
      - Wings stand on the tail panel behind the rear glass, never on the glass. Drift and Twin Turbo wings sit level
        with the roof, Pro and Widebody a little above it, Time Attack slightly above Pro (its wing tops out about 12 cm
        higher, end plates included), Kaido tall. A kit's own spoiler or wing
        replaces the model's stock spoiler (a Street kit keeps a model's stock wing).
      - Turbos and the supercharger are about 20% smaller than before and come up through dark openings that
        follow the bonnet. Scoops rise out of the bonnet or roof with an open mouth; Time Attack's bonnet vents
        have slats.
      - Mud flaps hang behind each wheel inside the arch line; diffuser fins sit under the tail behind the rear
        wheels; canards come off the front corners ahead of the arches; rally spotlights sit on a bar across the
        bumper; the Track Day number roundels lean with the door.
    - **Nothing floats** (a test): with `track`, every piece is kept as a part, and `carBody.problems` checks that
      each part touches the body or a part that does (a corner within 1.2 cm, inside it, or an edge crossing it),
      stays above the ground and keeps clear of the tyres with the fronts straight and steered. It also checks each
      car-and-kit stays in proportion (no more than 0.6 m longer than the body, 1.9 m for Kaido's pipes and chin,
      0.85 m for Time Attack; 0.45 m wider a side; up to 1.1 m above the roof). The check itself is tested with a
      floating part, one in a tyre and one under the ground.
    - **Fewer pieces to draw.** A shaped car is three meshes (paint, everything else coloured per face, and the lamps,
      which glow) plus one mesh per wheel, and cars that look the same share their geometry. A stock Kumo on
      five-spokes went from 44 meshes and about 1,050 triangles to 10 meshes and about 4,200 triangles; with a kit
      it is still 10 meshes (12 with Track Day's number roundels) and 4,000 to 6,300 triangles (Widebody the most).
      Across all eight cars and 12 kits a body is 1,700 to 3,700 triangles before its wheels (a stock Rotor the
      fewest, a Widebody Kaiju the most), so a whole car is about 3,500 to 6,500.
      Frame rate on a phone has not been measured.
    - The old box build is gone from `world.js` (and the cab sizes from the models' data: only `len` and `wid` are
      left). A test checks every model has a shape as long and as wide (at its widest) as its data. Car sizes,
      paints and finishes, underglow, and how cars drive or earn are unchanged.

  - **Body kits by level:** each kit adds its own look to its tier's base: Street kits a front lip and side skirts,
    Amateur kits wide arches too, Pro and Top kits the Pro wide body.
    - Street: **Street** (a lip spoiler), **Rally** (mud flaps, four round spotlights on the bumper, a roof vent),
      **Track Day** (red tow hooks front and rear, bonnet pins, a small ducktail, a racing number roundel on each
      door), **Clean** (a body-coloured splitter and skirts, a ducktail, a sun strip across the windscreen). Street
      kits that bring no wing of their own keep the model's stock wing.
    - Amateur: **Drift** (arches, a front-mount intercooler, a GT wing), **Twin Turbo** (two turbos through the
      bonnet with chrome intake trumpets, a vented bumper, a short ducktail with a small low wing, side-exit
      exhausts), **Boosted** (a big supercharger through the bonnet: a ribbed blower case, its drive pulley and belt
      and a chrome scoop on top; a lip wing, arch flares, the intercooler).
    - When the Amateur tier came in, the kits' ranks and prices moved (Street rank 3 → 5, Pro 10 → 12, the first
      underglow 12 → 11, each repriced along the same rank curve) and the Drift kit moved up to Amateur, so cars
      that owned it got its bonus. The pacing sim went from 23 h 38 min to about 23 h 51 min (23 h 44 min to 23 h 57
      min over three seeds), so the looks price was left as it was.

  - **Prices:** every look costs its tier's price for a Kumo times the car model's kitScale (Hachi ×6, Kaze ×40,
    Rotor ×250, Skyward ×1,500, Shogun ×10,000, Raijin ×60,000, Kaiju ×400,000). The four kinds are priced alike: a
    tier costs about what the body kit that goes on sale at the same rank does. One knob, `LOOKS_PRICE` (11) in
    `data.js`, scales them all; it is tuned with the pacing sim to a whole game of about 23 hours.

  - The late paints have finishes (matte, pearl, chrome) and two shift between colours as the car moves.
  - Bonnet scoops: the Pro kit a low, wide one in the body colour, the Widebody a taller carbon one, the Kaido
    Racer a big boxy one, each with its mouth facing forward.
  - Widebody has bolt-on overfenders, a deep splitter, finned skirts, a ducktail and a tall wing; Time Attack a huge
    two-element wing on tall end plates, canards, a vented bonnet and a finned diffuser; Kaido Racer a long chin
    spoiler, boxy flares, two chrome-tipped exhaust pipes that rise from the rear bumper and lean 30° back, away from
    the car, and the tallest wing of any kit: a thin blade on long posts with end plates in the body colour.
  - Every wing and spoiler is angled front edge down, back edge up: about 10° for the boot-lid lip spoiler, the
    ducktail and the wings on posts (the Drift, Pro and Widebody kits and the stock wings), about 12° for the Kaido
    Racer, and 8° for the Time Attack's main blade with its flap at 25°. Posts and end plates stay upright; the lip
    spoiler and ducktail tilt about their front edge, so they stay on the boot lid.
  - The wheels turn as the cars drive, in idle mode and in Drift mode, by how far the car actually moved, so they slow
    for the pit lane, stop in the garage and after a crash, and pick up again pulling away. The turn shown is capped
    at 3 turns a second so spokes never strobe. While a car slides sideways its rear wheels spin faster than the
    road, up to 3× (wheelspin), which shows whenever the car is slow enough to be under the cap. Every rim has
    five lug nuts and the Steelies a ring of holes, so plain rims show the turning too. Wheels are still during the
    Drift countdown and in the Garage.
  - Underglow is a soft light under the car; the rainbow cycles through every colour.
  - Saves from before the tiers keep everything each car owned; its bonus becomes that of the best tiers among them.
  They change nothing about how the car drives or scores in Drift mode. **Everything is bought per car:** each
  car owns only what was bought for it, so another car has to buy its own. **Looks are made for one model:** a
  traded-up car starts on free ones (stock body, Steelies, no underglow, and its factory colour, or Factory Red if
  its paint was a paid one) and earns their bonuses again as it buys new ones. A trade-up still always pays: even a
  car with every top look, traded up with nothing, scores at least 1.5× its old style (each model has 4× the base
  style and the parts move across); in the pacing sim the smallest jump was 1.8× (Raijin to Kaiju). The car's Looks
  row then reads "Buy looks for up to +X% more style": what the tiers on sale at the current rank would add. Cars in
  saves from before this keep what they own; only later trade-ups start on free looks. Saves from when cosmetics belonged to the team give every car what the team owned. The kit decides the car's wing,
  lip, skirts, arches and intercooler; parts no longer add those (stance height, smoke and exhaust flames still
  come from parts).

- **Venues:** a ladder: Parking Lot → Docks → Airfield → Pro Circuit → Stadium → Neon City → Aircraft Carrier
  (more to come). Every venue bought is kept. The team
  drifts for the crowd at one venue at a time and can move between owned venues freely (Venue tab → Your venues).
  Cars, parts, drivers, mechanics and cosmetics go with the team; each venue keeps its own grandstands, sponsors
  and track prep, which start from zero at a new venue. What is on sale (pits, cars, part stages) follows the best
  venue owned, wherever the team is. Each venue has its own drift line (`src/tracks.js`: straights and arcs, with
  hairpins, kinks and esses) and scenery, and its track can be driven in Drift mode. A venue sets:
  - how many pits it has (3, 4, 5, then 6 from the Pro Circuit on) and which car it puts on sale (Kaze Tourer
    at the Docks, Rotor Seven at the Airfield, Skyward R at the Pro Circuit, Shogun GT at the Stadium, Raijin RS
    in Neon City, Kaiju X on the Aircraft Carrier);
  - the highest part stage on sale (Sport, Race, Pro, Works, Prototype, Unlimited, Legend), so parts last the
    whole ladder;
  - a style multiplier (x4 per venue, up to x4096), a bigger crowd, and dearer venue upgrades;
  - the price scale of its upgrades (`scale`).
  - **a distance bar** (`bar`): the average Drift run that keeps the intended pace there. It grows with every
    venue, because the player is expected to get better: 2 km at the Parking Lot, 3 km at the Docks, 4 km at the
    Airfield (the first three are the hook, on a quicker curve), then 1 km more per venue: 5 km at the Pro
    Circuit up to 8 km on the Aircraft Carrier. Each venue's cash rate (`cash`: x1.7, x1.15, x1.3, x1.1, x0.75,
    x0.78, x0.45) sets its pace; a player below the bar still progresses, only slower.
  The Docks cost $40M, the Airfield $6B, the Pro Circuit $700B, the Stadium $60T, Neon City $2Q and the Carrier
  $80Q. For a player at each bar who also buys looks (from moving in to moving on; pacing sim, seed 1): the
  Parking Lot about 25 minutes, the Docks about 50, the Airfield about an hour, the Pro Circuit about 2 hours, the
  Stadium about 3, Neon City about 5, and the Aircraft Carrier about 10½ hours to build out: about 23 hours in all
  (22 h 40 min to 23 h 20 min over three seeds; with every venue built out before the next one). Each venue after the hook takes
  about 1.75 times the one before.
  - **Scenery:** the Pro Circuit has pit garages and race control under a main grandstand, a timing tower, and
    the circuit running past with kerbs, gravel and tire walls. The Stadium sits on a football pitch (its lines
    still show) inside a full bowl of stands with floodlights and a big screen. Neon City is the first venue at
    night: towers with lit windows, neon signs, wet streets and street lamps, under dim cool light. The Aircraft
    Carrier is the "Adrift" (`makeCarrier` in `world.js`), a giant carrier under way: the flight deck that holds the
    venue runs on into a pointed bow (the view can scroll up to it) and back to a square stern, with an angled
    landing deck jutting out to port. The hull flares in to a red waterline, with hangar openings, lifeboats, gun
    mounts on the corners and anchors at the bow. The island on the starboard side has bridge windows, an exhaust
    stack, a mast with yards and aerials, radar panels and a turning radar, "08" and "ADRIFT". At the bow are two
    catapults with jets on them behind raised blast shields; there are deck-edge lifts (one lowered), nets along
    every edge, "08" on both sides of the bow and "ADRIFT" across the stern. A bow wave spreads out from the bow
    and a long wake runs back from the stern, its foam drifting back and fading into the sea; two escort ships
    sail nearby. The Drift track on the carrier is built on the same ship at the track's size. The hull is drawn
    as walls only (its tops are hidden under the deck) and only the island casts a shadow, which keeps its cost
    close to the old plain deck's. Each venue has its own Track-mode surroundings too.

- **Tap bubbles:** while you watch the venue a bubble floats up every 30 to 60 seconds and goes after 10 seconds
  if ignored. None appear while you are away or in Drift mode.
  - **Perfect drift** (most common, over a car): pays 20 seconds of team income at once.
  - **Crowd wave** (over the stands): for 30 seconds the crowd can cheer twice as much style and cash is x1.25.
  - **Tandem** (rare): for 60 seconds the crowd can cheer twice as much, cash is doubled and the cars close up
    into a tandem train; afterwards they ease apart again.
  Effects show as timers under the money bar. They lift only what the venue earns while you watch: away earnings
  and Drift mode payouts ignore them.

Planned next: more venues. Not built yet: sound.

- **Short menu text:** the Garage, Team, Venue and Drift menus say what is upgraded and what it does in as few words
  as possible: a part shows "+25% style · +$9.5/s", a trade-up "+82% style", your next car "+300% style at equal
  parts · starts stock", the crew "Crew 1 / 3 · Pit 2 works at half speed", training "Repairs 14.0 s → 12.2 s",
  a driver "Pit 2 · Kumo 180" or "Reserve · no experience", the tryout "3 prospects · sign one or none". The
  crash-rate note and the longer explanations are gone. The flavour lines (venues, upgrade lines, parts, car
  models) and the "+$X/s" gain tags are kept. The Drift menu's two notes read: "Slide a finger to steer. Stay
  sideways to build the multiplier. Touching a barrier ends the run; you keep what you scored." and "Pay rises
  every km: x1 in the first, up to x31 from km 10. Aim for about 3 km here."

- **Sound** (`audio.js`; being built in four parts): everything is synthesized in the browser with the Web Audio
  API, so there are no audio files and the game stays one HTML file. Game sounds and car sounds run through the
  Sounds volume, music through the Music volume, then mute and a limiter. Browsers only allow sound after a tap, so
  it starts on the first one, and it sleeps while the page is in the background. The menu has a **Sound** section:
  a mute button (its icon and label switch to "Muted"; nothing outside the menu) and **Music** and **Sounds**
  sliders, all saved with the game (`settings.mute / music / sfx`, kept through a reset).
  - **Part 1 (built): game sounds.** Jingles are in F minor, the key the music will use. Taps and closing panels;
    buying (an upgrade, a part's ratchet, a spray for paint, a bigger flourish for a car, pit or venue) and a low
    buzz when you can't afford it; cash bubbles (coins) and timed bubbles (a rising sweep); a soft blip when a
    bubble appears; driver level-ups; the tryout's drum roll and a signing chime that grows with rarity; a crash at
    the venue (heard like the car itself: only when the view is zoomed in on it); a fanfare when a venue is fully built; moving venue; the automatic
    car swap; in Drift mode the countdown, GO, each kilometre, each whole multiplier step (rising in pitch), the
    barrier hit, the result's coins and a new street cred rank. `DT.audio.render(name)` renders a sound offline
    for checks.
    - **Played an octave down.** The sounds are written high and played lower: while a game sound is being made
      every note in it comes out at `DEEP` (0.5) of its written pitch, so the jingles stay in the music's key, and
      its hisses come down half as far. The crash, the barrier hit and the low thumps and buzzes are deep already
      and stay where they are. A lowered note that lands under 330 Hz gets a few overtones, so a phone's small
      speaker still has something to play. Measured offline: a tap's loudest pitch went from about 1,020 Hz to
      505 Hz, the coins from about 1,980 Hz to 880 Hz, the buy chime from 698 Hz to 349 Hz. How it sounds on a
      phone speaker is not measured.
  - **Part 2 (built): the music** (`music.js`), original and made in code, in F minor, with no cowbells. Two tracks
    share their chords and melodies:
    - **House** (venue and menus): phonk house at 126 BPM. A four-on-the-floor kick, a bouncing 808 bass that ducks
      under it, filtered chord stabs, plucks and a dark synth lead; gentle breakdowns, no big drop.
    - **Drift** (Drift mode): a drift phonk beat at 146 BPM in half time. A broken kick with a sliding, distorted
      808 under it, a clap on the 3, rolling hats and a loud lead; breakdowns, build-ups and drops. A build-up fills
      the countdown and the drop lands on GO; every run opens on a different drop. Extra layers (the lead an octave
      up, more hats) come in with the multiplier, full at x5. A barrier hit makes the music dull and quiet, and it
      stays so under the result card.
    - A track is a function of the step number, so sections rotate chord progressions (6), bass lines, kick
      patterns, plucks and lead melodies (7) on different cycle lengths: about 7 minutes of house and 10 of drift
      before anything repeats exactly. Leaving the venue track and coming back carries on from the next section.
    - Nothing is played while muted or with the Music slider at zero. `DT.music.render(style, seconds, { bar })`
      renders a track offline for checks (a section at a time: long offline renders are slow).
  - **Part 3 (built): Drift mode car sounds** (`carsound.js`). The car you drive has a voice built from what is
    fitted to it:

    | What the car has | What you hear |
    |---|---|
    | Model | Its engine: Kumo four-cylinder, Hachi high-revving four, Kaze straight six, Rotor Seven rotary, Skyward twin-cam six, Shogun V8, Raijin high-revving V10, Kaiju monster V8. |
    | Engine part | Deeper and louder at each stage (about 3 dB by the top). |
    | Turbo part | Stock: no turbo. Street: a faint spool. From Race: a loud whistle and a blow-off. From Prototype: a fluttering blow-off; pops from Works. |
    | Boosted kit | A supercharger whine tied to the revs instead of the turbo, louder with each Turbo stage; never a blow-off. Faint on a stock Turbo part. |
    | Twin Turbo kit | Two whistles, a quick spool, a double blow-off (fluttering from Pro) and pops. Faint on a stock Turbo part. |
    | Drift kit | A bigger turbo whoosh. |
    | Kaido Racer | Straight pipes: a harsher, brighter exhaust with crackles on lift-off. |
    | Time Attack | Anti-lag bangs for as long as the throttle is shut. |
    | Pro kit, Widebody | More intake roar. |
    | Tires, Angle kit | Louder, longer tyre squeal. |

    - **The rev model** (`driver`): the game has no gearbox, so revs come from speed and angle. Virtual gears; the
      wheels spin up toward the redline in a slide, where the limiter chops the throttle; the throttle lifts for a
      moment on a gear change, on a flick the other way, and now and then in a long slide. Each lift is where the
      blow-off, flutter and pops come from. On the line the engine blips with each count; when the run ends it
      drops to idle and fades.
    - **The synth** (`voice`): the engine is a looped buffer of eight engine cycles, one pulse per cylinder (a V8's
      banks pulse unevenly), played faster as revs rise, clipped, shaped by three resonances and a filter that
      opens with the throttle. On top: the whistle or whine, intake roar, blow-off and pops, tyre squeal by drift
      angle and speed, and wind. Stock cars are levelled by measurement so no model is much louder than another.
    - **Deeper and meaner than true-to-revs** (tuned after the first listen, which was thin and buzzy): the engine
      is pitched down to 0.72 of its real firing pitch (`PITCH`), a copy an octave lower growls under it (`SUB`; the
      sixes and the V10 get more), every other pulse is softer, the clip is lopsided, the resonances and top end
      sit lower, and a "snarl" layer clips the upper half a second time for bite without a higher pitch. Measured on
      a stock Kumo at full throttle: the strongest tone went from 200 Hz to 145 Hz and the share of energy below
      150 Hz from 2% to about 60%. The turbo, supercharger and intake are not touched by this.
    - `DT.carSound.profile(car)` and the rev model are plain data and are covered by tests;
      `DT.carSound.render(car)` renders a scripted drive offline for checks.
  - **Part 4, step 1 (built): the venue's car sound.** Cars are heard only when you zoom in on them: at the
    normal view and zoomed out there is no car sound at all, only the music (and the game sounds). Every car with
    a driver has a voice of its own, so a Kumo, a Hachi and a Kaze sound like three different cars. The Garage
    idle and rev are step 2 (not built yet).
    - **Zoom** (`venueHeard`): nothing up to zoom 1.15 (1 is the normal view), fading in to full at 1.8, a little
      more again closer in. While nothing is heard no voice is made at all.
    - **Two voices at most** (`venuePick`, `VENUE.voices`): only the two loudest cars have a voice, which are the
      ones the view is zoomed in on. Every car's revs are still followed (that is only arithmetic), so a voice
      starts at the right revs. A car keeps its voice until another is 1.4 times louder, so voices don't swap back
      and forth. Reason: six voices at once froze the game on a phone when zooming in. Two light voices are the
      same audio work as your own car in Drift mode (rendered offline: 1.2% of real time for both, 3.6% for six).
    - **Nothing is built at the moment you zoom in:** while zoomed out, each car's engine sound is prepared ahead,
      one a frame. If anything in the venue sound ever fails, it turns itself off until the page is loaded again
      and the game carries on (`venueUpdate`): sound must never stop the game.
    - **A lighter voice** (`voice(..., { light: true })`): the same engine synth as in Drift mode (the engine, its
      low copy and one band of tyre squeal), without the snarl, intake, whistle, whine, hiss and wind, so six run
      easily. Blow-offs, flutter and pops are still played as one-offs, with fewer pieces.
    - **Revs follow each car** through the same rev model (`venueInput`): on the track, its speed and slide (the
      revs climb in a slide and lift on a flick; the flick is taken from the way the car is turning in, the same
      moment its exhaust flame shows); in the pit lane, part throttle (`cruise`); standing in the pits or after a
      crash, an idle. Pulling off the track is a lift, so a turbo car blows off as it comes in.
    - **Which car you hear** (`venueMix`, plain numbers): each car is panned by where it is across the screen
      (never hard to one side), loudest in the middle of the view, fading towards its edge and beyond, and more
      muffled the further out it is, so the car you zoomed in on is the one you hear. Two voices: each a little
      quieter than one. One car in the middle of a zoomed-in view has gain 1.1 (`VENUE.level`; your own car in Drift mode
      is 1, with a fuller voice); the cap is 1.3.
    - **The pits:** a car standing in the pits idles (0.4 of a car at work), and while a mechanic works on it an
      air wrench rattles every second or two; both only when zoomed in. A car with no driver is silent. The crash
      sound follows the same rule: it is as loud as the crashing car would be, and silent when that is nothing.
    - **When:** only at the venue, zoomed in. Nothing is played with the Garage open (the Garage gets its own idle
      in step 2), in Drift mode, while muted or with the Sounds slider at zero; it goes through the Sounds slider
      like every other car sound.
    - **Measured** (offline, from car movements recorded in the game, at the default slider positions): at zoom 1
      and below, silence. Zoomed in to 2.5 on the first venue with three cars, the loudest second (a car passing
      the middle of the view) is about 2 dB over the venue music and the quietest about 9 dB under it; six Kaijus
      at the last venue come out the same at their loudest. `DT.carSound.venueRender(frames)` renders the mix
      offline for checks. Not measured on a phone: the freeze was reported from one and could not be reproduced
      on the build machine.

## Layout

```
index.html        page shell; loads Three.js r128 from cdnjs and the files below
src/data.js       every tuning number (parts, cars, rarities, costs, crash and repair times)
src/game.js       rules: income, costs, purchases, drivers, save and load. No DOM, no Three.js
src/audio.js      sound, made in the browser with the Web Audio API (no audio files): the mixer and the game sounds
src/music.js      the music: two code-made tracks (house for the venue, drift for Drift mode) and their scheduler
src/carsound.js   car sounds: the profile from a car's build, the rev model, the engine, turbo and tyre synth, and the venue's mix
src/tracks.js     venue track layouts, drawn from straights and arcs. No DOM, no Three.js
src/carbody.js    shaped car bodies and wheels, as flat-shaded triangles. No DOM, no Three.js
src/tougecore.js  Drift mode rules: the endless street, lapped tracks, handling, scoring, payout. No DOM, no Three.js
src/touge.js      Drift mode in 3D: the street built in chunks ahead of the car, a venue track built once,
                  chase camera, steering, HUD
src/world.js      the 3D venue: track, cars, smoke, tire marks, crashes, mechanics, crowd, camera
src/ui.js         money bar, tabs, upgrade sheets, pop-ups
src/main.js       boot, save, frame loop
tests/            node tests for the rules
tools/build.js    packs everything into dist/drift-tycoon.html
tools/sim.js      pacing check: a simple player plays for an hour and counts how often they buy
```

## Tests

```
node --test tests/game.test.js
```

## Pacing

Prices are set for a team that drifts in Drift mode. `node tools/sim.js [minutes] [seed] [--bar | --active=N]`
plays a simple player and prints how many purchases they make in each five minutes. `--bar` is the reference:
the player drifts, earning each venue's `drift` times its income on top of it (2.5 at the Parking Lot to 15.2 at
the Aircraft Carrier; a test checks that an average test driver in each venue's own car earns about that). The
whole game takes 24 h 9 min at that pace, as before the driving rework. With `--bar` the player also
buys looks when they pay back fastest, like everything else, and earns street cred from a Drift run every 100
seconds (2 km's worth at the Parking Lot rising to 8 km's worth at the Aircraft Carrier, distance cred only). That pace puts Icon (rank 12) at about the end of the Pro
Circuit and The GOAT (rank 19) late on the Aircraft Carrier, as the rank table intends, and prints when each rank
arrives. Before looks were in the sim (it never bought them) the same player took about 29 hours; buying looks
under the old rules (paint, rims and underglow kept through trade-ups, flat prices) took about 19. `--active=N` instead adds
a flat N times the venue's income (5 was the reference before pay rose with distance). The rule that keeps the economy from snowballing: every price ladder
grows faster than what it buys (a test checks the sum).

Saves from earlier prototype versions are not carried over: a save with another version number starts a new team.
Saves from before venues were kept (same version number) load as they are: the team keeps its venue's levels,
and earlier venues come back owned with no upgrades.

`DT.debug` in the browser console exposes `state`, `world` and `ui` for poking at a running game.

## Ideas for later

- **Part steps:** split each part stage into three steps (for example Race I, II and III), each giving a third of the
  stage's bonus, for more frequent, smaller purchases. The part rows would show the stage name and three small steps.
- **Glide to new upgrades:** tried and taken out. After a venue upgrade was bought the camera glided to what it
  added. The code is still in `world.js` (`showUpgrade`, not called): it finds the new pieces by building the venue
  one level lower and comparing (the crowd left out), and centres them in the strip above the panel.
