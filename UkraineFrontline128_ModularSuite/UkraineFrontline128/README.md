# Ukraine Frontline 128 — Modular, Zero-Dependency PvPvE Conflict Suite

## Overview
This addon is built to be **100% dependency-free** (requiring only vanilla Arma Reforger core `58D0FB3206B6F859`) while seamlessly adapting to **any Workshop mod collection** you load on your server (WCS, RHS, FPVUR, or pure Vanilla).

Every gameplay feature—including **Drone Bases**, **Drone/Mortar Harassment**, **EW Jamming**, **CASEVAC Wounded Extraction**, **Downed ISR Drone Recovery**, **Treeline Strongpoints**, and **Wide-Open Arsenals**—can be toggled **ON or OFF** in seconds via the in-game **Admin Parameter Box** or `$profile:UkrainePvPvE/frontline_128_config.json`.

## Key Features
1. **Zero Hard Mod Dependencies:** Safe fallback resolution (`SCR_UkraineModularConfig.ResolveSafePrefab`) automatically falls back to vanilla Arma Reforger assets if an optional mod GUID is blank or unloaded—preventing server startup crashes when switching modlists.
2. **Simple Admin Toggle Switches:**
   * `m_bEnableDroneBases` — Turn enemy UAV/FPV pilot nests ON or OFF.
   * `m_bEnableDroneHarassment` — Turn open-field drone/mortar strikes ON or OFF.
   * `m_bEnableEwJamming` — Turn EW jammer stations ON or OFF.
   * `m_bEnableCasevacMissions` — Turn wounded extraction missions ON or OFF.
   * `m_bEnableIsrCrashMissions` — Turn downed recon drone crash sites ON or OFF.
   * `m_bEnableTreelineStrongpoints` — Turn 3rd-party separatist treeline bases ON or OFF.
   * `m_bEnableWideOpenArsenals` — Turn rank-unlocked cross-faction arsenals ON or OFF.
   * `m_bEnableDynamicAiScaling` — Automatically throttle AI counts as player count approaches 128.
3. **Interchangeable Factions:** Swap `BLUFOR`, `OPFOR`, and `3rd Faction` keys (`US`, `USSR`, `FIA`, or any mod faction key) directly in the Parameter Box without editing code.

## Setup Instructions
1. Open **Arma Reforger Tools -> Workbench** and add `UkraineFrontline128/` as an existing project.
2. Compile scripts (`F7` in Script Editor).
3. Attach `SCR_UkrainePvPvEConflictComponent` to your `GameMode_Campaign` entity.
4. Launch your 128-player dedicated server with `ServerConfig/server_128_hc.json` and log in as `#login <admin_password>` to configure all toggles live.
