//------------------------------------------------------------------------------------------------
// SCR_UkraineUltimateConfig.c
// Hot-reloadable JSON configuration for 128-slot PvPvE Ukraine Frontline
// Auto-exports to $profile:UkrainePvPvE/frontline_128_config.json on first server boot
//------------------------------------------------------------------------------------------------

class UkraineFactionSwapEntry
{
	string m_sSlotKey; // "BLUFOR", "OPFOR", "SEPARATISTS"
	string m_sFactionKey; // "UAF", "AFRF", "FIA" (or swapped e.g. "UAF" vs "FIA" vs "AFRF")
	string m_sDisplayName;
	bool m_bPlayable;
	bool m_bUnlockFullArsenal;
	ref array<string> m_aHostileToKeys;
}

class UkraineSiteDefinition
{
	string m_sSiteId;
	string m_sDisplayName;
	string m_sCategory; // "UAV_NEST", "EW_JAMMER", "POSADKA_STRONGPOINT", "AMMO_CACHE", "DOWNED_DRONE_INTEL", "ARTILLERY_BATTERY"
	bool m_bRequireTreelineCover;
	float m_fMaxSlopeDegrees;
	float m_fClearanceRadius;
	string m_sAnchorCompositionPrefab;
	string m_sObjectiveTargetPrefab;
	ref array<string> m_aGarrisonGroupPrefabs;
	int m_iSupplyReward;
	string m_sMapMarkerIcon;
	string m_sMapMarkerColor; // "RED", "ORANGE", "YELLOW", "PURPLE"
}

class UkraineUltimateJsonConfig
{
	int m_iConfigVersion = 2;
	int m_iMaxPlayers = 128;
	int m_iMaxConcurrentSites = 6;
	int m_iGlobalAiCap = 145;
	float m_fSiteMaintenanceIntervalSec = 25.0;
	float m_fHarassmentCheckIntervalSec = 35.0;
	float m_fUavSpottingRadiusMeters = 1250.0;
	float m_fEwJammerRadiusMeters = 900.0;
	bool m_bEnableWideOpenArsenals = true;
	bool m_bAllowCrossFactionWeaponsInArsenal = true;
	bool m_bEnableAcousticFpvWarning = true;
	bool m_bEnableDynamicFrontlineShift = true;
	bool m_bEnableDynamicWeatherEscalation = true;
	float m_fSupplyRewardMultiplier = 1.5;

	string m_sFpvOrMortarThreatPrefab = "{E5A3D1C2B4F89012}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et";
	string m_sDefendWaypointPrefab = "{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et";
	string m_sPatrolWaypointPrefab = "{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et";

	ref array<ref UkraineFactionSwapEntry> m_aFactions;
	ref array<ref UkraineSiteDefinition> m_aSiteDefinitions;

	//------------------------------------------------------------------------------------------------
	static UkraineUltimateJsonConfig LoadOrCreate()
	{
		string dirPath = "$profile:UkrainePvPvE";
		string filePath = dirPath + "/frontline_128_config.json";

		UkraineUltimateJsonConfig cfg = new UkraineUltimateJsonConfig();

		if (FileIO.FileExists(filePath))
		{
			SCR_JsonLoadContext loadCtx = new SCR_JsonLoadContext();
			if (loadCtx.LoadFromFile(filePath) && loadCtx.ReadValue("", cfg))
			{
				Print("[Ukraine128] Loaded live JSON config from " + filePath, LogLevel.NORMAL);
				return cfg;
			}
		}

		cfg.PopulateDefaults();
		FileIO.MakeDirectory(dirPath);

		SCR_JsonSaveContext saveCtx = new SCR_JsonSaveContext();
		if (saveCtx.WriteValue("", cfg))
		{
			saveCtx.SaveToFile(filePath);
			Print("[Ukraine128] Created default JSON config at " + filePath, LogLevel.NORMAL);
		}
		return cfg;
	}

