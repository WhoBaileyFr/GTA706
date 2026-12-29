# GTA706 — GTA: Little Mexico (Unreal Engine 5.9)

Native **Unreal Engine 5.9 (C++)** open-world action prototype optimized for Apple Silicon (**MacBook Neo / A18 Pro / 8 GB RAM**) and cross-platform Windows builds.

## What Is Built & Working
- **15 Playable Story Missions (`M01`–`M15`, 67 objectives across Acts I–III)** in `Source/GTA7/GTA7GameMode.cpp`, starting with canonical **M01 ("Home Again")** featuring Bailey Jones (6'1", age 23) and Malik Brooks.
- **Third-Person Character & Combat (`Source/GTA7/BaileyCharacter.*`):** Instant 360° mouse/trackpad look, sprint, realistic jump, 4 weapons (`Glock 19`, `Micro SMG`, `Carbine Rifle`, `Tactical Shotgun`), holstered-until-aim weapon visibility, 4 outfits, and Mixamo locomotion hookup.
- **Drivable Vehicles (`Source/GTA7/GTA7Vehicle.*`):** Enter/exit (`F`), arcade-realistic handling, headlights, and 706 Garage repair + custom respray.
- **54-Lot Little Mexico 706 City & 5 Interactive Shops (`Source/GTA7/LittleMexicoCity.*`):** Ammu-706 Gun Store, 706 Drip Clothing, 706 Garage, Tacos El Rey, 706 Pharmacy, 20 animated pedestrians/locals, 29 Poly Haven CC0 photogrammetry urban props, and 5 ambientCG CC0 2K PBR materials (`M_AAA_*`).
- **GTA VI-Style UI (`Source/GTA7/GTA7HUD.*`):**
  - Unified dark charcoal-navy/white/Vice-pink **Title Screen** & **`ESC`/`Tab` Pause Menu**
  - **Full-Screen Interactive Map**
  - **Frosted-glass bottom-left GPS minimap** with glowing Vice-Pink route line & distance readout
  - **Top-left 3-bar vitals stack** (Pink Health, Cyan Armor, Purple Stamina)
  - **Interactive 8-slot `Q` Weapon Wheel** (`1`–`4` quick-equip + Medkit/Armor)

## Priority Handoff Checklist for Next Dev / Art Team
1. **Hero Character (Bailey Jones & Malik Brooks):** Replace the placeholder Mixamo `Ch28_nonPBR` mesh in `BaileyCharacter.cpp` with a custom **Unreal Engine MetaHuman** matching Bailey's canon look (6'1", short beard, black knit beanie, black/grey plaid flannel or jet-black streetwear fit, dark jeans, sneakers).
2. **City Architecture & Houses:** Replace procedural blockout storefronts (`SpawnStorefront` / `SpawnDistrictBuilding`) and removed procedural houses with a full **Fab / Quixel Megascans** urban environment kit assembled in the Unreal Editor with proper LODs & Lumen/Nanite budgeting.
3. **Weapon Rigging & Animations:** Replace single-node animation switching with a full **Animation Blueprint (AnimBP)** + IK hand sockets for 1-handed pistol and 2-handed rifle/shotgun aiming, firing, and car entry/exit.
4. **Audio & Voice Acting:** Wire ambient city audio, engine sounds, gunshots, and voice lines for M01–M15.

## Quick Start (macOS / Windows)
1. Open `GTA7.uproject` in **Unreal Engine 5.9**.
2. Compile the `GTA7Editor` C++ target (macOS: `Build.sh GTA7Editor Mac Development -Project="GTA7.uproject"`).
3. Press **Play** (or run `Build_Windows_Beta.bat` on Windows to package a standalone build).
