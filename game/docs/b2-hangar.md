# B2: the hangar (build brief)

What to build in the Unreal editor for step B2, written so any session can pick it up.
Status and decisions are in `../ROADMAP.md`.

## Goal

A tall high-bay assembly building the player can walk around in, sized for a rocket about 120 m
tall, blocked out with basic shapes. No art pass: that is B7.

## Sizes

These are design choices for the game, sized from the 120 m rocket. They are not copied from a
real building. Unreal units are centimetres: 1 m = 100 units.

| Item | Size (metres) | Notes |
| --- | --- | --- |
| Floor | 100 x 100 | Centred on the world origin, top surface at height 0 |
| Clear height inside | 150 | Leaves 30 m above a 120 m rocket for a crane |
| Walls | 2 thick | Four walls; the +X wall has the door opening |
| Door opening | 40 wide x 130 tall | In the +X wall, centred. Left open for now; doors that move come at B6 |
| Roof | 100 x 100, 2 thick | |
| Build pad | 20 across, 0.5 high | Centred on the origin, a different colour from the floor |
| Stand-in rocket | 9 across x 120 tall | A plain cylinder on the pad, to judge scale. Removed when B4 can build ships |
| Player start | 30 m from the pad on the -X side, facing the pad | |

## Level

- Map: `/Game/Maps/Hangar` (file `Content/Maps/Hangar.umap`), made from the Basic (empty) level.
- Set as both Editor Startup Map and Game Default Map in Project Settings > Maps & Modes.
- Game mode: `ProjectIHangarGameMode` (already the project default), which spawns
  `ProjectIFirstPersonCharacter`.

## Lighting

- One Directional Light (the sun) angled through the door opening, Sky Light, Sky Atmosphere,
  Exponential Height Fog, so the door shows daylight.
- Inside: a grid of Rect Lights or Point Lights under the roof, bright enough to see the floor.
  The room is 150 m tall, so their attenuation radius must be at least 160 m.
- Lumen is on in the project, so no light baking.

## Done when

1. Pressing Play starts the player on foot inside the hangar.
2. W A S D, mouse, Space and Shift work.
3. The player can walk to the pad, look up the full height of the stand-in rocket, and walk out
   through the door opening.
4. The owner has seen it and confirmed.

## How the editor is driven

Unreal 5.8's experimental Unreal MCP plugin lets a Claude session running on the same PC control
the open editor. Setup, as reported by third-party guides (not yet checked against Epic's page
"Unreal MCP in Unreal Editor"):

1. Edit > Plugins: enable Unreal MCP and its toolset plugins, then restart the editor.
2. Start the server: Editor Preferences > Auto Start Server, or console command
   `ModelContextProtocol.StartServer`. It listens on `http://127.0.0.1:8000/mcp`.
3. Console command `ModelContextProtocol.GenerateClientConfig` writes a `.mcp.json` for Claude
   Code, which must then be started from the folder holding that file.

The server is local only and has no password. Enable it only while working.
