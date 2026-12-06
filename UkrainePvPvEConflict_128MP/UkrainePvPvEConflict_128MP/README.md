# Ukraine War 128-Slot Hardcore PvPvE Conflict (Arma Reforger)

Complete multiplayer-ready addon + dedicated server JSON package for running a **128-player Hardcore PvPvE Conflict** scenario featuring:
- **128-Slot Dedicated Server Config (`ServerConfig/server_128_hc.json`):** Pre-configured with `maxPlayers: 128`, `disableThirdPerson: true`, BattlEye, cross-platform support, and server-FPS-safe `aiLimit: 140`.
- **Hot-Reloadable Gameplay Rules JSON (`Configs/UkrainePvPvE/ukraine_pvpve_rules.json`):** Automatically exports to `$profile:UkrainePvPvE/ukraine_pvpve_rules.json` on first server launch so server admins can adjust AI budgets, supply rewards, UAV radius, EW jamming radius, and prefab pools without recompiling `.gproj` files.
- **Three-Way PvPvE Hostility:** Enforces hostility between **FIA Separatists** and both playable PvP factions (**BLUFOR** and **OPFOR**).
- **Kill-Zone UAV/FPV & Mortar Harassment + Client-Replicated EW Jamming (`[RplProp]`):** Active UAV Nests target players exposed without overhead canopy/roof cover, while active EW Jammers replicate to all 128 clients and trigger localized interference warnings.

## Installation & Dedicated Server Setup
1. Open **Arma Reforger Tools -> Workbench** and load `UkrainePvPvEConflict_128MP/addon.gproj`.
2. Open `Worlds/MP/CTI_Campaign_Eden.ent` (or your custom Conflict world), select `GameMode_Campaign`, and attach **`SCR_UkrainePvPvEConflictComponent`**.
3. Publish/build the addon and place the addon ID (`6A8F4C219D3B5E10`) into your dedicated server's `mods` folder.
4. Launch your dedicated server with `-config ServerConfig/server_128_hc.json -profile ./ServerProfile`.
5. Edit `./ServerProfile/UkrainePvPvE/ukraine_pvpve_rules.json` anytime to swap in Workshop FPV drone prefabs (e.g., FPVUR) or modern faction squads (RHS / WCS).
