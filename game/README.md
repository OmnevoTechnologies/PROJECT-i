# PROJECT-i game (Unreal Engine 5.8)

A real-physics space game: **Sol first, galaxy later**. Players design ships piece by piece, fly them
with real orbital mechanics, build up from Earth to a Moon base, and work as a community on warp
propulsion. Design work is collected by Adom, Omnevo's AI core.

Plan and status: `ROADMAP.md` (steps B1 to B7). Rules: `CLAUDE.md`.

> **Note:** `Source/ShipCore` is an earlier embedded physics library. It is being replaced by the
> standalone physics core in `../physics-core` (step B3). The sections below describe the code as it
> stands today; run the commands from this `game/` folder.

## Layout

| Path | What it is |
| --- | --- |
| `ProjectI.uproject` | Unreal Engine 5.8 project |
| `Source/ShipCore/` | Ship physics in plain C++ (no Unreal types): materials, engines built from sub-components, ship mass/balance/delta-v, flight simulator, autopilot. |
| `Source/ProjectI/` | The game module: Unreal wrappers around ShipCore (design component, test-flight pawn, game mode, catalog helpers). |
| `Tests/ShipCoreTests/` | Builds ShipCore without Unreal and runs its tests and a demo. |
| `Config/` | Engine, game and input settings. |
| `Content/` | Unreal assets (maps, meshes, input actions) — created in the editor. |

ShipCore is kept free of Unreal so the physics can be tested on any machine in seconds and reused
later by Adom's servers to score player designs.

## What the physics covers

- **Engines are assembled, not picked.** Injector (sets propellant), combustion chamber (material,
  throat size, pressure, wall thickness), nozzle (expansion ratio, angle, material) and turbopump
  (flow and pressure rating). Thrust and Isp come from real isentropic nozzle equations; the chamber
  is checked for wall stress and heat; the pump must keep up with the engine.
- **Materials matter.** Aluminium 2219, titanium, stainless steel, carbon fibre, Inconel, GRCop-42
  copper and niobium C-103, with approximate real density, strength and temperature limits.
- **Ships are built from parts.** Structure, tanks, engines and payload, each placed in space. ShipCore
  computes mass, centre of mass, inertia, thrust torque (an off-centre engine makes the ship spin),
  delta-v and thrust-to-weight on Earth, the Moon and Mars.
- **Test flights use real orbital mechanics.** Inverse-square gravity, thrust that drops in thick air,
  drag, and propellant burn-off. An autopilot can fly a gravity-turn ascent and circularise.

The sample ship, "Selene Hopper", shows why the game starts building on the Moon: the same design
reaches lunar orbit and Mars orbit but runs out of propellant at 86 km on the way up from Earth.

## Run the physics tests (any computer, no Unreal needed)

```
cmake -S Tests/ShipCoreTests -B build/ShipCoreTests
cmake --build build/ShipCoreTests
ctest --test-dir build/ShipCoreTests --output-on-failure
./build/ShipCoreTests/shipcore_demo
```

On Windows, run the same commands in a "Developer PowerShell for VS"; the demo is at
`build\ShipCoreTests\Debug\shipcore_demo.exe`.

## Open in Unreal (Windows)

1. Install **Unreal Engine 5.8** from the Epic Games Launcher, and **Visual Studio 2026** (or 2022 version 17.14 or later) with the
   "Game development with C++" workload.
2. Install Git LFS once: `git lfs install` (Unreal assets are stored with LFS).
3. Right-click `ProjectI.uproject` → **Generate Visual Studio project files**.
   If 5.8 isn't your installed version, choose **Switch Unreal Engine version** first.
4. Open `ProjectI.sln`, choose **Development Editor** / **Win64**, and build.
5. Double-click `ProjectI.uproject` to open the editor.

## First test flight (editor work, about 15 minutes)

1. **Input assets** (Content Browser → right-click → Input):
   - `IA_Throttle`: Input Action, value type **Axis1D**.
   - `IA_Pitch`: Input Action, value type **Axis1D**.
   - `IA_Reset`: Input Action, value type **Digital (bool)**.
   - `IMC_Flight`: Input Mapping Context. Map `IA_Throttle` to **W** and to **S** with a **Negate**
     modifier; `IA_Pitch` to **D** and to **A** with **Negate**; `IA_Reset` to **R**.
2. **Pawn Blueprint**: create a Blueprint class from `ProjectITestFlightPawn` named `BP_TestFlight`.
   - Set **Ship Mesh** to a placeholder (for example the engine's Cylinder, scaled to 3 × 3 × 12).
   - Set **Flight Mapping Context**, **Throttle Action**, **Pitch Action** and **Reset Action**.
   - Set **Launch Body** to `moon` (or `earth` / `mars`).
3. **Game mode**: create a Blueprint of `ProjectIGameMode`, set **Default Pawn Class** to `BP_TestFlight`,
   and pick it under World Settings → GameMode Override.
4. Press **Play**. W/S throttle, A/D pitch toward horizontal, R to reset. Telemetry shows at the top-left.

### Designing in the Details panel

Select the pawn's **ShipDesign** component. Press **Load Sample Ship**, then change any part (for
example the nozzle's expansion ratio or the tank's wall thickness) and press **Compute Stats** or
**Run Autopilot Test**. Results appear in **Last Stats** and **Last Flight Report** and in the Output Log.

## Simplifications to know about

- The flight is planar (one orbital plane) and the planet does not rotate.
- Attitude is set directly by the pitch command; the ship does not yet need gimbals or reaction wheels
  to turn, although off-centre thrust is reported.
- Material values are approximate room-temperature figures; the heat check is a simple
  "hot-section material" rule rather than a thermal simulation.
- All engines draw from all tanks of their propellant; conveyor lines and staging come later.
