# Ukraine Frontline 128 — Hardcore PvPvE Conflict Suite (Arma Reforger)

## Overview
**Ukraine Frontline 128** is a server-authoritative, 128-player Hardcore PvPvE Conflict modification for **Arma Reforger** (Enfusion Engine). It combines persistent two- or three-faction PvP frontline warfare with dynamic third-party separatist/insurgent (FIA) ambushes, treeline (*posadka*) strongpoints, active UAV/FPV kill-zone harassment, EW GPS spoofing, CASEVAC wounded extraction, downed ISR drone telemetry races, wide-open arsenals, custom tactical UI layouts, and persistent JSON player career tracking.

---

## Scope of Completed Work

### 1. Core Procedural PvPvE Conflict & Scalable AI Engine (`SCR_UkrainePvPvEConflictComponent.c`)
- **Three-Way Faction Hostility:** Supports interchangeable BLUFOR (UAF), OPFOR (AFRF), and third-party SEPARATISTS (FIA) hostile to both factions. Configurable via JSON for either PvPvE (2 playable factions + hostile AI separatists) or 3-way 42v42v44 PvPvE warfare.
- **Dynamic Player-Count AI Scaling:** Automatically scales concurrent grey-zone strongpoints and active AI caps based on real-time connected players (dense AI patrols during low-pop hours `<= 30` players, gracefully throttling down toward `128` players to keep dedicated server FPS at 30+).
- **Treeline (*Posadka*) & Concealment Detection:** Performs vertical raycasts to place fortifications under overhead tree canopies and evaluate whether players are exposed in open fields.
- **Active UAV / FPV Drone & Mortar Kill-Zone Harassment:** Active enemy UAV Pilot Nests scan open fields within 1,250m and dispatch incoming FPV strike drones or 82mm mortar rounds with a 3.5-second acoustic rotor warning (`RpcDo_FpvAcousticWarning`) so exposed infantry have a brief window to dive into tree cover or basements.

### 2. Tactical Objective Subsystems
- **CASEVAC Wounded Extraction (`SCR_UkraineCasevacManager.c`):** Spawns pinned, wounded soldiers inside contested dugouts or ruined basements with a 480-second bleed-out timer, signal smoke/strobes, and nearby separatist defenders. Squads must stabilize and evacuate the casualty to a friendly Conflict field hospital for a `+1,400` supply reward.
- **Downed ISR Drone "Black Box" Recovery (`SCR_UkraineIsrRecoveryManager.c`):** Drops crashed reconnaissance drones in no-man's-land with encrypted telemetry drives requiring a 45-second field download while both PvP teams and FIA fighters converge on the crash beacon.
- **Wide-Open Arsenals (`SCR_WideOpenArsenalManager.c`):** Removes rank locks and exposes cross-faction weapons, optics, thermals/NVGs, launchers, and medical supplies across Conflict supply depots and player-built FOBs.

### 3. Replicated Tactical Markers & EW GPS Spoofing (`SCR_UkraineTacticalMarkerSystem.c`)
- Syncs live contested grey-zone markers (UAV Nests, R-330Zh EW Jammers, Posadka Strongpoints, CASEVAC SOS beacons, and Downed ISR Crash Sites) across all 128 clients.
- Active EW Jammers apply realistic GPS coordinate drift (up to 240m) to map markers and trigger client-side screen interference until destroyed.

### 4. Custom UI Layouts & Upgraded Faction Selection Menu
- **Tactical Faction Selection Menu (`UkraineFactionSelect.layout` & `SCR_UkraineFactionSelectMenu.c`):** Upgraded `sas_faction_select`-style full-screen deployment terminal displaying live faction player counts, squad balance indicators, frontline sector status, weather/time-of-day briefing, and server rules before spawning.
- **CASEVAC Bleed-Out & Status HUD (`UkraineCasevacHUD.layout`):** Live countdown timer, casualty vitals bar, and extraction distance indicator for active CASEVAC missions.
- **R-330Zh EW Jamming Overlay (`UkraineEwJammerOverlay.layout`):** Dynamic signal-degradation and compass/GPS interference HUD overlay triggered when entering an active EW jammer radius.

### 5. Persistent Player Career & Squad Requisition Stats (`SCR_UkrainePersistenceManager.c`)
- Saves per-player career stats (kills, CASEVAC extractions, UAV nests destroyed, ISR black boxes recovered, and logistics supplies delivered) to `$profile:UkraineFrontline/PlayerStats/<UID>.json` with automatic periodic flushing and disconnect hooks.

### 6. 128-Slot Dedicated Server & JSON Configuration
- **`ServerConfig/server_128_hc.json`:** Ready-to-deploy 128-slot dedicated server config with first-person Hardcore enforced, BattlEye enabled, and tick-rate-safe AI limits.
- **`Configs/UkraineFrontline/frontline_128_config.json`:** Hot-reloadable JSON controlling faction keys, AI scaling curves, drone harassment timers, EW radii, supply rewards, and socket prefab pools.

---

## Installation & Workbench Setup Guide

1. **Import Addon:** Copy the `UkraineFrontline128/` folder into your Arma Reforger Addons directory and open `addon.gproj` in **Enfusion Workbench**.
2. **Compile Scripts:** Open Script Editor and press **F7** (`Compile All`) to verify zero warnings/errors across `Scripts/Game/`.
3. **Configure World (`GameMode_Campaign`):**
   - Open your Conflict world (e.g., Everon or custom map) inheriting from `Prefabs/MP/Modes/Conflict/GameMode_Campaign.et`.
   - Attach `SCR_UkrainePvPvEConflictComponent`, `SCR_UkraineCasevacManager`, `SCR_UkraineIsrRecoveryManager`, `SCR_UkraineTacticalMarkerSystem`, `SCR_WideOpenArsenalManager`, and `SCR_UkrainePersistenceManager` to the GameMode entity.
   - Assign `UI/layouts/UkraineFrontline/UkraineFactionSelect.layout`, `UkraineCasevacHUD.layout`, and `UkraineEwJammerOverlay.layout` to their respective component attributes.
4. **Configure Factions (`SCR_FactionManager`):**
   - Verify faction keys match `frontline_128_config.json` (`UAF`, `AFRF`, `FIA`) and leave cross-faction `Friendly Factions` arrays empty for full 3-way hostility.
5. **Deploy Dedicated Server:**
   - Launch `ArmaReforgerServer.exe -config ServerConfig/server_128_hc.json -profile ./ServerProfile -maxFPS 60`.
   - On first boot, the mod exports editable runtime configs to `$profile:UkraineFrontline/frontline_128_config.json`.
