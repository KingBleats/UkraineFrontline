# Ukraine Frontline 128 — Ultimate PvPvE Conflict Suite

## Groundbreaking Features Included
1. **Interchangeable 3-Way Factions via JSON (`m_aFactions`):**
   - Swap `US` / `USSR` / `FIA` for any Workshop faction keys (`UAF`, `AFRF`, `NATO`, `WAGNER`, `SEPARATISTS`) directly inside `$profile:UkrainePvPvE/frontline_128_config.json`.
   - Toggle `"m_bPlayable": true` on the 3rd faction to turn the server into a **3-way 42v42v44 PvPvE war**, or keep it `false` for AI Separatists hostile to both PvP teams.
2. **Wide-Open Arsenals (`SCR_WideOpenArsenalManager.c`):**
   - Unlocks all rifles, optics, suppressors, thermals, launchers, and cross-faction gear at every Conflict supply depot with **zero rank gates**.
3. **Custom Replicated Tactical Map Markers + EW GPS Drift (`SCR_UkraineTacticalMarkerSystem.c`):**
   - Syncs live grey-zone objectives (UAV Nests, EW Jammers, Posadka Strongpoints, Downed ISR Drones) across all 128 clients.
   - Entering an active **R-330Zh EW Jammer** 900m radius causes tactical map markers to jitter/drift by up to 240m until a squad hunts down and destroys the jammer mast.
4. **Acoustic FPV Drone / Mortar Kill-Zone Warnings (`RpcDo_FpvAcousticWarning`):**
   - Active UAV Nests scan open fields within 1,250m. Players caught outside tree canopy or building roofs receive a 3.5-second high-pitched FPV rotor acoustic warning to dive into cover before impact.
5. **128-Slot Server Tick Protection:**
   - Dynamically throttles procedural site spawning if active AI count approaches `m_iGlobalAiCap` (145) to preserve 30+ Server FPS at full 128-player capacity.
