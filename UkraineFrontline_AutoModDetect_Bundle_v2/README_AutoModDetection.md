# UkraineFrontline — Plug-and-Play Auto Mod Detection Guide

This bundle adds **runtime prefab auto-detection** to `UkraineFrontline` so server owners and players can load **any** third-party drone, faction, or weapon/gear mod without script crashes or manual code edits. Site anchor/Posadka compositions remain controlled by your existing editable `Ukraine_Posadka_Anchor.et` prefab.

---

## What Is Included in This Bundle

| File Path | Purpose |
| :--- | :--- |
| `Scripts/Game/GameMode/SCR_UkraineAutoModDetector.c` | Core `Resource.Load()` validator that filters out missing/unloaded mod prefabs safely. |
| `Scripts/Game/GameMode/SCR_UkraineAutoModRegistry.c` | Reads candidate prefab arrays from `frontline_128_config.json` and resolves active drones, warheads, separatist squads, and arsenal items. |
| `Scripts/Game/GameMode/SCR_UkraineConflictAutoModHook.c` | `modded class SCR_UkrainePvPvEConflictComponent` hook that auto-populates drone and separatist prefabs at startup and rotates active drones. |
| `Scripts/Game/GameMode/SCR_AutonomousFpvDroneComponent.c` | Drop-in replacement FPV drone component that auto-resolves warhead and airburst effect prefabs. |
| `Scripts/Game/Arsenal/SCR_WideOpenArsenalAutoModHook.c` | Helper class (`SCR_UkraineArsenalAutoModHelper`) for retrieving or spawning valid detected mod items into arsenals/crates. |
| `Configs/UkrainePvPvE/frontline_128_config.json` | Updated config template with `m_bEnableAutoModDetection` and candidate prefab arrays. |
| `Tools/scan_mod_prefabs.py` | Optional CLI scanner that inspects any unpacked mod folder and outputs matching `.et` paths as JSON. |
| `README_ServerOwners_PlugAndPlay.md` | Quick-start guide you can include in your Workshop description for server hosts and players. |

---

## Installation Into Your Repository

1. **Copy the `Scripts/` folder** into your active suite directory (for example, `UkraineFrontline128_CompleteSuite/UkraineFrontline128/Scripts/` or `UkraineFrontline128_Master_Complete/UkraineFrontline128_Master/Scripts/`).
   * Keep `SCR_UkraineAutoModDetector.c`, `SCR_UkraineAutoModRegistry.c`, and `SCR_UkraineConflictAutoModHook.c` in `Scripts/Game/GameMode/`.
   * Replace `SCR_AutonomousFpvDroneComponent.c` with the updated version in this bundle.
   * Place `SCR_WideOpenArsenalAutoModHook.c` in `Scripts/Game/Arsenal/` (or `Scripts/Game/GameMode/`).
2. **Merge `Configs/UkrainePvPvE/frontline_128_config.json`** into your suite's `Configs/UkrainePvPvE/frontline_128_config.json` (and copy to your server profile folder `$profile:UkrainePvPvE/frontline_128_config.json` if hosting a dedicated server).
3. **Add Candidate Prefabs Once (Ship With Popular Mods Pre-Listed):**
   * Because `SCR_UkraineAutoModDetector` checks every candidate with `Resource.Load()` and silently skips any mod that isn't loaded, **you can list prefabs from 5–10 popular Workshop drone/faction mods at the same time** in `frontline_128_config.json`.
   * Whichever mod(s) a server owner or player activates in their mod list will automatically activate in-game with zero errors.
4. **Recompile & Test in Workbench:**
   * Open your project in Arma Reforger Tools / Workbench and press **`Ctrl + Shift + R`** to recompile scripts.
   * Check the console output on mission start for:
     `[UkraineFrontline AutoMod] Detected X FPV drone(s), Y arsenal item(s).`

---

## Using the Prefab Scanner (`Tools/scan_mod_prefabs.py`)

When you want to add support for a new Workshop mod out-of-the-box:

```bash
python Tools/scan_mod_prefabs.py "C:/Path/To/UnpackedMod" detected_prefabs.json
```

Copy the resulting `.et` paths (with their `{MOD_GUID}` prefix from Workbench Resource Browser) into the matching arrays in `frontline_128_config.json`.
