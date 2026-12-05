# Balance report 89: today's game, measured (2026-12-04)

Prompt 89, the first step of the rebalance. Nothing in the game was changed to get these numbers: no tuning value, no
rule. The numbers come from the run log (`Saved/RunLogs/`) and the automatic player (`gs.Debug.AutoPlay`).

The targets these numbers are read against (from the prompt):
- an average run reaches rounds 12–20;
- the automatic weapons do half the work by rounds 3–4 and about 75% by round 5;
- the first spin is affordable by the end of round 1, and gambling is a regular part of a run.

## How it was measured

- **The automatic player** (`gs.Debug.AutoPlay 1`):
  - It loops round the plaza on 12 points of a 26 m circle, along the NavMesh.
  - Six or more guards within 15 m push it away from their centre. When they are in front of it within 10 m, it turns
    round the loop the other way.
  - It never slides, hops, jumps or dashes.
  - It shoots the nearest enemy it has a clear line to, and reloads when empty.
  - It takes card offers by the `gs.Debug.AutoPickUpgrades` rule.
  - It spins the low bet at the nearest slot machine when it can pay and no enemy is within 10 m. An enemy within 10 m on
    the way calls the trip off.
  - It walks over no drops on purpose. Cash and XP reach it by the magnet when the loop passes them, and by each round
    clear's vacuum.
- **The editor:** PIE on the Strip, the editor's background throttling off, real time (no time dilation).
- **Part A:** five runs to death with seeds 8911–8915, one PIE each, started with `gs.Run.Seed`. Every log says
  "CHEATS USED: none".
- **Part B:** `gs.Balance.StandardRound <N> 60` with `gs.Debug.AutoPlay 2` (the same player without gambling; level-up
  offers dropped, so the build stays fixed), seed 8920.
  - God mode is a 10,000,000 health pool, so the damage the player would have taken is still counted (Armor included).
  - Measured over 60 s from round N's Combat. Rounds roll over as usual inside the 60 s.
- **Part C:** worked out from the data assets (`DA_CrowdSettings`, `DA_RoundClearSettings`, `DA_SlotMachineSettings`),
  checked against Part A.

## Part A: the automatic player, five runs to death on the Strip

| Seed | Round reached | Time survived | Level | Kills (guards + specials) | Spins | Items | What killed it (damage taken in the last 5 s) | Near at death |
|---|---|---|---|---|---|---|---|---|
| 8911 | 4 | 2:11 | 12 | 351 (346 + 5) | 1 | Dash | crowd touch 49 (5 hits) | 5 guards; rounds 4 open |
| 8912 | 5 | 2:41 | 13 | 488 (483 + 5) | 4 | Dash, Extra Jump, Powder Keg (Rare), Floating Shield | crowd touch 100 (9 hits), Armed Guard 28 (4) | 13 guards; rounds 4, 5 open |
| 8913 | 3 | 1:30 | 8 | 198 (194 + 4) | 2 | Dash | crowd touch 82 (7 hits) | 7 guards; rounds 2, 3 open |
| 8914 | 3 | 1:20 | 9 | 239 (235 + 4) | 1 | Dash (Rare) | crowd touch 41 (4 hits) | 9 guards; round 3 open |
| 8915 | 5 | 2:38 | 15 | 526 (518 + 8) | 6 | Extra Jump (Rare), Powder Keg (Rare), Wall Run, Floating Shield, Leech | Armed Guard 98 (13 hits), crowd touch 39 (4) | 7 guards, 1 special; rounds 4, 5 open |
| **Mean** | **4.0** | **2:04** | **11.4** | **360** | **2.8** | **2.4** | crowd touch in 4 of 5 | 8 guards |

Slot trips: the player started 13, 6, 2, 4 and 10 trips and called off 12, 2, 0, 3 and 4 of them because a guard came
within 10 m.

