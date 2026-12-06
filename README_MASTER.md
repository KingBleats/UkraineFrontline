# UKRAINE FRONTLINE 128: HARDCORE PvPvE CONFLICT (MASTER BUILD)

## 1. Consolidated Scope of Work
This master package unifies every subsystem into a **single dependency-free Arma Reforger addon**:
- **3-Way Interchangeable PvPvE Factions (`SCR_UkraineModularConfig.c`):** Run BLUFOR vs. OPFOR with a hostile 3rd-party Separatist AI militia holding grey-zone treelines, or flip `m_bSeparatistPlayable` to `true` for 3-way PvPvE warfare.
- **Shoot-Downable Kinematic AI FPV Drones (`SCR_AutonomousFpvDroneComponent.c`):** Launches physical drones from active UAV Pilot Nests toward players lingering in open fields, breaks lock if players duck under tree canopy or roofs, and detonates mid-air when shot down with anti-drone buckshot or rifles.
- **Anti-Spam Fairness Guardrails (`SCR_UkrainePvPvEConflictComponent.c`):** Built-in 4-minute per-player immunity cooldowns, 450m friendly base safe zones, a 12-second open-field exposure trigger, and a global server cap of 3 airborne drones.
- **Modular On/Off Switches & Live Admin Parameter Box (`SCR_UkraineAdminParamMenu.c`):** Toggle Drone Bases, Drone Harassment, EW Jamming, CASEVAC Missions, Downed ISR Drones, Treeline Strongpoints, and 128-Player Dynamic AI Scaling independently, or switch between **Fair** and **Brutal** presets in-game.
- **Bakhmut 128-Slot Dedicated Server & Mission Configs (`Bakhmut_Frontline128_PvPvE.conf`, `server_bakhmut_128_hc.json`).**

## 2. Quick Workbench Setup (5 Steps)
1. Extract `UkraineFrontline128_Master` and open `addon.gproj` in **Arma Reforger Tools**.
2. Press **F7** in Script Editor to verify script compilation.
3. Open your Conflict world (e.g., Bakhmut Conflict), select `GameMode_Campaign`, and add **`SCR_UkrainePvPvEConflictComponent`** in the Inspector.
4. Use **Copy Resource Name** in the Resource Browser to assign your fallback `.et` prefabs (`m_sFallbackAnchorPrefab`, `m_sFallbackTargetPrefab`, `m_sFallbackSeparatistGroup`, `m_sFallbackFpvPrefab`, `m_sDefendWaypointPrefab`) or leave custom mod GUIDs inside `$profile:UkrainePvPvE/frontline_128_config.json`.
5. Build your `.layout` widgets in Layout Editor matching the IDs in `SCR_UkraineAdminParamMenu.c` (`Btn_JoinBlufor`, `Btn_JoinOpfor`, `Btn_JoinSeparatist`, `AdminParamPanel`, `Chk_DroneBases`, `Slider_MaxDrones`, etc.) and click **Workshop -> Publish**.
