# Ukraine Frontline PvPvE Hardcore Conflict - Mod Package

## Package Contents
1. `addon.gproj` - Base Arma Reforger Workbench project file (linked to vanilla `ArmaReforger` core data).
2. `Scripts/Game/GameMode/SCR_UkrainePvPvEConflictComponent.c` - Complete server-authoritative Enforce Script component for procedural treeline bases, hostile third-party FIA separatists, and UAV/Mortar kill-zone harassment.
3. `Prefabs/Compositions/Ukraine_Posadka_Anchor.et` - Starter Anchor Prefab containing pre-positioned `Socket_*` child entities for bunkers, walls, turrets, and the central objective target.
4. `README.md` - Step-by-step Enfusion Workbench setup instructions.

---

## Step-by-Step Installation in Enfusion Workbench

### 1. Create / Import the Addon
1. Open **Arma Reforger Tools -> Workbench**.
2. Create a new addon or drop the extracted folder contents into your addon directory (`Scripts/`, `Prefabs/`, `addon.gproj`).
3. Open **Script Editor** (`Ctrl+Shift+S`) and press **F7** to compile `SCR_UkrainePvPvEConflictComponent.c`. Verify zero errors in the Output log.

### 2. Configure Your Conflict World (`.ent`)
1. Open your target map world (e.g., Everon, Arland, Kolguyev, or a custom Eastern European terrain) in **World Editor**.
2. Ensure your world uses `Prefabs/MP/Modes/Conflict/GameMode_Campaign.et` as its GameMode entity.
3. Select the `GameMode_Campaign` entity in the Hierarchy panel, click **+ Add Component** in the Object Properties inspector, and select **`SCR_UkrainePvPvEConflictComponent`**.

### 3. Configure Three-Way PvPvE Hostility (`SCR_FactionManager`)
1. Select `SCR_FactionManager` in your World Hierarchy.
2. Set **Faction 0 (US / UAF)** and **Faction 1 (USSR / AFRF)** to `Is Playable = true`.
3. Set **Faction 2 (FIA / Separatists)** to `Is Playable = false`.
4. Under each faction's **`Friendly Factions`** list, ensure **none** of the three factions list each other as friendly. FIA will automatically engage both Blufor and Opfor players and AI on sight.

### 4. Hardcore PvP Settings
1. Select `GameMode_Campaign` -> `SCR_BaseGameMode`:
   - Uncheck **`Allow 3rd Person`**.
   - Increase respawn delay and base supply costs so squads rely on medics, rally points, and supply runs.
2. Select `SCR_AIWorld` in the world hierarchy and ensure **Dynamic Navmesh** is enabled so procedurally spawned bunkers and walls carve AI pathfinding cleanly.

### 5. Populate `SCR_UkrainePvPvEConflictComponent` Inspector Slots
Add 3–4 entries to **`Site Configs` (`m_aSiteConfigs`)**:

* **Config 1: UAV Pilot Nest (`UAV_PILOT_NEST`)**
  - `Require Treeline Cover`: Checked (`true`)
  - `Anchor Composition`: `Prefabs/Compositions/Ukraine_Posadka_Anchor.et`
  - `Target Object Prefab`: Any destructible comms antenna, field radio, or generator (`Prefabs/Props/Military/Comms/...`)
  - `Defender Groups`: Add 1–2 FIA Recon/Sniper fireteam prefabs (`Prefabs/Groups/INDFOR/Group_FIA_ReconTeam.et`)
  - `Supply Reward`: `600`

* **Config 2: FIA Treeline Strongpoint (`FIA_TREELINE_STRONGPOINT`)**
  - `Require Treeline Cover`: Checked (`true`)
  - `Anchor Composition`: `Prefabs/Compositions/Ukraine_Posadka_Anchor.et`
  - `Socket Pools`:
    - Prefix `Socket_Bunker`: Assign vanilla bunker/dugout compositions (`Prefabs/Compositions/Slotted/...`)
    - Prefix `Socket_Wall`: Assign sandbag/Hesco wall prefabs
    - Prefix `Socket_Turret`: Assign static DShK / NSV / SPG-9 tripod prefabs
  - `Defender Groups`: Add FIA Rifle & Anti-Tank squads (`Prefabs/Groups/INDFOR/Group_FIA_RifleSquad.et`, `Group_FIA_Team_AT.et`)
  - `Supply Reward`: `500`

* **Config 3: Hidden Ammo & Drone Cache (`HIDDEN_AMMO_CACHE`)**
  - `Require Treeline Cover`: Checked (`true`)
  - `Target Object Prefab`: Destructible ammunition/fuel pallet
  - `Supply Reward`: `800`

### 6. Optional Workshop Mods (Recommended for Full Modern Kit)
To swap vanilla Cold War assets for modern Ukrainian/Russian gear without changing a single line of code:
- **FPVUR Base (FPV Ultra Realism):** Assign an armed FPV kamikaze drone prefab to `Incoming Threat Prefab` (`m_sIncomingThreatPrefab`).
- **RHS Status Quo / WCS Factions:** Replace the `Defender Groups` and playable faction catalogs with modern UAF, AFRF, and Separatist units.