The weapons it picked (the auto-pick rule takes a new weapon while a slot is free; power at death in brackets):
- 8911: Floating Gun (0.5), Molotov (3), Tomahawk (1)
- 8912: Lucky Coin (0), Molotov (2), Floating Gun (0)
- 8913: Razor Cards (1.5), Lucky Coin (1), Floating Gun (0)
- 8914: Lucky Coin (0), Dynamite (1), Floating Gun (1)
- 8915: Tomahawk (6.5), Dynamite (0), Molotov (3)

A weapon's first picks only give it (power 0 to 0.5), so most runs died holding three weapons with little power.

**The same seed again:** 8911 played a second time reached round 4 again, but at 1:55 instead of 2:11, with 334 kills
instead of 351, level 10 instead of 12, and 4 spins instead of 1.
- Its weapons were different: Floating Gun, Barbed Wire and Tomahawk.
- The card offers are rolled on the run stream, and kills, drops and health orbs draw from it in the order frames give
  them. A few frames of difference changes the cards. The waves and the event places are the same.
- So a seed gives "nearly the same run" in reach and length, not in build.

**One line per round, averaged over the runs that reached it:**

| Round | Runs | Cleared | Time to clear (s, cleared only) | Kills/s | Gun's share | Automatic weapons' share | Damage taken/s | Crowd touch's share of it (the rest: Armed Guards) | Level at its end | Cash earned in it | Spins in it |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 5 | 5 | 30.4 | 1.65 | 100% | 0% | 0.0 | – | 2.0 | $143 | 0 |
| 2 | 5 | 4 | 52.6 | 1.99 | 79% | 21% | 1.0 | 83% | 6.8 | $257 | 1.2 |
| 3 | 5 | 3 | 63.4 | 2.69 | 53% | 45% | 3.8 | 88% | 10.0 | $251 | 0.6 |
| 4 | 3 | 0 | – | 2.81 | 48% | 51% | 5.1 | 72% | 13.3 | $209 | 1.7 |
| 5 | 2 | 0 | – | 1.92 | 44% | 54% | 14.5 | 59% | 14.0 | $19 | 0 |

Notes on the table:
- Damage taken is per second of the round's own time span. Overlapping rounds share their damage, so a round's figure
  is the pace while it was open.
- Cash earned counts the round's own drops collected plus its clear bonus. The open rounds' drops lie uncollected at
  death.
- Level at its end is at its clear, or at death for an open round.
- A spin counts for the round that was newest when it was made. Every run's first spin came in round 2: right after
  round 1's clear and its vacuum ($143 average: about $93 of drops with the combo and the $50 bonus).

**The pace in 30 s rows** (kills in those 30 s, all five runs):

| 30 s row | Kills (each run) | Guards alive at that moment |
|---|---|---|
| 0:30 | 58, 61, 53, 60, 59 | 18–29 |
| 1:00 | 60, 86, 75, 92, 88 | 17–34 |
| 1:30 | 80, 81, 69, –, 97 | 60–107 |
| 2:00 | 120, 125, –, –, 103 | 85–156 |
| 2:30 | –, 100, –, –, 122 | 64–123 |

## Part B: the later rounds, with the standard build and god mode

The standard build for round N:
- Its level is the one the XP of every light guard of rounds 1 to N − 1 gives, at each type's middle share, with no XP
  Gain. Specials' XP is not counted.
