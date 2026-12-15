# Research references

Source material for PROJECT-i's research layer. `references.json` is the machine-readable
index (for Adom); this page is the human summary. Add new sources to both.

Published papers and articles remain under their owners' copyright: their PDFs are kept out of the
repository and linked instead. NASA publications in `nasa/` are kept in the repository.

## Rocket flight data (physics core validation)

NASA publications, kept in full in `nasa/`. They are the sources for
`physics-core/docs/validation-report.md`.

| Source | Type | What it establishes |
| --- | --- | --- |
| [*Saturn V Launch Vehicle Flight Evaluation Report - AS-506 Apollo 11 Mission*](nasa/saturn-v-flight-evaluation-report-as-506-apollo-11.pdf) — NASA Marshall Space Flight Center, MPR-SAT-FE-69-9, 1969 | Primary (flight report) | Measured thrust, specific impulse, propellant flow, and vehicle mass at every event of the Apollo 11 launch. A 1969 scan: read tables from the page images, not the embedded text. |
| [Orloff (2000), *Apollo By The Numbers*](nasa/apollo-by-the-numbers/) — NASA SP-2000-4029 | Secondary (statistical reference) | Clean tables for every Apollo mission: pad weights item by item, burn times, propellant used, orbit and translunar injection figures. Seven tables saved; the rest are [online](https://www.nasa.gov/wp-content/uploads/static/history/SP-4029/). |

## Living off the land (oxygen from Mars' air)

Linked, not copied. Background for idea 1 in `../game-ideas.md`.

| Source | Type | What it establishes |
| --- | --- | --- |
| [NASA (2023), *NASA's Oxygen-Generating Experiment MOXIE Completes Mars Mission*](https://www.nasa.gov/missions/mars-2020-perseverance/nasas-oxygen-generating-experiment-moxie-completes-mars-mission/) | Primary (press release) | Oxygen has been made from Mars' air on Mars: 122 g in total, at best 12 g an hour at 98 % purity or better. |
| [Gasworld (2026), *China explores plasma-based route to oxygen production from CO2 on Mars*](https://gasworld.com/story/china-explores-plasma-based-route-to-oxygen-production-from-co2-on-mars/2265226.article/), with SCMP, Newsweek and TRT World coverage | Secondary (news) | A Chinese lab prototype splits CO2 with microwave plasma at low temperature. No oxygen production rate confirmed; paper not found. |

## Flight control

Background for idea 10 in `../game-ideas.md`. Not a source of figures.

| Source | Type | What it establishes |
| --- | --- | --- |
| Instagram post, account "engrprogrammer2494" (Dec 2026), *Rocket Landing (Falcon 9-style): Gimbal + Throttle: PID, LQR and MPC in MATLAB* (no link captured) | Secondary (social post, unverified) | A worked example comparing four controllers on the same powered landing and gust, scored by one number. Its numbers are model values, not sourced data. |

## Materials (graphene)

Linked, not copied. Background for idea 6 in `../game-ideas.md`.

| Source | Type | What it establishes |
| --- | --- | --- |
| [University of Cambridge (2026), *European Commission greenlights EUR 211 million funding for Cambridge graphene photonics spinout*](https://www.cam.ac.uk/news/european-commission-greenlights-eu211-million-funding-for-cambridge-graphene-photonics-spinout) | Secondary (university release) | The EU approved EUR 211 million of Italian state aid on 9 April 2026 for CamGraPhIC to build a pilot line for graphene photonic chips. |
| [Good News Network (2026), graphene enters production for chips and batteries](https://www.goodnewsnetwork.org/graphene-dream-becomes-a-reality-as-miracle-material-enters-production-for-better-chips-batteries), with inkl, IDTechEx and Graphene Flagship coverage | Secondary (news) | Early commercial products exist (battery cells, additives); experts disagree on how solved large-scale production is. |

## Terraforming

Linked, not copied. Background for idea 4 in `../game-ideas.md`.

| Source | Type | What it establishes |
| --- | --- | --- |
| [Jakosky & Edwards (2018), *Inventory of CO2 available for terraforming Mars*](https://www.nasa.gov/news-release/mars-terraforming-not-possible-using-present-day-technology) — *Nature Astronomy* (link is NASA's release) | Primary (journal article) | Mars does not hold enough accessible carbon dioxide to thicken and warm its air; terraforming is not possible with present-day technology. |

## Quantum communications

Linked, not copied. Background for idea 2 in `../game-ideas.md`.

| Source | Type | What it establishes |
| --- | --- | --- |
| [Park, Hofmann, Okamoto & Takeuchi (2025), *Entangled measurement for W states*](https://www.kyoto-u.ac.jp/en/research-news/2025-09-16) — *Science Advances*, DOI 10.1126/sciadv.adx4180 (link is Kyoto University's release) | Primary (journal article) | First one-shot measurement that identifies a three-photon W state, using the state's cyclic shift symmetry. A tool for quantum teleportation and communication, not a teleporter. |
| [Physics World, *Physicists achieve first entangled measurement of W states*](https://physicsworld.com/a/physicists-achieve-first-entangled-measurement-of-w-states/) | Secondary (news) | Reports about 87 % success in identifying the correct W state. |

## Propellantless propulsion

| Source | Type | What it establishes |
| --- | --- | --- |
| [Tajmar, Neunzig & Weikert (2021), *High-Accuracy Thrust Measurements of the EMDrive and Elimination of False-Positive Effects*](tajmar-2021-emdrive-high-accuracy-thrust-measurements.pdf) — TU Dresden, Space Propulsion 2020+1 | Primary (conference paper) | Rebuilt NASA's EmDrive and measured no thrust (below 30 ± 20 nN at about 11 W), at or under the photon-rocket limit of 3.3 nN/W. Showed NASA-sized "thrust" can be produced and removed just by changing the mount. Catalogues five false-positive sources. |
| [Sutter (2021), *In a comprehensive new test, the EmDrive fails to generate any thrust*](physorg-2021-emdrive-fails-comprehensive-test.pdf) — Phys.org | Secondary (news) | Plain-language summary of the Dresden result and why conservation of momentum made physicists sceptical. |

### False-positive sources (from Tajmar et al.)

These drive the simulated test stand in the propulsion test lab. A claimed thrust only counts if it
survives all five and beats the photon-thrust benchmark.

1. **Buoyancy and outgassing.** In air, warming a 15 cm cavity by 1 °C gives about 150 µN of lift; in
   vacuum, gas escaping one way mimics thrust.
2. **Magnetic interactions.** Amp-level currents in cables react with Earth's field and nearby magnets.
3. **Feedthrough forces.** Power cables act as temperature-dependent springs; liquid-metal contacts
   add current-dependent forces of several µN.
4. **Thermal drift.** Heating shifts the centre of gravity and the balance's zero point; the main cause
   of claimed EmDrive thrust.
5. **Missing null test.** Without measuring with the thruster turned sideways, signal and artifact
   cannot be told apart.

**Benchmark:** a perfect photon rocket gives F/P = 1/c ≈ 3.3 nN per watt. Anything claiming to be a
propellantless drive has to beat that, measured cleanly.
