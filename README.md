# Caza el Cielo ("Hunt the Sky")

> **CSC317 — 3D Computer Graphics Course Project**  
> A real-time 3D tactical action shooter and indoor precision shooting arena built in **Unreal Engine 5.8 (C++17)** featuring **Nanite**, **Lumen**, **45 IK-retargeted character animations**, **15 autonomous kamikaze sky drones**, a **30-second moving-target range challenge**, **persistent Save/Load progression**, and **5-tier live Graphics Quality controls**.

---

## Team Members

| # | Student Name | Student ID | GitHub |
| :-: | :--- | :---: | :--- |
| 1 | **Ali Ahmed Mohamed** | `320240162` | [@AliAhmed162](https://github.com/AliAhmed162) |
| 2 | **Hamza Ahmad Samir** | `320240142` | [@HamzaCodes-1](https://github.com/HamzaCodes-1) |

---

## Key Features

- **Dual 3D World & AABB Safe Zone:** Outdoor steampunk village (*Scrapopolis*) seamlessly connected to an embedded *Indoor Shooting Range* room that acts as an Axis-Aligned Bounding Box (AABB) Safe Zone (`+10 HP/s` regeneration and drone attack immunity).
- **8 Pickable Firearms & Hand-Locked Ballistics:** Assault rifles (`30 rds`, 3-shot drone), suppressed carbine (`20 rds`), SMG (`25 rds`), pistols (`7 rds`, 1-shot drone), and combat shotgun (`6 pellets`) resting flat on the desk with pulsing highlight lights, 3D-to-2D projected `[E]` prompts, bone-locked `hand_r` attachment, cone-spread hitscan raycasting, tracers, recoil, and reload-while-running.
- **45 IK-Retargeted Character Animations & Mobility:** Native *Military Mercenary Bandit* (`SK_Bandit`) unarmed movement paired with IK-retargeted 4-way armed strafing, single jump, **Tactical Slide & Shoot (`Ctrl` / `C`)**, Dodge Roll (`Q`), Vault (`B`), and Melee (`X`).
- **Dynamic Camera System:** Mouse-controlled 3rd-person spring-arm camera, smooth pulled-back top-right over-the-shoulder ADS zoom (`RMB` with arm-length, offset, and weapon-specific FOV interpolation), slide camera dip, and instant 1st/3rd-person toggle (`V`).
- **30-Second Moving-Target Shooting Range Challenge:** Conflict-free `[F]` challenge trigger and `[G]` static target distance cycling (`5m / 10m / 15m`), smooth depth/lateral target motion, geometric **Headshot (+250 pts)** vs. **Body (+100 pts)** bounding-box hit detection, live accuracy tracking, and a 10-second fade-out top-right Results Card.
- **15 Autonomous Kamikaze Sky Drones & Scaling Difficulty:** Distributed across Close, Middle, and Far polar sky bands with banking flight physics and endless auto-respawn. Drones halt for a 2.0-second red-beacon/siren warning before diving (`-15 HP` blast outdoors), with attack rate, dive speed, and simultaneous attackers scaling up every 10 downed drones.
- **Start Menu, Pause Menu & Save/Load System:** Native Unreal Slate menus (`P` / `Esc` in-game, SFX-only audio), automatic & manual `USaveGame` progress saving (persisting reached Drone Difficulty Level, kill streak, health, and equipped weapon), and instant load/respawn into your saved state.
- **5-Tier Live Graphics Quality Settings (Nanite Enabled):** Instant runtime switching across **Very Low**, **Low**, **Medium**, **High**, and **Ultra** via `UGameUserSettings` and crash-safe CVars (adjusting internal render scale `50%–100%`, texture mip-map LOD bias & streaming pool `256 MB–4096 MB`, Nanite `MaxPixelsPerEdge`, Lumen GI/Reflections, Virtual Shadow Maps, volumetric fog, AO, and view distance), plus V-Sync and live FPS telemetry.

---

## Repository Structure

```text
Caza-el-Cielo/
├── demo-1/                                  # Milestone 1 — Core world, weapons, character & endless sky drones (C++ & Config)
├── demo-2/                                  # Milestone 2 — IK animations, Tactical Slide, ADS, Safe Zone, Range Challenge & HUD
├── demo-3.1-finito/                         # Final Game  — Start/Pause Menu, 5-Tier Graphics + Nanite, Save/Load & Kamikaze Drones
├── Shooting Arena - Project Proposal (1).pdf
├── LICENSE                                  # Proprietary — All Rights Reserved (Author & Third-Party Asset Protection)
└── README.md
```

> **Where are the heavy 3D assets (`Content/`) and packaged `.exe`?**  
> Because Unreal Engine `.uasset` and `.ucas` files exceed GitHub's 100 MB raw Git commit limit (and third-party Fab assets are protected under our license), all **full Unreal Engine project archives** and **ready-to-play standalone Windows `.exe` builds** are hosted under [**GitHub Releases**](https://github.com/AliAhmed162/Caza-el-Cielo/releases).

---

## How to Run the Game

### Option 1 — Play Immediately (Standalone Windows `.exe` — Recommended)
No Unreal Engine installation required!
1. Open the [**Releases**](https://github.com/AliAhmed162/Caza-el-Cielo/releases) page and select the latest release (**`v3.1-final` — Demo 3.1 Finito**).
2. Download **`demo 3.1 finito exe.rar`** (`~975 MB`).
3. Extract the archive with WinRAR (or 7-Zip).
4. Open the extracted `Windows/` folder and double-click **`MyProject.exe`**.
5. On the Start Menu, adjust your graphics tier under **Graphics & Settings** (`Very Low` through `Ultra`) if desired, then click **Start New Game** (or **Load & Continue Saved Game** once you have saved progress).

**Minimum System Requirements (Windows):**
- **OS:** Windows 10 / 11 (64-bit)
- **GPU:** DirectX 12 SM6-capable GPU (e.g., GTX 1650 / RTX 2060+ recommended; use **Very Low / Low** preset for integrated or older GPUs)
- **RAM:** 8 GB minimum (16 GB recommended)

---

### Option 2 — Open & Build from Source (Unreal Engine 5.8)
1. Install **Unreal Engine 5.8** (via Epic Games Launcher) and **Visual Studio 2022 / Build Tools** with the **Desktop development with C++** workload and **Windows 10/11 SDK**.
2. Download the full UE 5.8 project volumes (**`Caza-el-Cielo-demo-3.1-finito-FULL-UE.part1.rar`** and **`.part2.rar`**) from [**Releases**](https://github.com/AliAhmed162/Caza-el-Cielo/releases) into the same folder.
3. Right-click **`part1.rar`** -> **Extract Here** (WinRAR automatically merges both parts into the complete `demo 3.1 finito/` folder, including all `Content/` assets, `Config/`, `Source/`, and pre-built `Binaries/`).
4. Double-click **`MyProject.uproject`** to open the project directly in Unreal Engine 5.8.
5. *(Optional — Rebuild C++ manually):* Right-click `MyProject.uproject` -> **Generate Visual Studio project files**, open the `.sln`, select `Development Editor` / `Win64`, and build — or compile directly via UnrealBuildTool:
   ```powershell
   & "<UE_5.8_PATH>\Engine\Build\BatchFiles\Build.bat" MyProjectEditor Win64 Development -Project="<PATH>\demo 3.1 finito\MyProject.uproject" -WaitMutex
   ```
6. Press **Play (Alt + P)** in Unreal Editor to play live (use **`P`** inside Editor PIE or **`Esc` / `P`** in standalone builds to open the Pause & Save Menu).

---

## Controls

| Key / Input | Action |
| :--- | :--- |
| **`W A S D` / Arrows** | Move / 4-Way Armed Strafe |
| **`Mouse`** | Camera Look & Aim |
| **`Left Click (LMB)`** | Fire Weapon (works while sliding!) |
| **`Right Click (RMB)`** | Over-the-Shoulder Tactical ADS Zoom |
| **`E`** | Equip Focused Desk Weapon |
| **`R`** | Reload Magazine (supports running reload) |
| **`Space`** | Jump |
| **`Left Shift`** | Sprint |
| **`Left Ctrl` / `C`** | Tactical Slide (can shoot mid-slide) |
| **`Q` / `B` / `X`** | Combat Dodge Roll / Vault Hop / Melee Strike |
| **`F`** | Start 30-Second Moving-Target Shooting Range Challenge |
| **`G`** | Cycle Static Target Distance (`5m / 10m / 15m`) |
| **`V`** | Toggle 3rd-Person / 1st-Person Camera |
| **`K`** | Toggle In-Game Controls & Animations Side Panel |
| **`P` / `Esc`** | Pause Menu, Save/Load Progress & 5-Tier Graphics Settings |

---

## C++ Architecture & Graphics Techniques

| Source File (`demo-3.1-finito/Source/MyProject/`) | Graphics & Gameplay Role |
| :--- | :--- |
| `MercenaryCharacter.h/.cpp` | Spring-arm perspective camera & FOV interpolation, hand-socket weapon attachment, cone-spread raycasting (`LineTraceSingleByChannel`), 4-way dot-product IK animation state machine, slide/roll/vault/melee, health & respawn. |
| `MercenaryHUD.h/.cpp` | Procedural `UCanvas` frosted-glass FUI HUD, 3D-to-2D world projection (`ProjectWorldLocationToScreen`) for `[E]` prompts, dynamic crosshair, hitmarkers, timers, alerts, live FPS pill & `[K]` overlay. |
| `CazaMenuWidget.h/.cpp` | Native Unreal Slate (`SCompoundWidget`) Start, Pause, and Settings menus with real-time FPS telemetry and SFX-only interaction feedback. |
| `CazaSaveGame.h/.cpp` | `USaveGame` progress/settings persistence and crash-safe 5-tier graphics scalability controller (`UGameUserSettings` + guarded Nanite, Lumen, Texture Mip/Pool & Resolution Scale CVars). |
| `ShootingRangeManager.h/.cpp` | 3D AABB Safe Zone bounds, legacy `[E]` conflict removal, constant-velocity 3D target translation (`VInterpConstantTo`), and bounding-box Headshot vs. Body hit classification. |
| `SkyDroneActor.h/.cpp` & `SkyDroneSpawner.h/.cpp` | Polar-to-Cartesian sky sector sampling, banking roll/pitch flight math, emissive dynamic material beacons, Niagara dissolve & Cascade explosions, 3-state Kamikaze FSM, and scaling difficulty. |
| `WeaponTypes.h` & `WeaponPickupActor.h/.cpp` | Data-driven catalog for all 8 firearms, per-axis flat desk rotation transforms, and pulsing spotlight focus highlighting. |

---

## License & Rights Notice

**Proprietary — All Rights Reserved.**  
Copyright &copy; 2026 **Ali Ahmed** (`320240162@ejust.edu.eg` | `aliahmed1620062@gmail.com`).  
This repository is published strictly for **academic course evaluation and portfolio demonstration** and is **NOT open source** and **NOT free to copy, redistribute, or reuse**. All third-party Unreal Engine / Fab assets remain the sole property of their respective creators. See [`LICENSE`](LICENSE) for full terms.
