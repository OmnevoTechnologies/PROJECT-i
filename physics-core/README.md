# PROJECT-i physics core

The flight physics for PROJECT-i, as a standalone C++ library. It has no dependency on Unreal and
can be built and tested on any computer.

- Rules: `CLAUDE.md`
- Plan and status: `ROADMAP.md`
- Ship file format (the contract with the game): `docs/ship-format.md`

## What you need (Windows)

- **Visual Studio 2026** (or 2022 version 17.14 or later) with the "Desktop development with C++" or "Game development with C++"
  workload (this provides the compiler and CMake).
- **Git**.

Unreal Engine is *not* needed for this folder.

## Build and run the tests

Open "Developer PowerShell for VS" (from the Start menu), go to this folder, and run:

```
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Debug --output-on-failure
```

(`-C Debug` is needed on Windows and harmless elsewhere.)

Success looks like: `100% tests passed, 0 tests failed`.

For the detailed list of every check, run the test program directly:

- Windows: `build\Debug\physics_core_tests.exe`
- Linux or Mac: `./build/physics_core_tests`

## Fly a ship from the command line

The build also makes a small program that loads a ship file, flies it through a flight plan from
Earth's surface, and prints what happened:

- Windows: `build\Debug\physics_core_launch.exe examples\two-stage-test-ship.json examples\rise-pitch-cutoff.plan.json`
- Linux or Mac: `./build/physics_core_launch examples/two-stage-test-ship.json examples/rise-pitch-cutoff.plan.json`

Options:

| Option | What it does |
| --- | --- |
| `--every 20` | Print a table row every 20 seconds (default 10) |
| `--gust` | Add one random sideways gust at the nose |
| `--seed 7` | Choose the random seed for the gust and for sensor noise |
| `--record flight.jsonl` | Save the whole flight as a recording file |
| `--help` | Show the instructions |

To try your own ship or plan, copy one of the files in `examples/`, change the numbers in a text
editor, and give the tool your copy. The formats are described in `docs/`.
