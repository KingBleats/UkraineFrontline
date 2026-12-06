# UkraineFrontline128 - Minimal Dependency PvPvE Conflict Suite

## Overview
**UkraineFrontline128** is a server-authoritative, minimal-dependency **Arma Reforger** addon built on `SCR_GameModeCampaign` (Conflict). It relies **only on vanilla Arma Reforger Core (`58D0FB3206B6F859`)** so it never breaks on mod updates, while exposing every faction key, drone/mortar prefab GUID, AI budget, and gameplay toggle inside an **In-Game Admin Parameter Settings Menu** and hot-reloadable JSON config.

## Key Features Included
1. **Clickable Faction Deployment Menu (`UkraineFactionSelect.layout` + `SCR_UkraineFactionSelectMenu.c`)**
   - Clean `sas_faction_select`-inspired deployment screen with clickable **BLUFOR**, **OPFOR**, and **3RD FACTION (SEPARATISTS)** buttons (`ButtonWidgetClass`).
   - Live player counts per faction and server-validated `RpcAsk_RequestJoinFaction` switching.
   - **Admin Parameter Settings Button:** Opens an admin-only live parameter box directly inside the menu.

2. **In-Game Admin Parameter Box (`AdminParamPanel`)**
   - Live-edit **BLUFOR Faction Key**, **OPFOR Faction Key**, and **3rd Faction Key** (e.g., swap `US`/`USSR`/`FIA` to WCS/RHS keys on the fly).
   - Live-edit **Drone / Mortar Threat Prefab GUID** (swap vanilla mortar shell GUID for WCS Drone / FPVUR prefab GUID anytime).
   - Live-edit **Global AI Hard Cap**, **Max Active Grey-Zone Sites**, and **Harassment Interval (sec)**.
   - Clickable toggle buttons for:
     - **3rd Faction Playable (3-Way PvPvE vs AI Separatists)**
     - **FPV / Mortar Kill-Zone Harassment**
     - **CASEVAC Wounded Extraction Missions**
     - **EW Jammer GPS Marker Spoofing**
     - **Wide-Open Rankless Arsenals**
   - **Apply & Save Parameters:** Immediately replicates new rules to all 128 clients and writes them permanently to `$profile:UkrainePvPvE/frontline_128_config.json`.

3. **Zero-Crash Mod-Pack GUID Swapping (`frontline_128_config.json`)**
   - Ships with 100% vanilla-safe prefab GUIDs so the mission boots immediately without external dependencies.
   - Change any prefab GUID or faction key in JSON or via the Admin Parameter Box whenever you load WCS Drones, WCS Factions, or RHS.

4. **Dynamic Player-Count AI Scaling & Ukraine Tactical Loop**
   - Automatically scales AI density down as player count climbs toward 128 to keep server FPS high.
   - Treeline (`posadka`) canopy detection, acoustic drone/mortar warnings for players caught in open fields, CASEVAC wounded extractions, downed ISR drone black-box recoveries, and EW GPS marker drift.

## Installation & Setup
1. Copy `UkraineFrontline128/` into your Arma Reforger Workbench addons directory and open `addon.gproj`.
2. Open your Conflict world (`.ent`), select `GameMode_Campaign`, and add **`SCR_UkrainePvPvEConflictComponent`**.
3. On first server boot, the mod generates `$profile:UkrainePvPvE/frontline_128_config.json`.
4. Log in as server admin (`#login <password>`) and open the Deployment / Parameter menu (`SCR_UkraineFactionSelectMenu`) to configure everything live in-game.
