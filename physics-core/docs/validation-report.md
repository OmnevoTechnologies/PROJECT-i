# Validation report (physics core steps 2 to 4)

**Verdict: the physics core passes validation.** Its gravity, thrust, propellant use and mass
sums agree with exact formulas and with NASA's published figures for the Apollo 11 Saturn V.

All figures below are printed by the test program (`tests/test_validation_saturn_v.cpp`,
`tests/test_rigid_body.cpp`, `tests/test_ship_stats.cpp`), so anyone can reproduce them.

## 1. Against exact formulas

| Check | Core | Exact answer |
| --- | --- | --- |
| Fall speed after 1 s, 100 m above Earth's equator | 9.79798 m/s | 9.79798 m/s (Newton: GM / r²) |
| Speed gained burning all propellant in empty space (test ship) | 4078.47 m/s | 4078.47 m/s (rocket equation) |
| Example two-stage ship, stage 1: designer's delta-v against a simulated burn | 4734.96 m/s | 4734.96 m/s |
| One full low orbit, 2.2 million steps: change in orbit radius | 0.0000006 m | 0 |

## 2. Against the real Saturn V (Apollo 11, vehicle AS-506)

| Check | Core | NASA | Difference |
| --- | --- | --- | --- |
| Total mass on the pad, built up from 16 published items | 2,938,315 kg | 2,938,315 kg (6,477,875 lb) | none |
| Second stage propellant flow at its measured thrust and efficiency | 1238.86 kg/s | 1239 kg/s | 0.01 % |
| Third stage propellant flow, second burn | 212.74 kg/s | 212.74 kg/s | none |
| Time for one parking orbit | 88.18 min | 88.18 min | under 1 s |
| Parking orbit speed | 7793.4 m/s | 7793.1 m/s | 0.004 % |
| **Speed after the burn towards the Moon** | **10,810.9 m/s** | **10,834.3 m/s** | **0.22 %** |
| Altitude after that burn | 336.6 km | 334.4 km | 0.65 % |
| Climb angle after that burn | 7.46° | 7.37° | 1.3 % |

### The burn towards the Moon, in plain words

The last three rows are the strongest test. The core was given only the third stage's real mass
before and after the burn, its real engine efficiency and the real burn time (346.83 s), then left
to fly the burn from the parking orbit. It ended 10 seconds after engine cutoff within a quarter of
one percent of the speed NASA measured.

It also shows why a simulator is needed and a formula is not enough. The rocket equation alone
says the burn adds 3157 m/s. The core says 3017 m/s, because the ship climbs 150 km during the
burn and gravity takes its share. NASA's figures give 3041 m/s.

### Why the last three rows are not exact

They rest on four assumptions of mine, not on NASA figures:

1. Thrust was held constant. The real engine's thrust varied and tailed off after cutoff.
2. The burn started from a perfectly circular orbit at the parking orbit's average height.
3. The nose turned at a steady rate. The real guidance computer steered actively.
4. Height is measured from Earth's equatorial radius. NASA measured from a flattened Earth.

A 0.22 % difference in speed is in line with assumptions of that size.

## 3. What has NOT been validated

- **The climb from the pad to orbit.** The first stage flies through air, and the core has no
  atmosphere or drag yet. Its thrust and efficiency also change with altitude. This waits for the
  atmosphere work on the "Later" list.
- **A full three-stage delta-v figure for the Saturn V**, for the same reason: the first stage
  needs sea-level and vacuum engine figures the ship format does not hold yet.
- **Centre of mass and moment of inertia against a real vehicle.** These are checked against
  textbook formulas only. The NASA report has a table of them (Table 20-10) that could be used
  once a real ship's part positions are entered.
- **Steering.** Nothing here tests the flight computer, gimbals or sensors; those are steps 5 to 9.
- **Identical results on different computers.** Tested on one machine only so far.

## 4. Sources

Copies of both NASA documents are kept in `docs/references/nasa/` at the top of the repository.

- **[ABTN]** Orloff, R. W., *Apollo By The Numbers: A Statistical Reference*, NASA SP-2000-4029.
  Tables "Ground Ignition Weights", "Earth Orbit Data", "Launch Vehicle Propellant Use" and
  "Translunar Injection", Apollo 11 column.
  https://www.nasa.gov/wp-content/uploads/static/history/SP-4029/
- **[FER]** *Saturn V Launch Vehicle Flight Evaluation Report - AS-506 Apollo 11 Mission*,
  NASA Marshall Space Flight Center, MPR-SAT-FE-69-9, 20 September 1969. Section 6.3, Table 7-2
  and Table 20-9 ("actual" columns).
  https://www.ibiblio.org/apollo/Documents/lvfea-AS506-Apollo11.pdf
- Earth's gravity strength and radius: IERS Conventions (2010), Table 1.1.
- Unit conversions (pounds, feet, nautical miles) are exact by international definition.

[FER] is a 1969 scan. The figures taken from Table 20-9 were read from the page image, and each
was cross-checked by its kilogram and pound columns agreeing.
