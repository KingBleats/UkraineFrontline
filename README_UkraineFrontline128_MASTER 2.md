# UKRAINE FRONTLINE 128: HARDCORE PvPvE CONFLICT (MASTER ARCHITECTURE & FILE GUIDE)
**128-Player Dynamic Frontlines | Shoot-Downable AI FPV Drones | 3-Way PvPvE | CASEVAC & EW Warfare**

---

## 1. IMPORTANT: HOW ALL THE FILES FIT TOGETHER (READ THIS FIRST!)

If you noticed earlier zip files or standalone scripts having different sizes or looking like separate pieces, **here is why and how they fit together:**

1. **You only use ONE master addon folder (`UkraineFrontline128/`).** Earlier zips were incremental snapshots as we added new features (Admin Box -> Modular Switches -> Fairness Dials -> Bakhmut Config). **Do not load multiple versions of the mod at the same time**, or Workbench will throw duplicate class compile errors.
2. **Why there is "only 1 file of each file type" in each folder:** That is standard **Arma Reforger (Enfusion Engine)** mod architecture! Unlike older games where everything lives in one giant script, Enfusion requires specific file extensions to live in specific subfolders so the engine knows how to load them:
   * `addon.gproj` (Root folder) — The master project file you open in Arma Reforger Tools.
   * `Scripts/Game/GameMode/*.c` — **Enforce Script files (`.c`)**. Each `.c` file handles one clean subsystem (Main Loop, Config, FPV Drone Flight, CASEVAC, ISR Recovery, Markers, Admin Menu, Persistence). Enfusion automatically compiles every `.c` file inside `Scripts/Game/` together into one unified game module when you press **F7**.
   * `Configs/UkrainePvPvE/*.json` — **Server & Admin Rules (`.json`)**. Live parameters read/written at runtime without recompiling.
   * `Missions/*.conf` — **Scenario Header (`.conf`)**. Registers the mission in the server/host mission browser.
   * `Prefabs/Compositions/*.et` — **Entity Prefabs (`.et`)**. Ground-snapping socket anchors and drone/objective entities.
   * `UI/Layouts/*.layout` — **Workbench UI Layouts (`.layout`)**. Visual widgets for the Faction Select Terminal, Admin Parameter Box, CASEVAC HUD, and EW Jammer overlay.
   * `ServerConfig/*.json` — **Dedicated Server Config (`.json`)**. Goes on your dedicated server host (not inside the published Workshop mod) to configure 128 slots, BattlEye, and AI caps.

---

## 2. COMPLETE SYSTEM ARCHITECTURE (ALL FEATURES BUILT)

### A. Core 3-Way PvPvE Conflict Engine (`SCR_UkrainePvPvEConflictComponent.c`)
* **Interchangeable 3-Way Factions:** Run **BLUFOR** (Ukraine UAF) vs. **OPFOR** (Russia AFRF) while hostile **3rd-Party Separatists** hold fortified grey-zone positions and attack both sides on sight. Flip one toggle (`m_bThirdFactionPlayable`) in the Admin Parameter Box to make the 3rd faction playable for **3-way 42v42v44 warfare**.
* **Urban Rubble & Treeline (*Posadka*) Site Generator:** Scans contested zones between Conflict bases using overhead raycasts (`HasOverheadConcealment`) so strongpoints, UAV nests, and mortar pits spawn hidden inside forest belts or building ruins rather than exposed open streets.
* **128-Player Dynamic AI Scaling:** Monitors live player count and automatically throttles active AI garrisons and concurrent grey-zone sites as the server fills toward 128 players—keeping server tick rates locked at 30+ FPS.

### B. Shoot-Downable Kinematic AI FPV Drones (`SCR_AutonomousFpvDroneComponent.c`)
* **True Horizon Launch & Trajectory:** Instead of spawning unfairly overhead, drones launch from the **active UAV Pilot Nest's coordinates**, climb to cruising altitude (`42m`), fly toward spotted targets at tunable speed (`17.5 m/s`), and enter a terminal dive in the final `65m`.
* **Full Player Counterplay:**
  * **Acoustic Warning:** Emits rotor audio on approach so squads hear the buzz and react.
  * **Cover Breaks Lock:** Ducking inside a basement, building, or thick tree canopy breaks live tracking and causes tree branches/roofs to intercept the drone.
  * **Shoot-Downable:** Hooked to `SCR_DamageManagerComponent` so 12-gauge anti-drone buckshot or rifle fire destroys the drone in mid-air before impact.

### C. Anti-Spam Fairness Guardrails & Presets (`SCR_UkraineModularConfig.c`)
Prevents drone harassment from ever becoming unplayable spawn-camping:
* **Global Airborne Cap (`m_iMaxConcurrentDrones = 3`):** Never allows more than 3 AI FPVs in the sky simultaneously across all 128 players.
* **Per-Player Immunity Cooldown (`m_fPerPlayerCooldownSec = 240s`):** Grants 4 minutes of immunity after a player/squad is targeted.
* **Open-Field Exposure Timer (`m_fOpenExposureTriggerSec = 12s`):** Only triggers a launch if a player lingers in open ground without overhead cover for 12+ continuous seconds.
* **Friendly Base Safe Zones (`m_fBaseSafeZoneRadius = 450m`):** Protects Main Operating Bases and spawn depots from drone/mortar strikes.
* **One-Click Admin Presets:** Flip instantly between **Fair Balance** and **Brutal Realism** inside the Admin Parameter Box.

