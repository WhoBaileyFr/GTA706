# AGENTS.md — AI Coding Agent Guide for GTA Little Mexico (GTA706)

This repository contains the Unreal Engine 5.9 C++ source and configuration for **GTA Little Mexico** (`GTA7.uproject`). Read this file first before editing, building, or packaging.

## 1. Repository Layout
- `GTA7.uproject` — Unreal Engine 5.9 project descriptor (`Fab` plugin enabled; MetaHuman plugins intentionally removed).
- `Config/DefaultEngine.ini` — Default map (`/Game/SoulCity/Maps/LV_Soul_Slum`), 8 GB Mac stability rendering settings (FXAA, VSM off, Lumen off, VSync on, 60 FPS cap, 100% screen percentage, 1024 MB texture pool).
- `Config/DefaultGame.ini` — Packaging settings (`DirectoriesToAlwaysCook` includes `/Game/LittleMexico`).
- `Config/DefaultInput.ini` — Input axis config (`MouseX`/`MouseY` scaled by `0.07`).
- `Source/GTA7/`:
  - `BaileyCharacter.{h,cpp}` — Protagonist movement, third-person camera (`CameraBoom` + `FollowCamera`), macOS-safe mouse/trackpad 360° look, `BaileyFillLight` shadowless rim fill.
  - `GTA7GameMode.{h,cpp}` — Game states (`Title`, `Playing`, `Paused`), runtime rendering cvars, pause/input capture, Free Roam & Story mission state.
  - `GTA7HUD.{h,cpp}` — Title screen, pause menu, GTA VI-style HUD (minimap, vitals, cash/ammo, 8-slot weapon wheel with ammo persistence).
  - `GTA7Vehicle.{h,cpp}` — Drivable vehicles (acceleration/braking/steering curves, chase camera, safe exit clearance trace).
  - `LittleMexicoCity.{h,cpp}` — World builder. On Soul: City maps (`bSoulCityMap`), skips all procedural city geometry and only spawns cast/locals + `SoulCityCinematicPP` post-process + lighting/fog tuning.
- `HANDOFF.md` — Detailed engineering handoff notes.

## 2. Untracked Assets Required Locally (Not in Git)
`Content/`, `RawAssets/`, `LivingWorld/`, and `RealismPack/` are intentionally excluded from git. Before launching or packaging, download these free assets into the project folder:
1. **Soul: City** (Free on Fab / Epic Games Launcher) → `Content/SoulCity/`
2. **Mixamo Characters & Animations** (Free at mixamo.com: `Ch28_nonPBR`, `Ch33_nonPBR`, `Ch37_nonPBR` + `Idle`, `Walking`, `Running`, `Jumping`) → `Content/LittleMexico/Mixamo/`
3. **Optional CC0 Materials & Props** (ambientCG / Poly Haven) → `Content/LittleMexico/`

## 3. Build, Launch & Package Commands

### macOS (Apple Silicon, UE 5.9)
```bash
# Build Editor module
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" GTA7Editor Mac Development -Project="$PWD/GTA7.uproject" -WaitMutex -FromMsBuild

# Launch directly into Soul: City with GTA7GameMode (required because Soul: City overrides World Settings GameMode)
"/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PWD/GTA7.uproject" "/Game/SoulCity/Maps/LV_Soul_Slum?game=/Script/GTA7.GTA7GameMode" -game

# Package standalone Mac .app
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/GTA7.uproject" -noP4 -platform=Mac -clientconfig=Development -cook -allmaps -build -stage -pak -archive -archivedirectory="$PWD/Packaged/Mac"
```

### Windows (Win64, UE 5.9 + Visual Studio)
```bat
"C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" GTA7Editor Win64 Development -Project="%CD%\GTA7.uproject" -WaitMutex -FromMsBuild
"C:\Program Files\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\GTA7.uproject" -noP4 -platform=Win64 -clientconfig=Development -cook -allmaps -build -stage -pak -archive -archivedirectory="%CD%\Packaged\Win64"
```

## 4. Important Technical Gotchas Already Solved (Do Not Regress)
- **GameMode override on launch:** `LV_Soul_Slum` overrides World Settings to Soul: City's `MyGame`, so always launch with `?game=/Script/GTA7.GTA7GameMode`.
- **macOS camera look (`BaileyCharacter.cpp`):** `DefaultInput.ini` scales `MouseX`/`MouseY` by `0.07` (do not add a raw deadzone on scaled deltas). Camera look uses `GetInputMouseDelta` with a `FSlateApplication::Get().GetCursorPos()` fallback and drives `PC->SetControlRotation(CR)` directly (`+Pitch` = up, `-Pitch` = down). Do not use `PC->SetMouseLocation(ViewW/2, ViewH/2)` on macOS (breaks on Retina 2x displays).
- **8 GB Mac performance:** Keep Lumen off (`r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`), VSM off (`r.Shadow.Virtual.Enable=0`), FXAA on (`r.AntiAliasingMethod=1`), VSync on, 60 FPS cap, `r.Tonemapper.Sharpen=0.15`, `r.SSR.Quality=1`.
- **Soul: City NPC grounding (`LittleMexicoCity.cpp`):** Keep `TraceSoulGround` starting below alley ceilings (`+95 cm` / `+90 cm`) with tight Z tolerance (`65 cm`) so NPCs do not snap onto overhead beams/ceilings.
- **Soul: City post-process (`LittleMexicoCity.cpp`):** Keep `SoulCityCinematicPP->Priority = 100.f` so map volumes do not override brightness, `FilmToe`, or zero film grain.

## 5. Known Remaining Work
1. **Red Ridgeback 441 spawn in Soul: City:** `BuildSoulCityPopulation()` currently logs `"no clear spot found for the Ridgeback"` in tight alley offsets — pick a verified open street coordinate in `LV_Soul_Slum`.
2. **Story mission waypoints:** Remap mission trigger/waypoint coordinates from the legacy procedural city to valid `LV_Soul_Slum` locations.
3. **Standalone builds:** Package and upload standalone Mac (`.zip`) and Windows (`.zip`/`.exe`) builds to GitHub Releases for 1-click beta downloads.

## 6. Project & Branding Rules
- Keep all public-facing copy 100% fictional (`Little Mexico`, subtle `706` nods only; no real-world city/state names or personal handles).
- Target hardware baseline: 8 GB Apple Silicon MacBook Neo (60 FPS smooth, no overheating) plus Windows desktop.
