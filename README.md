# Ukraine Frontline 128

<p align="center">
  <img src="hero-banner.png" alt="Ukraine Frontline 128 banner" width="100%">
</p>

A 128-player, server-authoritative hardcore PvPvE Conflict addon package for Arma Reforger. Ukraine Frontline combines two or three playable factions with procedural AI objectives, FPV drone harassment, electronic warfare, CASEVAC missions, tactical map markers, rankless arsenals, and live server configuration.

> **Repository status:** Public repository with no declared license. Do not assume commercial or redistribution rights.

## Highlights

- 128-player cross-platform server support
- Two- or three-faction PvPvE configurations
- Dynamic AI and grey-zone site scaling
- Enemy UAV nests and shoot-downable kinematic FPVs
- Mortar and drone acoustic warnings
- R-330Zh-style electronic warfare and GPS marker drift
- CASEVAC wounded-extraction missions
- Downed ISR drone black-box recovery
- Wide-open, cross-faction arsenals
- Live administrator parameter controls
- Optional Workshop mod prefab support
- Safe fallback prefabs for vanilla-only operation
- Fair, brutal, and Bakhmut-specific configuration presets
- Persistent player career and squad statistics in supported builds
- JSON-based runtime configuration
- Dedicated-server configuration examples
- Python utility for discovering compatible mod prefabs

## Language Composition

- C: 99.1%
- Python: 0.9%

The C scripts implement the Enfusion gameplay systems, while Python provides prefab discovery utilities.

## Gameplay Features

### Three-Way PvPvE Conflict

The addon can operate as:

- BLUFOR versus OPFOR
- BLUFOR versus OPFOR with hostile AI Separatists
- Three playable factions: BLUFOR, OPFOR, and Separatists
- Two interchangeable workshop factions with a hostile third faction

The default faction identities are:

| Slot | Default faction key | Display name |
|---|---|---|
| BLUFOR | `US` | Armed Forces of Ukraine (UAF) |
| OPFOR | `USSR` | Russian Ground Forces (AFRF) |
| Separatists | `FIA` | Donbas Separatist Militia |

Faction keys can be replaced with keys from other Arma Reforger mods, such as WCS or RHS-compatible faction identifiers.

### Dynamic 128-Player AI Scaling

Server-side systems can:

- Reduce concurrent grey-zone sites as player count rises
- Lower the active AI burden near full server capacity
- Apply a global AI hard cap
- Limit concurrent FPV drones
- Scale procedural site maintenance by server population
- Preserve server responsiveness during 128-player operations

Example population thresholds:

- 65 or more players: reduced site density
- 100 or more players: further site-density reduction
- Full 128-player capacity: minimum ticking activity and active AI pressure

### Procedural Grey-Zone Objectives

The system chooses positions between opposing military bases and creates contested objectives in treelines, ruins, or grey-zone sectors.

Available archetypes include:

- UAV and FPV pilot nests
- R-330Zh electronic-warfare jammer stations
- Treeline and ruin strongpoints
- CASEVAC extraction zones
- Downed ISR drone recovery sites
- Hidden logistics caches
- Contested radio, ammunition, or vehicle objectives

Objectives may contain:

- Separatist AI defenders
- Defend waypoints
- Interactive or destroyable targets
- Supply rewards
- Replicated map markers
- Timed maintenance and cleanup
- Dynamic destruction conditions

Destroying objectives or securing sites can award supplies to the nearest military base.

## Drone and Mortar Warfare

### Shoot-Downable Autonomous FPV Drones

`SCR_AutonomousFpvDroneComponent.c` provides physical, kinematic FPV drones with:

- Server-authoritative movement
- Configurable cruising altitude
- Adjustable cruising and terminal-dive speeds
- Three flight phases:
  - Climbing
  - Cruising
  - Terminal dive
- 95-second fuel or battery limit
- Terrain, wall, roof, and entity collision checks
- Target proximity detonation
- Shot-down damage detection
- Mid-air airburst effects
- Warhead detonation effects
- Automatic deletion after destruction or detonation
- Safe optional prefab resolution
- Automatic mod-effect detection in supported builds

Default drone characteristics include:

- Cruise altitude: 42 metres
- Cruise speed: 17.5 m/s
- Dive speed: 26 m/s
- Dive start distance: 65 metres
- Detonation radius: 2.2 metres

### Open-Field Exposure Detection

The harassment system checks whether a player is:

- Inside the UAV nest detection radius
- Outside a building roof or treeline canopy
- Outside a friendly base safe zone
- Clear of a per-player cooldown
- Exposed for a configurable duration

Default settings include:

- UAV spotting radius: 1,150–1,250 metres
- Open-field trigger: 12 seconds
- Per-player cooldown: 240 seconds
- Friendly base safe zone: 450 metres
- Maximum concurrent drones: 3

