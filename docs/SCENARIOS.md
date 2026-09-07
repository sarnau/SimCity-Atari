# The eight scenarios, and how the engine decides you have won

Strategy written from the simulation rather than from play: the win tests are three lines of C, the
quantities they read are computed by routines in `src/`, and each scenario's starting city is a
27,248-byte record we can open. Everything below cites where it comes from, so it can be checked
rather than believed.

The manual's own table (page 43–44) gives difficulty, time limit and a prose win condition. The code
gives the number.

## The test

`detect_city_problems()` runs **once per sim frame** (`src/sim_init.c`), and the first thing it does
is count down `g_score_wait`. When that reaches zero — exactly once, never again — it calls
`check_scenario_result()`, which sets either `MSG_NOTICE_WINNER` or `MSG_NOTICE_IMPEACHMENT`
(`src/evaluation.c`). **48 frames make a game year** (`sim_clock / 48 + 1900`).

| # | scenario | year | test at the deadline (`check_scenario_result`) | deadline | scripted disaster (`do_scenario_disaster`) |
|--:|---|---|---|---|---|
| 1 | Dullsville | 1900 | `city_class >= 4` — population **> 100,000** | 1440 frames = **30 yr** | none |
| 2 | San Francisco | 1906 | `city_class >= 4` | 240 = **5 yr** | earthquake, ~9 frames in |
| 3 | Hamburg | 1944 | `city_class >= 4` | 240 = **5 yr** | firestorm: **4 explosions per frame for the first 5 frames** |
| 4 | Bern | 1965 | `average_traffic < 80` | 480 = **10 yr** | none |
| 5 | Tokyo | 1957 | `city_score > 500` | 240 = **5 yr** | monster, 2 frames in |
| 6 | Detroit | 1972 | `g_average_crime < 60` | 480 = **10 yr** | none |
| 7 | Boston | 2010 | `city_score > 500` | 240 = **5 yr** | meltdown, 4 frames in |
| 8 | Rio | 2047 | `city_score > 500` | 480 = **10 yr** | flood every 24 frames — four of them, over 2 years |

Two consequences people get wrong. **The test is a snapshot, not a sustained condition**: only the
state at the deadline counts, so a city that is briefly magnificent in the final year wins. And
**the disasters are scripted, not random** — they come whatever you do, at a fixed frame, so the
question is only whether you have built the recovery capacity in advance.

## The four quantities the tests read

**Population** (`calc_city_pop`, `src/evaluation.c`)

    city_pop = (res_pop + 8*com_pop + 8*ind_pop) * 20

Classes are 2,000 / 10,000 / 50,000 / 100,000 / 500,000, so **class 4 needs
`res + 8*com + 8*ind > 5,000`**. Note the weighting: one unit of commercial or industrial population
counts eight times a unit of residential. The manual's "build a Metropolis" is, mechanically, *build
commerce and industry*.

**Score** (`calc_2_score`) starts from seven problem levels — crime, pollution, land value × 0.7,
**tax rate × 10**, traffic, unemployment, fire rate — as

    score = (256 - sum(problems)/3) * 4          capped to 1000

and is then multiplied down: **−15 % for each capped sector**, a linear penalty while
`road_effect < 32`, ×0.9–1.0 for police and fire underfunding, **−15 % for each valve below −1000**,
× a growth factor, averaged with last year's score, and finally **× (powered zones / total zones)**.
That last factor is the cheapest points on the board: an unpowered zone costs score in direct
proportion.

**Crime** (`crime_scan`, `src/overlays.c`), per half-resolution cell where land value ≠ 0:

    crime = clamp( min(128 - land_value + pop_density, 300) - police_coverage, 0, 250 )

So crime falls with **higher land value**, **lower density**, and **police coverage** — and the
police map is smoothed three times before use, which means a station's influence reaches well beyond
its own block.

**Traffic** (`calc_traffic_average`) is the mean density over *developed* tiles, ×2.4 — so the target
`< 80` means a mean raw density under about 33. Density is added **only on road tiles** (+50 per
trip, capped 240, decaying 24 per frame in `decay_traffic`, `src/sim_init.c`); tiles in the rail range never
accumulate any. Rail is not a faster road here — it is invisible to the measurement.

