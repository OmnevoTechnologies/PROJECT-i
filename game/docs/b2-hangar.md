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
the open editor. Confirmed on the owner's laptop on Dec 7:

1. Plugins enabled (Edit > Plugins): **Unreal MCP** and **EditorToolset**. Not enabled: MCP Client
   Toolset, All Toolsets, and the other toolsets.
2. Start the server with the console command `ModelContextProtocol.StartServer`. It listens on
   `http://127.0.0.1:8000`. This must be run again each time the editor is reopened (or switch on
   Auto Start Server in Editor Preferences).
3. `ModelContextProtocol.GenerateClientConfig ClaudeCode` wrote
   `C:\Gameverse\PROJECT-i\game\.mcp.json`. A Claude Code session must be started in the `game`
   folder to pick it up.

The server is local only and has no password. Enable it only while working.

Epic's licence warning, printed when the server starts: data sent through this plugin to an AI
service is Licensed Technology under the UE EULA (section 6(e)), and the user must make sure the
AI provider does not train on it. The owner's Claude account is a Team plan (Omnevo Technologies).
Do PROJECT-i work under that account, not the personal free one.

A cloud session cannot do this work: the laptop (named SkyNet) lists the folder for Remote
Control but does not offer it to cloud sessions, as of Dec 7. Use a session that runs on the laptop.

## For the session that builds the hangar

- Before building, list the tools the Unreal MCP server offers and say which you will use.
- The first-person character and game mode already exist in C++ and compile. Do not rewrite them.
- Build in stages and stop after each for the owner to look: (1) level, floor, walls, roof and door
  opening; (2) build pad, stand-in rocket and player start; (3) lighting; (4) set the startup and
  default maps, save, and have the owner press Play.
- Take a screenshot of the viewport after each stage if a tool allows it, and show the owner.
- Save the level after each stage. Commit and push when a stage is confirmed. `.umap` files go
  through Git LFS (see `.gitattributes` at the repository root).
- Do not start B3. The owner has said it waits until after the hangar and until he says go.
- Update `../ROADMAP.md` (B2 status table) as stages are finished.
