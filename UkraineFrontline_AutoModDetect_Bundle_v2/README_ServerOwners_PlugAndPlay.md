# UkraineFrontline — Server Owner & Player Plug-and-Play Guide

**UkraineFrontline** supports **automatic mod detection out of the box**. You do not need to edit `.c` scripts or rebuild the mod to use your favorite drone, faction, or gear packs.

---

## Quick Start (Plug & Play)

1. **Subscribe & Enable Your Mods:**
   * Load **UkraineFrontline** alongside whichever drone mod (e.g., FPV drones, recon quads), faction pack, or weapon/gear mod you want to play with.
   * Make sure any base dependencies required by those third-party mods are also enabled in your server config or mod preset.
2. **Launch the Scenario:**
   * On mission start, UkraineFrontline automatically scans all loaded mods and activates compatible FPV drones, warhead effects, and arsenal items.
   * If a mod is **not** loaded, UkraineFrontline cleanly skips it and falls back to vanilla/default prefabs without script errors.
3. **Check the Server Log (Optional):**
   * Look for `[UkraineFrontline AutoMod] Detected X FPV drone(s), Y arsenal item(s).` in your server console to confirm how many third-party mod items were picked up.

---

## Adding Custom Mod Prefabs (For Custom Server Modlists)

If you run a private or niche Workshop mod that isn't already in the default candidate list:

1. Open your server profile config file:
   `Profiles/UkrainePvPvE/frontline_128_config.json`
2. Add the mod's `.et` prefab paths (including `{GUID}`) into the matching list:
   * **`m_aAutoDetectFpvDroneCandidates`** — Enemy/AI harassment FPV drone prefabs.
   * **`m_aAutoDetectArsenalCandidates`** — Player drones, controllers, goggles, detectors, and gear for the Wide-Open Arsenal.
   * **`m_aAutoDetectWarheadExplosionCandidates`** / **`m_aAutoDetectAirburstCandidates`** — Custom warhead and mid-air shootdown FX prefabs.
   * **`m_aAutoDetectSeparatistSquadCandidates`** — Custom 3rd-party AI squads.
3. Save the JSON and restart the server—no script editing required.