**The three caps** (`src/evaluation.c`) stop growth *and* cost 15 % of the score each:

| cap | trigger |
|---|---|
| residential | `res_pop > 500` and no stadium |
| industrial | `ind_pop > 70` and no seaport |
| commercial | `com_pop > 100` and no airport |

**Money** (`collect_tax`, `src/finance.c`): revenue ≈ `population × average_land_value / 120 × tax%`,
against costs of 100/year per police station, 100/year per fire station, and
`road_total + 2 × rail_total` for transport. Funding fractions map linearly:
`road_effect = 32 × funded`, `police_effect = fire_effect = 1000 × funded`. **Below `road_effect` 30
— that is, under ~94 % road funding — roads start crumbling to rubble** (`src/bridge.c`), which is
how a city quietly dismantles itself while you watch the treasury.

## The starting cities

Read straight out of the `.PSN` files with `recon/stx_extract.py`'s sibling logic (they are
LZSS-compressed 27,248-byte city records):

| scenario | funds | tax | class | score | crime | poll | roads | rail | res/com/ind zones | police | fire |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Dullsville | $5,000 | 7 % | 2 | 599 | 92 | 41 | 119 | 0 | 15 / 6 / 7 | 1 | 1 |
| San Francisco | $20,000 | 7 % | 2 | 684 | 0 | 39 | 1966 | 466 | 159 / 53 / 60 | 8 | 2 |
| Hamburg | $20,000 | 7 % | 0 | 0 | 84 | 41 | 1809 | 583 | 133 / 66 / 83 | 14 | 1 |
| Bern | $20,000 | 7 % | 3 | 877 | 20 | 186 | 2432 | 0 | 105 / 52 / 37 | 24 | 16 |
| Tokyo | $20,000 | 7 % | 0 | 0 | 145 | 51 | 1687 | 485 | 134 / 92 / 79 | 14 | 4 |
| Detroit | $20,000 | 7 % | 4 | 640 | 83 | 48 | 2314 | 602 | 131 / 64 / 92 | 3 | 7 |
| Boston | $20,000 | 7 % | 3 | 127 | 102 | 49 | 1955 | 228 | 145 / 88 / 70 | 4 | 3 |
| Rio | $20,000 | 7 % | 4 | 822 | 94 | 40 | 1882 | 526 | 233 / 90 / 74 | 13 | 5 |

## The strategies

### 1 · Dullsville 1900 — Boredom · 30 years · reach 100,000

The only scenario with room to plan. You have 15 residential, 6 commercial and 7 industrial zones,
one coal plant, 119 road tiles and **$5,000** — a quarter of what every other scenario gives you.

- **Fix the money first.** With almost no population, tax revenue is nil; raise the rate early (the
  cost is `tax × 10` in one of seven problem terms, and nothing else tests the score here), then cut
  it once commerce is paying.
- **Build commercial and industrial, not housing.** They are worth 8× in `city_pop`. Residential
  follows demand on its own.
- **Pre-empt the caps**: a stadium before `res_pop` passes 500, a seaport before `ind_pop` passes
  70, an airport before `com_pop` passes 100. Each one you are late on halts a sector *and* costs
  15 % of the score.
- Thirty years is 1,440 frames of growth — the binding constraint is money, not time.

### 2 · San Francisco 1906 — Earthquake · 5 years · reach 100,000

An earthquake fires about nine frames in and there is nothing to be done about it. The city already
has 159/53/60 zones — a good deal of the target — and only **two fire stations** for all of it.

- **Spend the first frames on fire cover, not repairs.** Fires spread from the quake's ignition
  points; `fire_effect` is what limits them, and it is proportional to funding.
- After the shaking, **bulldoze the burnt tiles promptly** — rubble is neither developed nor taxable,
  and land value stays depressed while it sits there.
- Then it is Dullsville's arithmetic in a fifth of the time: rebuild commerce and industry first, and
  keep every zone powered, since population growth is what the class test measures.

### 3 · Hamburg 1944 — Firestorm · 5 years · reach 100,000

The worst opening in the game: **four explosions every frame for the first five frames** — twenty
fires scattered at random over the map — against **one fire station**.

- **Build fire stations immediately**, before touching anything else, and fund them fully. Every
  frame of delay is four more ignition points burning unattended.
