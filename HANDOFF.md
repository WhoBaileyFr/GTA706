# GTA Little Mexico (GTA706) — Engineering Handoff

**Last updated:** December 29, 2026  
**Engine:** Unreal Engine 5.9 (macOS Apple Silicon / Windows compatible C++ project)  
**Repository:** https://github.com/WhoBaileyFr/GTA706 (`main`)  
**Public Launch Website:** https://gta706.pages.dev (Cloudflare Pages project `gta706`, currently Coming Soon)

---

## 1. Current State (What Works Right Now)
- **Compiles cleanly:** `GTA7Editor` builds with `Result: Succeeded` on Unreal Engine 5.9 (`Source/GTA7/`).
- **Real Environment Map (Soul: City):**
  - Default map (`GameDefaultMap` and `EditorStartupMap` in `Config/DefaultEngine.ini`) is set to `/Game/SoulCity/Maps/LV_Soul_Slum` (from Epic Games' free **Soul: City** Fab pack, `1.55 GB`, installed locally under `Content/SoulCity/`).
  - Because `LV_Soul_Slum`'s World Settings override the game mode to Soul: City's `MyGame`, the game must be launched with `?game=/Script/GTA7.GTA7GameMode` (already baked into `/Users/baileyjones/Desktop/GTA Little Mexico.app`).
  - When running in a Soul: City map, `LittleMexicoCity.cpp` automatically skips spawning the old procedural placeholder roads, buildings, poles, trees, and sky so Soul: City's real environment and lighting render unobstructed.
  - Bailey spawns at the map's `PlayerStart` snapped to ground, with Malik and 6 walking Mixamo locals (`Ch28`, `Ch33`, `Ch37`) placed on the street.
- **Character Rig (`BaileyCharacter.cpp`):**
  - Bailey currently uses the clean, full-color Mixamo `Ch28_nonPBR` skeletal mesh (`/Game/LittleMexico/Mixamo/Ch28_nonPBR/Ch28_nonPBR`) with `EmptyOverrideMaterials()` and matching `Ch28` `Idle`, `Walking`, `Running`, and `Jumping` animations (no bone twisting, feet grounded at Z offset `-92.5`, camera arm pulled back to `440`).
  - Unused `MetaHumanCharacter` and `MetaHumanSDK` plugins were removed from `GTA7.uproject` to keep memory usage low on 8 GB Macs.
- **GTA VI-Style UI & HUD (`GTA7HUD.h/.cpp`):**
  - Unified Title Screen and `ESC` Pause Menu (`Play Story` highlighted by default, mouse hover ignores stale pre-movement cursor positions, `Enter`/`W`/`S`/arrows work).
  - Frosted-glass minimap, 3-bar vitals (Health/Armor/Stamina), `$1,500` cash, ammo counter, subtitles, and 8-slot `Q` Weapon Wheel (92% dark backing, 8th slot labeled `COMBAT KNIFE`).

---

## 2. Known Issues & Next Steps for the Incoming Team
1. **Red Ridgeback Car Not Spawning in Soul: City:**
   - In `LV_Soul_Slum`, the clearance/flat-ground check around `PlayerStart` logs `SoulCity: no clear spot found for the Ridgeback`, so Bailey's red muscle car currently does not spawn on the Soul: City map.
   - **Fix:** Pick an explicit verified open street coordinate in `LV_Soul_Slum` (or widen the street search radius / relax the clearance box) so the Ridgeback spawns cleanly near Bailey and Malik.
2. **Story Mission Waypoints Still Use Old Procedural City Coordinates:**
   - The 15 story missions (`M01 Home Again`, etc.) still reference coordinates from the earlier procedural grid.
   - **Fix:** Remap mission waypoints, triggers, and NPC spawn coordinates to valid street locations inside `/Game/SoulCity/Maps/LV_Soul_Slum` (or whatever expanded city map the team builds).
3. **Custom Bailey Character (Optional Upgrade):**
   - A rigged Humanoit character (`Bailey_Humanoit.glb`, age 23, 6'1", dark beanie, charcoal hoodie + moto jacket, cargo jeans, high-tops) was imported locally to `/Game/LittleMexico/Characters/BaileyHumanoit/Fitted_body`, **but was deliberately disabled** because Humanoit's bind pose is an **A-pose** while Mixamo's animations are **T-pose**, causing severe bone twisting when bound directly to `Ch28_nonPBR_Skeleton`.
   - **Fix if using Humanoit Bailey:** Create a proper UE 5.9 **IK Rig + IK Retargeter** from `Ch28_nonPBR_Skeleton` to `Fitted_body`'s own skeleton instead of sharing the skeleton directly—or replace with an artist-built MetaHuman/custom character.
4. **First-Launch Visual Playtest After Shader Cache Completes:**
   - `LV_Soul_Slum` was compiling its one-time Metal textures and mesh distance fields on first launch when this handoff was written. Once those finish caching, do a full visual pass on lighting, Bailey's camera framing, collision volumes, and `Q` Weapon Wheel icons.
5. **Windows Packaging:**
   - All C++ code is standard UE 5.9 cross-platform C++; build and package a Windows 64-bit shipping build (`BuildCookRun -platform=Win64`) once the map, car spawn, and waypoints are finalized.

---

## 3. Local-Only Assets (Not in Git)
`Content/` and raw asset archives are `.gitignore`d to keep this repo clean and lightweight. To open the project with all assets on a new machine:
1. Open **Epic Games Launcher -> Fab** and add the free **Soul: City** pack by Epic Games into the `GTA7` project (`Content/SoulCity/`).
2. Copy the local `Content/LittleMexico/` folder from Bailey's MacBook Neo (`/Users/baileyjones/Documents/Unreal Projects/GTA7/Content/LittleMexico/`), which contains:
   - Mixamo rigged characters & animations (`Mixamo/Ch28_nonPBR`, `Ch33_nonPBR`, `Ch37_nonPBR` + `Anims/`)
   - Clean 3D vehicles & trees (`CleanModels/`)
   - CC0 ambientCG 2K PBR materials (`Materials/M_AAA_*`) and Poly Haven urban props (`AAAProps/`)
   - Disabled Humanoit Bailey import (`Characters/BaileyHumanoit/`)

---

## 4. Build & Run Commands (macOS)
```bash
# Compile GTA7Editor
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" \
  GTA7Editor Mac Development \
  -Project="$HOME/Documents/Unreal Projects/GTA7/GTA7.uproject" \
  -WaitMutex -FromMsBuild

# Launch directly into Soul: City with GTA7GameMode
"/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
  "$HOME/Documents/Unreal Projects/GTA7/GTA7.uproject" \
  "/Game/SoulCity/Maps/LV_Soul_Slum?game=/Script/GTA7.GTA7GameMode" \
  -game -ResX=1280 -ResY=720 -windowed
```
