# Ukraine Frontline 128: Bakhmut Sector (Hardcore PvPvE Conflict)

## What Is Included in This Build
- **Bakhmut City Terrain Integration (`65F173E7EA1B5A98`):** Pre-configured `Missions/Bakhmut_Frontline128_PvPvE.conf` and `ServerConfig/server_bakhmut_128_hc.json` targeting **Bakhmut City** (with zero hard code lock-in so you can swap to *South of Bakhmut* or *Serhiivka* in one line).
- **Urban Ruin & Posadka Treeline Detection:** `FindBakhmutTacticalSite()` automatically places UAV Pilot Nests, EW Jammers, CASEVAC casualties, and Separatist strongpoints inside ruined building cover or adjacent treeline belts rather than bare streets.
- **Fair, Shoot-Downable AI FPV Drones (`SCR_AutonomousFpvDroneComponent.c`):** Drones spawn at the active UAV Nest (never magically above your head), cruise at `17.5 m/s` with audible rotor buzz, lose lock if you duck inside a ruined building or dense tree cover, and can be shot out of the sky with anti-drone buckshot or rifles.
- **Anti-Spam Fairness Guardrails:** Built-in per-player 4-minute immunity cooldowns, 450m friendly base safe zones, 12-second open-field exposure threshold, and a global airborne cap of 3 drones across 128 players.

## Quick Workbench Setup (5 Minutes)
1. Subscribe to **Bakhmut City** (`65F173E7EA1B5A98`) in Arma Reforger Workshop (plus your preferred UA/RU faction & FPV drone packs such as WCS or FPVUR).
2. Open `UkraineFrontline128_Bakhmut/addon.gproj` in **Arma Reforger Tools**.
3. Open the Bakhmut Conflict world (or duplicate it into your addon), select `GameMode_Campaign`, and add **`SCR_UkrainePvPvEConflictComponent`**.
4. In the Inspector for `SCR_UkrainePvPvEConflictComponent`, assign your real `.et` prefabs to:
   - `m_sDefaultAnchorPrefab` (fortification/rubble composition)
   - `m_sDefaultObjectiveTargetPrefab` (destructible antenna/cache)
   - `m_sDefaultFpvDronePrefab` (attach `SCR_AutonomousFpvDroneComponent` + `RplComponent` + `SCR_DamageManagerComponent` to your drone `.et`)
   - `m_sDefaultSeparatistGroupPrefab` (hostile 3rd-party insurgent squad)
   - `m_sDefendWaypointPrefab` (`AIWaypoint_Defend.et`)
5. Press **F7** to compile and launch **Peer Tool** or **Play** to test!