A player who enters cover breaks drone lock or removes themselves from the open-field exposure timer.

### Acoustic Threat Warnings

Before a drone or mortar strike:

- Exposed players receive a server RPC warning
- A high-pitched rotor-buzz or incoming-whistle warning is displayed
- Players have approximately 3.5 seconds to enter cover
- Impact can occur from a delayed spawn at the player's last known position

The system can also track separate mortar and FPV threat prefabs.

## CASEVAC and ISR Missions

### CASEVAC Wounded Extraction

Supported mission builds include:

- Wounded or pinned soldiers inside ruins or dugouts
- A 480-second bleed-out timer
- Signal smoke or strobes
- Medical supply requirements
- Extraction radii
- CASEVAC waypoint beacons
- HUD countdown and casualty vitals
- Extraction-distance indicators
- Supply rewards for successful recovery

### Downed ISR Drone Recovery

The ISR subsystem includes:

- Crashed reconnaissance drone placement
- Encrypted telemetry or “black box” objects
- 45-second field-download sequences
- Encrypted or contested recovery objectives
- Enemy ambush risk
- Replicated recovery markers
- Career-stat tracking
- Supply rewards

### Tactical Recovery Locations

CASEVAC and ISR objectives can be found around:

- Contested grey zones
- Ruined basements
- Dugouts
- Tree lines
- No-man's-land
- Existing no-build or low-cover sectors

## Electronic Warfare

### EW Jammer Stations

EW stations provide:

- Active R-330Zh-style jammer bubbles
- Configurable jammer radius
- Tactical-map marker disruption
- Map coordinate drift
- Local player HUD interference
- Compass and GPS degradation
- A mission objective that can be destroyed

Default EW radii in the repository range from:

- 750 metres
- 850 metres
- 900 metres

### Marker Jitter and Spoofing

When a player enters an active jammer radius:

- Tactical marker positions are shifted
- Drift can reach approximately 240 metres
- Position distortion is calculated independently for X and Z axes
- The effect is repeated locally to maintain GPS interference
- Destroying the jammer restores normal marker positions

Replicated labels include:

- Enemy UAV / FPV nest
- R-330Zh EW jammer
- Contested posadka
- Hidden logistics cache
- CASEVAC SOS
- Downed ISR drone / black box

## Tactical Map System

The tactical marker system synchronizes:

- UAV nests
- EW jammer stations
- Posadka strongpoints
- CASEVAC SOS beacons
- Downed ISR crash sites
- Hidden supply caches
- Contested objectives
- Custom map labels
- Marker categories and colour codes
- Active and inactive marker states

Markers are removed when their objectives are destroyed or deactivated.

## Arsenal and Logistics

### Wide-Open Arsenals

When enabled:

- Rank gates are removed
- Cross-faction weapons become available
- Optics and attachments are exposed
- Thermal and night-vision equipment is included
- Launchers are available
- Medical supplies are available
- Drones and controllers can be exposed
- Newly built FOB arsenals receive repeated unlock checks
- Cross-faction gear can be enabled or disabled by configuration

### Supply Rewards

The system can award supplies for:

- Destroying objectives
- Completing CASEVAC operations
- Recovering ISR telemetry
- Destroying UAV nests
- Finishing contested grey-zone objectives
- Delivering logistics cargo
- Nearby base recovery operations

A supply multiplier is supported, with 1.5× configured by default in ultimate builds.

## Admin Controls

### Live Deployment Menu

The addon includes an upgraded faction-selection interface with:

- BLUFOR deployment button
- OPFOR deployment button
- Third-faction deployment button
- Live faction player counts
- Server-validated faction switching
- Admin-only parameter-panel access
- Fairness and brutality presets
- Apply-and-save controls
- Close controls

### In-Game Admin Parameters

Administrators can modify:

- BLUFOR faction key
- OPFOR faction key
- Separatist faction key
- Separatist faction playability
- Drone/mortar threat prefab GUID
- EW jammer prefab
- ISR wreck prefab
- Global AI hard cap
- Maximum concurrent grey-zone sites
- Maximum airborne FPVs
- Harassment interval
- Open-exposure duration
- Friendly-base safe-zone radius
- Drone cruising speed
- UAV spotting radius
- CASEVAC bleed-out duration
- EW radius
- Drone base toggle
- Drone harassment toggle
- EW jamming toggle
- CASEVAC mission toggle
- ISR crash-mission toggle
- Treeline strongpoint toggle
- Wide-open arsenal toggle
- Dynamic AI scaling toggle
- Career-persistence toggle

Changes can be:

- Saved immediately
- Replicated to all clients
- Written to the server profile
- Hot-loaded after restart
- Applied with live RPC controls in supported builds

