# PROJECT-i physics core

The flight physics for PROJECT-i, as a standalone C++ library. It has no dependency on Unreal and
can be built and tested on any computer.

- Rules: `CLAUDE.md`
- Plan and status: `ROADMAP.md`
- Ship file format (the contract with the game): `docs/ship-format.md`

## What you need (Windows)

- **Visual Studio 2022** with the "Desktop development with C++" or "Game development with C++"
  workload (this provides the compiler and CMake).
- **Git**.

Unreal Engine is *not* needed for this folder.

## Build and run the tests

Open "Developer PowerShell for VS 2022", go to this folder, and run:

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Success looks like: `100% tests passed, 0 tests failed`.

For the detailed list of every check, run the test program directly:

- Windows: `build\Debug\physics_core_tests.exe`
- Linux or Mac: `./build/physics_core_tests`
