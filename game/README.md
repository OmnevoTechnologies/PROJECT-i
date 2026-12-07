# PROJECT-i game (Unreal Engine 5.8)

A real-physics space game: **Sol first, galaxy later**. Players design ships piece by piece, fly them
with real orbital mechanics, build up from Earth to a Moon base, and work as a community on warp
propulsion. Design work is collected by Adom, Omnevo's AI core.

Plan and status: `ROADMAP.md` (steps B1 to B7). Rules: `CLAUDE.md`.

All physics comes from the standalone physics core in `../physics-core`. The game never does its own
flight maths. The earlier embedded library, ShipCore, was removed at step B3 (Dec 7); its last
version is in commit `3371d69` if its engine equations are needed for the engine workbench.

## Layout

| Path | What it is |
| --- | --- |
| `ProjectI.uproject` | Unreal Engine 5.8 project |
| `Source/ProjectI/` | The game module: first-person character and the hangar game mode. |
| `Source/ProjectIPhysics/` | The link to the physics core: the unit and axis adapter, its tests, and the B3 test drop cube. |
| `Tools/BuildPhysicsCore.bat` | Builds the physics core library the game links. |
| `ThirdParty/PhysicsCore/` | The built library (not in git; made by the script above). |
| `Config/` | Engine, game and input settings. |
| `Content/` | Unreal assets: the Hangar level and its materials. |
| `docs/` | Build briefs for steps done in the editor (B2 hangar, B3 physics adapter). |

## Set up on a new Windows computer

1. Install **Unreal Engine 5.8** from the Epic Games Launcher, and **Visual Studio 2026** with the
   "Game development with C++" workload and the **MSVC v143 (14.44)** build tools component
   (Unreal 5.8 builds with 14.44).
2. Install Git LFS once: `git lfs install` (Unreal assets are stored with LFS).
3. Build the physics core library: run `Tools\BuildPhysicsCore.bat`. It should end with
   `SUCCESS`. Run it again whenever `../physics-core` changes.
4. Build the game, from PowerShell:
   `& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" ProjectIEditor Win64 Development "-Project=<full path>\ProjectI.uproject" -WaitMutex`
   (or right-click `ProjectI.uproject` > **Generate Visual Studio project files**, open the
   solution, choose **Development Editor** / **Win64** and build).
5. Double-click `ProjectI.uproject` to open the editor. It opens on the Hangar level.

The project lives outside `Documents\Unreal Projects`, so the Epic Launcher's "My Projects" list
does not show it. Open it from the `.uproject` file, a desktop shortcut to it, or the Launcher's
**Launch** > Project Browser > **Recent Projects** (after opening it once with **Browse**).

## Tests

- **Adapter tests**, in the editor: **Tools > Session Frontend > Automation**, tick **ProjectI**,
  **Start Tests**. Or headless:
  `UnrealEditor-Cmd.exe <path>\ProjectI.uproject -ExecCmds="Automation RunTests ProjectI.Physics; Quit" -unattended -nullrhi -nosplash -nosound`
- **Physics core tests** (no Unreal needed): see `../physics-core/README.md`.

## In the hangar

Press **Play**: you start on foot in the hangar (W A S D, mouse, Space to jump, Shift to run). An
orange cube 100 m up beside the pad falls under the physics core's gravity, with time, height and
speed shown at the top left. It is the B3 test and goes when ship building arrives.