### Fairness and Difficulty Presets

**Fair Balance**

- 2 concurrent drones
- 300-second per-player cooldown
- 15-second open-exposure trigger
- 600-metre friendly-base safe zone
- 16 m/s drone cruising speed

**Brutal Realism**

- 5 concurrent drones
- 120-second per-player cooldown
- 7-second open-exposure trigger
- 350-metre friendly-base safe zone
- 23 m/s drone cruising speed

Additional fairness limits include:

- Server-wide drone caps
- Per-player immunity
- Friendly-base exclusions
- Continuous exposure requirements
- Tree and roof lock-breaking
- Configurable global AI limits

## Configuration Files

### Runtime Frontline Configuration

Default location:

```text
$profile:UkrainePvPvE/frontline_128_config.json
```

The configuration can control:

- Maximum player count
- Maximum concurrent sites
- Global AI hard cap
- Site maintenance interval
- Drone harassment interval
- UAV spotting radius
- EW jammer radius
- Arsenal settings
- Acoustic warnings
- Dynamic frontline shifting
- Dynamic weather escalation
- Supply multipliers
- Faction identities
- Hostility matrices
- Optional prefab GUID candidates
- Auto-mod-detection settings

### Default Runtime Values

```json
{
  "m_iMaxPlayers": 128,
  "m_iMaxConcurrentSites": 6,
  "m_iGlobalAiCap": 145,
  "m_fHarassmentCheckIntervalSec": 35,
  "m_fUavSpottingRadiusMeters": 1250,
  "m_fEwJammerRadiusMeters": 900,
  "m_bEnableWideOpenArsenals": true,
  "m_bEnableAcousticFpvWarning": true,
  "m_bEnableDynamicFrontlineShift": true,
  "m_bEnableDynamicWeatherEscalation": true,
  "m_fSupplyRewardMultiplier": 1.5
}
```

### Faction Example

```json
{
  "m_sSlotKey": "BLUFOR",
  "m_sFactionKey": "US",
  "m_sDisplayName": "Armed Forces of Ukraine (UAF)",
  "m_bPlayable": true,
  "m_bUnlockFullArsenal": true,
  "m_aHostileToKeys": ["USSR", "FIA"]
}
```

## Dedicated Server Configuration

The repository includes Everon and Bakhmut server examples.

Typical server properties:

- Binding address: `0.0.0.0`
- Game port: `2001`
- A2S port: `17777`
- Maximum players: 128
- First-person/third-person restrictions
- BattlEye enabled
- 2,200–2,800 metre view distance
- 1,500–1,600 metre network view distance
- Cross-platform support:
  - PC
  - Xbox
  - PlayStation
- Lobby player synchronization
- 120-second or 90-second player save timers
- AI limits of 140 or 145
- Configurable admin password
- Optional mod loading

Example launch:

```bash
ArmaReforgerServer.exe \
  -config ServerConfig/server_128_hc.json \
  -profile ./ServerProfile \
  -maxFPS 60
```

Replace all placeholder passwords and valid scenario GUIDs before deployment.

## Installation

### Workbench

1. Extract the package you intend to use.
2. Open Arma Reforger Tools.
3. Select **Add Project → Add Existing Project**.
4. Open the package's `addon.gproj`.
5. Compile scripts with F7 or Compile All.
6. Open a compatible Conflict world.
7. Select `GameMode_Campaign`.
8. Add `SCR_UkrainePvPvEConflictComponent` to the game-mode entity.
9. Add any supporting components included by the selected build.
10. Assign layouts and prefab attributes.
11. Save and test the scenario.

### Conflict Configuration

Attach supporting components according to the selected package:

- `SCR_UkrainePvPvEConflictComponent`
- `SCR_UkraineFactionSelectMenu`
- `SCR_UkraineTacticalMarkerSystem`
- `SCR_WideOpenArsenalManager`
- `SCR_UkrainePersistenceManager`
- CASEVAC manager
- ISR recovery manager
- Admin parameter menu
- Auto-mod detection registry, in auto-detection bundles

Attach layouts where required:

- `UkraineFactionSelect.layout`
- `UkraineCasevacHUD.layout`
- `UkraineEwJammerOverlay.layout`
- `AdminParamPanel`

## Safe Mod Compatibility

The project can use vanilla fallback prefabs and optional Workshop overrides.

Recommended workflow:

1. Copy the resource GUID in Workbench.
2. Paste it into the JSON or live admin parameter field.
3. Reload or apply the configuration.
4. The resolver validates whether the prefab exists.
5. Invalid or missing prefabs fall back to vanilla resources.

Never deploy placeholder GUID strings without replacing or removing them.

## Mod-Prefab Scanner