- **Then bulldoze, in a ring around the fires rather than at them**: fire spreads to burnable
  neighbours, so a cleared gap stops it.
- Hamburg starts with 133/66/83 zones and 583 rail tiles — the industrial base needed for class 4 is
  largely there. Recovery is the whole game; growth resumes once the map stops burning.

### 4 · Bern 1965 — Traffic · 10 years · average traffic under 80

The one scenario whose target is not about growth at all, and the one whose mechanism is unambiguous
in the code: **traffic density accrues only on road tiles; rail tiles never carry any.**

- **Replace roads with rail on the busy corridors.** Not "add rail" — *replace*, because the average
  is taken over developed tiles and a road left in place keeps counting.
- Bern starts with **2,432 road tiles and zero rail**, so there is a great deal of replacing to do,
  and ten years to do it. Rail costs twice as much per tile to maintain (`road_total + 2*rail_total`),
  which is the real budget constraint.
- **Do not grow the city.** More zones mean more trips; the test does not reward population.
- Watch the pollution figure (186 at the start, the highest of the eight): heavy industry drives both
  the traffic and the pollution, and thinning it helps the number you are graded on.

### 5 · Tokyo 1957 — Monster · 5 years · score over 500

A monster appears two frames in and walks through the city, setting fires. The score starts at 0 and
crime is **145**, the highest of the eight.

- **The quickest points are the score's multipliers, not its problem terms.** Fully fund police and
  fire (each is worth up to 10 %), keep `road_effect` at 32, and make sure **every zone is powered** —
  the score is multiplied by the powered fraction outright.
- **Police stations cut crime twice over**: crime is a problem term, and the coverage map is smoothed
  three times, so a few well-spread stations do more than a cluster.
- Let the monster leave, then clear rubble. Chasing it is wasted frames.

### 6 · Detroit 1972 — Crime · 10 years · average crime under 60

Starting crime is 83 with **three police stations** for 287 zones — the sparsest cover in the set.

- **Build police stations and fund them fully.** `police_effect` scales linearly with funding, and
  the coverage map is triple-smoothed, so spread them evenly rather than clustering downtown.
- **Raise land value**: crime is `128 − land_value + density`, so parks, and distance from industry
  and pollution, subtract directly from the crime number.
- **Reduce density** where you can — density adds to crime one for one.
- Ten years is generous. The trap is the budget: stations cost 100/year each, and if paying for them
  starves the roads below 94 % the roads crumble, which drops land value, which raises crime.

### 7 · Boston 2010 — Meltdown · 5 years · score over 500

A nuclear plant melts down four frames in, leaving fire and a spread of radioactive tiles that
**cannot be bulldozed** and stay dead. Score starts at 127.

- **Replace the lost generation immediately.** The score is multiplied by the powered fraction, so
  every zone the dead plant was feeding is a direct deduction until new capacity reaches it.
- Boston has three nuclear plants and two coal; expect to lose one and have the wiring for its
  neighbours ready.
- **Write off the contaminated ground** and rebuild elsewhere rather than fighting for it.
- Then the usual multipliers: full police and fire funding, roads at 32, no capped sector — Boston
  already has seaports (12) and airports (2), so the caps are unlikely to bite.

### 8 · Rio 2047 — Flood · 10 years · score over 500

**Four floods**, at frames 96, 72, 48 and 24 — one every six months for the first two years — then
nothing for eight years. The city is the largest of the eight (233 residential zones) and already
scores 822.

- **The score you start with is nearly a win; the floods are what take it away.** Coastal tiles are
  what flood, so the strategy is *don't rebuild on the water's edge between floods* — wait out the
  first two years, then develop.
- Keep the powered fraction at 1 through each flood: reconnect wiring before rebuilding zones, since
  the multiplier applies to zones that exist whether or not they are fed.
- After frame 96 there is no further scripted disaster, and eight years to raise the score back.
  Spend them on land value and on clearing the flood rubble, which suppresses both value and taxes.

## What none of this covers

The tests above are all the code checks. There is no partial credit, no scoring of *how* you got
there, and no check outside the single deadline frame — so a scenario is lost only at that one
instant, and everything before it is preparation for it.
