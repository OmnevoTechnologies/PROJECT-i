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