- Its level-up picks: Dynamite, Razor Cards and Barbed Wire share a third of them equally (at least one each; the first
  weapons in that order take what doesn't divide).
- The other picks are spread evenly over the 14 number cards in `DA_UpgradePool`'s order. Raise the Stakes is
  included, so the later rounds carry a few more guards.
- Every pick is Common, and there are no items. It plays with the pistol.

The exact builds (from the `[balance] standard build` lines):

| Round | Level (XP) | Weapons | Number cards |
|---|---|---|---|
| 5 | 13 (500) | Dynamite 2, Razor Cards 1, Barbed Wire 1 | Damage, Move Speed, Fire Rate, Magnet, Loaded Dice, XP Gain, Max Health, Regen: 1 each |
| 10 | 29 (2,250) | 3, 3, 3 | Damage, Move Speed, Fire Rate, Magnet, Loaded Dice 2 each; XP Gain, Max Health, Regen, Armor, Luck, Sticky Fingers, Projectile Count, Size, Raise the Stakes 1 each |
| 15 | 47 (5,750) | 5, 5, 5 | Damage, Move Speed, Fire Rate 3 each; the other eleven 2 each |
| 20 | 68 (11,750) | 8, 7, 7 | Damage, Move Speed, Fire Rate 4 each; the other eleven 3 each |
| 30 | 115 (33,500) | 13, 13, 12 | Damage, Move Speed, Fire Rate, Magnet, Loaded Dice, XP Gain 6 each; the other eight 5 each |

**60 s from the round's start:**

| Round | Kills/s (guards + specials in 60 s) | Guards arriving/s | Guards (specials) alive at the end | Damage taken/s (would have been) | From what (per second) | Gun's share | Automatic weapons' share |
|---|---|---|---|---|---|---|---|
| 5 | 4.9 (290 + 4) | 7.9 | 187 (7) | 2.4 | crowd touch 2.1, Shield 0.3 | 47% | 53% |
| 10 | 9.0 (535 + 5) | 11.9 | 183 (5) | 5.5 | crowd touch 5.5 | 20% | 80% |
| 15 | 15.6 (924 + 11) | 36.5 | 1,266 (20) | 13.0 | crowd touch 11.7, Sniper 0.9, Armed Guard 0.3 | 9% | 90% |
| 20 | 31.1 (1,843 + 24) | 41.5 | 653 (17) | 55.9 | crowd touch 17.3, Heavy 10.0, Shield 9.6, Grenadier 5.8, Armed Guard 5.3, Sniper 5.2, Drone 2.8 | 3% | 96% |
| 30 | 70.5 (4,154 + 82) | 93.9 | 1,492 (20) | 89.8 | Armed Guard 33.3, crowd touch 22.9, Heavy 15.9, Shield 8.0, Sniper 3.5, Drone 3.1, Grenadier 2.9 | 2% | 98% |

Notes on the table:
- In every hold the next round rolled over inside the 60 s (5 → 6, … 30 → 31).
- "Guards arriving" is the guards killed plus the change in guards alive.
- Of the automatic weapons, Dynamite did most of the damage in every hold: 43% of all damage at round 5, 64% at 10,
  70% at 15, 64% at 20 and 69% at 30. Barbed Wire did 4–30%, Razor Cards 1–6%.
- **The spread:** a first pass of Part B (before a display fix to the measuring command) gave 5.7 / 8.2 / 12.0 /
  31.8 / 73.0 kills a second and 4.7 / 5.4 / 14.9 / 53.6 / 105.3 damage a second. The same order everywhere: about
  ±20% between two holds.

**What a player of that level can take:** about 100 + 2 per level, plus its Max Health picks: about 125 at round 5,
about 160 at round 10 and about 250 at round 20.
- At round 5's 2.4 a second that is about 50 s.
- At round 15's 13 a second it is about 15 s, with no healing counted.
- At round 20's 56 a second it is about 5 s.

## Part C: the money, rounds 1 to 10

From the data:
- Guards per round: 50 × the round (50 to 500), $1 each.
- The round-clear bonus: $20, + $15 with no damage, + $15 for a fast clear.
- The cheapest spin is the low bet: $150 at each of the five machines. Every spin raises that machine's low bet 20%, so
  the cheapest spins in order are five at $150, five at $180, five at $216, …
- Specials pay on top. Their budget is guards ÷ 25: about one Armed Guard ($15) per round number up to round 5, then
  Shields ($20) and Grenadiers ($15) mixed in, about $15–20 each.
- The kill combo multiplies guard cash: ×2 from 10 kills in a row. Part A's runs were at ×2 most of the time (best
  combos 53–168), and round 1 paid about $93 for its 50 guards.