	//------------------------------------------------------------------------------------------------
	void PopulateDefaults()
	{
		m_aFactions = {};

		// Interchangeable Faction Slot 1: BLUFOR (Default: Ukraine UAF)
		UkraineFactionSwapEntry fBlu = new UkraineFactionSwapEntry();
		fBlu.m_sSlotKey = "BLUFOR";
		fBlu.m_sFactionKey = "US"; // Swap to "UAF" when using RHS/WCS Ukraine mod
		fBlu.m_sDisplayName = "Armed Forces of Ukraine (UAF)";
		fBlu.m_bPlayable = true;
		fBlu.m_bUnlockFullArsenal = true;
		fBlu.m_aHostileToKeys = {"USSR", "FIA"};
		m_aFactions.Insert(fBlu);

		// Interchangeable Faction Slot 2: OPFOR (Default: Russian Forces AFRF)
		UkraineFactionSwapEntry fOpf = new UkraineFactionSwapEntry();
		fOpf.m_sSlotKey = "OPFOR";
		fOpf.m_sFactionKey = "USSR"; // Swap to "AFRF" when using RHS/WCS Russia mod
		fOpf.m_sDisplayName = "Russian Ground Forces (AFRF)";
		fOpf.m_bPlayable = true;
		fOpf.m_bUnlockFullArsenal = true;
		fOpf.m_aHostileToKeys = {"US", "FIA"};
		m_aFactions.Insert(fOpf);

		// Interchangeable Faction Slot 3: 3rd-Party Separatists (Unfriendly to BOTH, or make playable for 3-way PvP!)
		UkraineFactionSwapEntry fSep = new UkraineFactionSwapEntry();
		fSep.m_sSlotKey = "SEPARATISTS";
		fSep.m_sFactionKey = "FIA";
		fSep.m_sDisplayName = "Donbas Separatist Militia (3rd Faction)";
		fSep.m_bPlayable = false; // Set to true for 3-way 42v42v44 PvPvE!
		fSep.m_bUnlockFullArsenal = true;
		fSep.m_aHostileToKeys = {"US", "USSR"};
		m_aFactions.Insert(fSep);

		// Procedural Ukraine Battlefield Sites
		m_aSiteDefinitions = {};

		UkraineSiteDefinition sUav = new UkraineSiteDefinition();
		sUav.m_sSiteId = "SITE_UAV_NEST";
		sUav.m_sDisplayName = "Enemy FPV / Recon UAV Pilot Nest";
		sUav.m_sCategory = "UAV_NEST";
		sUav.m_bRequireTreelineCover = true;
		sUav.m_fMaxSlopeDegrees = 15.0;
		sUav.m_fClearanceRadius = 25.0;
		sUav.m_sAnchorCompositionPrefab = "{7B4E2190A8C31101}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";
		sUav.m_sObjectiveTargetPrefab = "{3C81A0192D4E7B11}Prefabs/Props/Military/Comms/FieldRadio_01.et";
		sUav.m_aGarrisonGroupPrefabs = {"{000CD338713F2B5A}Prefabs/Groups/INDFOR/Group_FIA_ReconTeam.et"};
		sUav.m_iSupplyReward = 750;
		sUav.m_sMapMarkerIcon = "UAV_THREAT";
		sUav.m_sMapMarkerColor = "RED";
		m_aSiteDefinitions.Insert(sUav);

		UkraineSiteDefinition sEw = new UkraineSiteDefinition();
		sEw.m_sSiteId = "SITE_EW_JAMMER";
		sEw.m_sDisplayName = "R-330Zh Electronic Warfare Jammer";
		sEw.m_sCategory = "EW_JAMMER";
		sEw.m_bRequireTreelineCover = false;
		sEw.m_fMaxSlopeDegrees = 10.0;
		sEw.m_fClearanceRadius = 35.0;
		sEw.m_sAnchorCompositionPrefab = "{7B4E2190A8C31101}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";
		sEw.m_sObjectiveTargetPrefab = "{5E19A8201B7C4D22}Prefabs/Props/Military/Comms/RadioMast_01.et";
		sEw.m_aGarrisonGroupPrefabs = {"{E552DABF3636C2AD}Prefabs/Groups/INDFOR/Group_FIA_RifleSquad.et"};
		sEw.m_iSupplyReward = 900;
		sEw.m_sMapMarkerIcon = "EW_JAMMER";
		sEw.m_sMapMarkerColor = "PURPLE";
		m_aSiteDefinitions.Insert(sEw);

		UkraineSiteDefinition sPosadka = new UkraineSiteDefinition();
		sPosadka.m_sSiteId = "SITE_POSADKA";
		sPosadka.m_sDisplayName = "Fortified Treeline Strongpoint (Posadka)";
		sPosadka.m_sCategory = "POSADKA_STRONGPOINT";
		sPosadka.m_bRequireTreelineCover = true;
		sPosadka.m_fMaxSlopeDegrees = 14.0;
		sPosadka.m_fClearanceRadius = 30.0;
		sPosadka.m_sAnchorCompositionPrefab = "{7B4E2190A8C31101}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";
		sPosadka.m_sObjectiveTargetPrefab = "{8F42B9103C6D5E33}Prefabs/Props/Military/Ammo/AmmoCrate_FIA_01.et";
		sPosadka.m_aGarrisonGroupPrefabs = {
			"{E552DABF3636C2AD}Prefabs/Groups/INDFOR/Group_FIA_RifleSquad.et",
			"{2CC26054775FBA2C}Prefabs/Groups/INDFOR/Group_FIA_FireTeam.et"
		};
		sPosadka.m_iSupplyReward = 650;
		sPosadka.m_sMapMarkerIcon = "STRONGPOINT";
		sPosadka.m_sMapMarkerColor = "ORANGE";
		m_aSiteDefinitions.Insert(sPosadka);

		UkraineSiteDefinition sDroneIntel = new UkraineSiteDefinition();
		sDroneIntel.m_sSiteId = "SITE_DOWNED_DRONE";
		sDroneIntel.m_sDisplayName = "Downed ISR Recon Drone (Black Box Intel)";
		sDroneIntel.m_sCategory = "DOWNED_DRONE_INTEL";
		sDroneIntel.m_bRequireTreelineCover = false;
		sDroneIntel.m_fMaxSlopeDegrees = 18.0;
		sDroneIntel.m_fClearanceRadius = 20.0;
		sDroneIntel.m_sAnchorCompositionPrefab = "{7B4E2190A8C31101}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";
		sDroneIntel.m_sObjectiveTargetPrefab = "{3C81A0192D4E7B11}Prefabs/Props/Military/Comms/FieldRadio_01.et";
		sDroneIntel.m_aGarrisonGroupPrefabs = {"{000CD338713F2B5A}Prefabs/Groups/INDFOR/Group_FIA_ReconTeam.et"};
		sDroneIntel.m_iSupplyReward = 1100;
		sDroneIntel.m_sMapMarkerIcon = "INTEL_CRASH";
		sDroneIntel.m_sMapMarkerColor = "YELLOW";
		m_aSiteDefinitions.Insert(sDroneIntel);
	}
}