### D. Tactical Grey-Zone Objectives & Electronic Warfare
* **CASEVAC Wounded Extraction (`SCR_UkraineCasevacManager.c`):** Spawns pinned casualties in contested ruins/treelines with active bleed-out timers (`480s`), smoke/strobe beacons, and HUD alerts. Stabilize and extract them to a friendly Conflict field hospital for `+1,400` supplies.
* **Downed ISR Drone "Black Box" Races (`SCR_UkraineIsrRecoveryManager.c`):** Drops crashed recon drones in no-man's-land; squads must defend a 45-second encrypted telemetry download against rival players and Separatist ambushes.
* **R-330Zh EW Jamming & GPS Spoofing (`SCR_UkraineTacticalMarkerSystem.c`):** Active jammer stations replicate map markers across all 128 clients with live GPS coordinate drift (up to `240m`) and screen static until destroyed.

### E. Admin-Friendly Modular Controls, Menus & Persistence
* **100% Zero-Dependency Modular Design:** Relies only on vanilla Arma Reforger core (`58D0FB3206B6F859`). Swap in **WCS**, **RHS**, or **FPVUR** prefabs by pasting GUIDs into the Admin Box or JSON—if an optional mod isn't loaded, `ResolveSafePrefab()` falls back to vanilla safely.
* **In-Game Admin Parameter Box (`SCR_UkraineAdminParamMenu.c`):** Logged-in server admins can toggle individual modules **ON/OFF** (`Drone Bases`, `Drone Harassment`, `EW Jamming`, `CASEVAC`, `ISR Crash`, `Treeline Strongpoints`, `Wide-Open Arsenals`, `Dynamic AI Scaling`), edit faction keys, tune fairness dials, and save live to `$profile:UkrainePvPvE/frontline_128_config.json`.
* **Upgraded Faction Deployment Terminal & Career Stats (`SCR_UkraineFactionSelectMenu.c`, `SCR_UkrainePersistenceManager.c`):** Clean 3-column deployment UI and per-UID JSON tracking for kills, CASEVAC rescues, and destroyed jammer sites.

---

## 3. FOLDER TREE (HOW YOUR SINGLE PROJECT SHOULD LOOK)

```text
UkraineFrontline128/
├── addon.gproj
├── README_UkraineFrontline128_MASTER.md
├── Configs/
│   └── UkrainePvPvE/
│       └── frontline_128_config.json
├── Missions/
│   └── Bakhmut_Frontline128_PvPvE.conf
├── Prefabs/
│   └── Compositions/
│       ├── Ukraine_Posadka_Anchor.et
│       └── Ukraine_AI_FPV_Drone.et
├── Scripts/
│   └── Game/
│       └── GameMode/
│           ├── SCR_UkraineModularConfig.c
│           ├── SCR_UkrainePvPvEConflictComponent.c
│           ├── SCR_AutonomousFpvDroneComponent.c
│           ├── SCR_UkraineCasevacManager.c
│           ├── SCR_UkraineIsrRecoveryManager.c
│           ├── SCR_UkraineTacticalMarkerSystem.c
│           ├── SCR_WideOpenArsenalManager.c
│           ├── SCR_UkraineFactionSelectMenu.c
│           ├── SCR_UkraineAdminParamMenu.c
│           └── SCR_UkrainePersistenceManager.c
├── UI/
│   └── Layouts/
│       ├── UkraineFactionSelect.layout
│       ├── UkraineCasevacHUD.layout
│       └── UkraineEwJammerOverlay.layout
└── ServerConfig/
    └── server_bakhmut_128_hc.json
```

---

## 4. QUICK WORKBENCH & DEPLOYMENT CHECKLIST

1. **Use Only One Addon Folder:** Keep only the latest `UkraineFrontline128` folder in your Workbench Projects list.
2. **Compile Scripts (`F7`):** Open `addon.gproj` in **Arma Reforger Tools**, open Script Editor, and press **F7** to verify all `.c` files compile together cleanly.
3. **Verify Real GUIDs:** Use **Right-Click -> Copy Resource Name** in Workbench's Resource Browser to confirm your `.et` prefab GUIDs (waypoints, FIA fireteams, drone mesh, explosion effect) match your loaded Workshop mods.
4. **Attach to Conflict World:** Open your target Conflict `.ent` world (e.g., Bakhmut Conflict), select `GameMode_Campaign`, add `SCR_UkrainePvPvEConflictComponent`, and save (`Ctrl + S`).
5. **Publish & Host:** Click **Workshop -> Publish** in Workbench, then launch your dedicated server with `server_bakhmut_128_hc.json` and tune live settings anytime via the in-game **Admin Parameter Settings** button.