| Round | Guards | Guard cash in it (×1) | Cash by its end: guards ×1 + base bonus | Low spins that pays for | With the combo (guards ×2) + base bonus | Low spins that pays for | Specials' cash in it (about) |
|---|---|---|---|---|---|---|---|
| 1 | 50 | $50 | $70 | 0 | $120 | 0 | $0 |
| 2 | 100 | $100 | $190 | 1 | $340 | 2 | $30 |
| 3 | 150 | $150 | $360 | 2 | $660 | 4 | $45 |
| 4 | 200 | $200 | $580 | 3 | $1,080 | 6 | $60 |
| 5 | 250 | $250 | $850 | 5 | $1,600 | 9 | $75 |
| 6 | 300 | $300 | $1,170 | 7 | $2,220 | 12 | ~$105 |
| 7 | 350 | $350 | $1,540 | 9 | $2,940 | 15 | ~$120 |
| 8 | 400 | $400 | $1,960 | 11 | $3,760 | 18 | ~$140 |
| 9 | 450 | $450 | $2,430 | 13 | $4,680 | 22 | ~$160 |
| 10 | 500 | $500 | $2,950 | 15 | $5,700 | 25 | ~$160 |

How to read it:
- The spin counts are cumulative: every dollar earned so far goes to the cheapest spins. Specials, slot cash won back
  and the no-damage / fast-clear bonuses are left out.
- With a perfect round 1 (both extra bonuses, $50) and the combo, round 1 pays about $143. That is what Part A
  measured: just short of $150, so the first spin came right after round 1, in round 2.

## What the numbers say

- **The automatic player plays about as well as the user does, a little worse.**
  - Its runs end in rounds 3–5 (mean 4.0, 2:04). The user's end in rounds 5–6.
  - It dies the same way: caught by the crowd (5–13 guards within 5 m), with crowd touch most of the damage.
  - It is a fair stand-in for "today's run", and far from the 12–20 target.
- **The crowd outgrows the killing from round 3.**
  - With the pistol and the first one or two automatic weapons, kills run at 2–3 a second. Guards arrive at 50 × the
    round over 20 s: 7.5 a second in round 3 and 12.5 in round 5.
  - Rounds stop clearing in round 3 or 4. The 45 s roll-over then stacks the next round on top, and the guards alive
    and the damage taken a second climb together: 1 → 4 → 5 → 15 a second over rounds 2–5.
  - Even the standard build, with every guard's XP, kills slower than guards arrive in every round measured: 4.9 against
    7.9 at round 5, 15.6 against 36.5 at round 15.
- **The automatic weapons reach half the damage at round 4, not 75% at round 5.**
  - In real runs they are 21% / 45% / 51% / 54% of the damage in rounds 2–5. In the standard build 53% at round 5, then
    80% / 90% / 96% / 98%.
  - The first half of the target is met. The second needs a stronger early weapon or more early weapon picks.
  - Dynamite is most of that damage in the standard build. In the real runs the weapons were spread over three picks
    each with little power (a weapon's first picks only give it), so the gun carried them longer.
- **The later rounds' damage is a wall.**
  - With the standard build, damage taken goes from 2–5 a second (rounds 5–10) to 13 (round 15), 56 (round 20) and 90
    (round 30). By round 20 the specials' shots, slams and grenades are two thirds of it.
  - A player of that level has about 250 health at round 20, about 5 s of that.
  - Rounds 12–20 can't be an average run's end until the damage taken there grows much slower than it does now.
- **Levels follow the pickups, and the pickups wait for clears.**
  - XP comes only from orbs. Once rounds stop clearing, their orbs stay on the ground outside the loop, so the player's
    level stalls at about 12–15 by round 5.
  - The standard build assumes every guard's XP and gets level 13 at round 5, close to the real runs. Real runs get it
    late.
- **The first spin is nearly on target; gambling isn't regular.**
  - Round 1 pays about $143 with the combo and a perfect clear: just under the $150 low bet. Every run spun first right
    after round 1.
  - After that the runs managed 1–6 spins. Most slot trips were called off because guards were within 10 m: 21 of 35
    over the five runs.
  - The cash is there (a flat $850 by the end of round 5, about $1,600 with the combo). The chance to walk to a machine
    is not, once the crowd stays on the player.