`find_mod_prefabs.py` scans extracted addons for `.et` prefab paths containing common mod keywords.

```bash
python find_mod_prefabs.py <path_to_extracted_mod_or_addons>
```

Categories detected:

- FPV drones
- Recon drones
- EW jammers
- CASEVAC-prefixed assets

Example output:

```json
{
  "fpv_drones": [],
  "recon_drones": [],
  "ew_jammers": [],
  "casevac": []
}
```

## Auto-Mod Detection

`Droneautodetect.JSON` supports:

- Automatic mod detection
- FPV drone candidates
- Recon drone candidates
- Drone controller candidates
- Arsenal candidates

It is not sufficient to copy filenames alone. GUID-prefixed resource paths must match resources actually installed on the server.

## Persistent Player Statistics

Supported builds persist JSON career files under:

```text
$profile:UkraineFrontline/PlayerStats/<UID>.json
```

Tracked statistics include:

- Player kills
- CASEVAC extractions
- UAV nests destroyed
- ISR black boxes recovered
- Logistics supplies delivered
- Squad activity
- Career progression

## Repository Structure

```text
UkraineFrontline/
├── README.md
├── README_MASTER.md
├── README_UkraineFrontline128.md
├── README_UkraineFrontline128_AdminSuite.md
├── ELI5_Setup_and_Upload_Guide 2.md
├── frontline_128_config.json
├── server_128_hc.json
├── server_bakhmut_128_hc.json
├── Droneautodetect.JSON
├── find_mod_prefabs.py
├── SCR_AutonomousFpvDroneComponent.c
├── SCR_UkraineAdminParamMenu.c
├── SCR_UkraineModularConfig.c
├── SCR_UkrainePvPvEConflictComponent.c
├── SCR_UkraineTacticalMarkerSystem.c
├── UkraineFrontline128_AdminConfigurable/
├── UkraineFrontline128_Bakhmut_TestSuite/
├── UkraineFrontline128_CompleteSuite/
├── UkraineFrontline128_FairnessTuned/
├── UkraineFrontline128_Master_Complete/
├── UkraineFrontline128_ModularSuite/
├── UkraineFrontline128_UltimatePvPvE/
├── UkraineFrontline_AutoModDetect_Bundle_v2/
└── UkrainePvPvEConflict_128MP/
```

Package variants include:

- Admin configurable
- Bakhmut test suite
- Complete suite
- Fairness tuned
- Master complete
- Modular suite
- Ultimate PvPvE
- Auto-mod detection bundle
- 128 MP conflict package
- Standalone modular conflict mod

## Included Documentation

- Root README
- Master build README
- 128-player gameplay README
- Administrator-suite README
- ELI5 setup and upload guide
- Server configuration examples
- Runtime JSON examples
- Bakhmut-specific server profile
- Python prefab scanner

## Publishing

1. Test in local Workbench.
2. Replace placeholder faction and prefab identifiers.
3. Replace the placeholder admin password.
4. Verify the scenario GUID.
5. Add required Workshop mods or remove mod dependencies.
6. Compile all scripts.
7. Test CASEVAC, FPV, EW, factions, and arsenals.
8. Publish to the Steam Workshop.
9. Include the repository banner and feature documentation.
10. Verify server, PC, Xbox, and PlayStation compatibility.

## Important Notices

- The repository does not include a software license.
- The package contains multiple implementations and variants; compare them before deployment.
- Several source comments describe intended systems, and some functions contain placeholder or incomplete implementation details.
- Some prefab GUIDs and scenario IDs are placeholders.
- Test all scripts and assets in the target Enfusion version before production use.
- Some README claims should be verified against the final compiled game project and test builds.
- The owner should replace example passwords, scenario IDs, and mod IDs before publishing a public server.

## Repository Information

- Repository: [KingBleats/UkraineFrontline](https://github.com/KingBleats/UkraineFrontline)
- Website: [kingbleats.github.io/UkraineFrontline](https://kingbleats.github.io/UkraineFrontline)
- Default branch: `main`
- Primary language: C
- Repository size: Approximately 8.4 MB
- GitHub Pages: Enabled
- Issues: 0 open
- Stars: 0
- Forks: 0
- License: Not specified

## Contributing

Pull requests and issues can be opened from the repository page. Before contributing:

- Preserve server-authoritative validation
- Avoid introducing mandatory mod dependencies
- Keep fallback-prefab resolution intact
- Test full and low-population AI limits
- Add all new settings to JSON and replicated properties
- Document changed or new prefab GUIDs
- Avoid using real credentials or private server keys in commits

## Disclaimer

Ukraine Frontline is a fan-made gameplay project. The repository does not grant permission for redistribution or commercial use unless a license is later added. Third-party mod names, faction names, and platform names belong to their respective owners.
