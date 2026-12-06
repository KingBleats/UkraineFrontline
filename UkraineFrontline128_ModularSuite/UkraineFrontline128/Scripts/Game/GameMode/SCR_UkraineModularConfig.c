//------------------------------------------------------------------------------------------------
// SCR_UkraineModularConfig.c
// Zero-dependency modular configuration for Ukraine Frontline 128 PvPvE Conflict.
// Works out-of-the-box with Vanilla assets; any Workshop mod prefabs/factions are optional overrides.
//------------------------------------------------------------------------------------------------

class SCR_UkraineModularConfig : JsonApiStruct
{
	// Interchangeable Faction Keys (Vanilla: US, USSR, FIA | Or any loaded mod faction key)
	string m_sBluforFactionKey = "US";
	string m_sOpforFactionKey = "USSR";
	string m_sThirdFactionKey = "FIA";
	bool m_bThirdFactionPlayable = false;
	bool m_bThirdFactionHostileToAll = true;

	// Simple Admin Feature Toggles (Turn off modules if not using or not desired)
	bool m_bEnableDroneBases = true;
	bool m_bEnableDroneHarassment = true;
	bool m_bEnableEwJamming = true;
	bool m_bEnableCasevacMissions = true;
	bool m_bEnableIsrCrashMissions = true;
	bool m_bEnableTreelineStrongpoints = true;
	bool m_bEnableWideOpenArsenals = true;
	bool m_bEnableDynamicAiScaling = true;
	bool m_bEnablePersistence = true;

	// 128-Player Server Scaling & Timers
	int m_iMaxServerSlots = 128;
	int m_iAiHardCap = 140;
	int m_iMaxActiveGreyZoneSites = 4;
	float m_fHarassmentIntervalSec = 55.0;
	float m_fUavSpotRadiusMeters = 1150.0;
	float m_fEwJammerRadiusMeters = 850.0;

	// Optional Mod Prefab Overrides (Leave blank to use safe vanilla fallbacks)
	string m_sOptionalDroneThreatPrefab = "";
	string m_sOptionalDroneNestTargetPrefab = "";
	string m_sOptionalEwJammerTargetPrefab = "";
	string m_sOptionalIsrWreckPrefab = "";
	string m_sOptionalCasualtyCharacterPrefab = "";
	string m_sAnchorCompositionPrefab = "{A1B2C3D4E5F60789}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";

	ref array<string> m_aThirdFactionSquadPrefabs = {};

	//------------------------------------------------------------------------------------------------
	void SCR_UkraineModularConfig()
	{
		RegV("m_sBluforFactionKey");
		RegV("m_sOpforFactionKey");
		RegV("m_sThirdFactionKey");
		RegV("m_bThirdFactionPlayable");
		RegV("m_bThirdFactionHostileToAll");

		RegV("m_bEnableDroneBases");
		RegV("m_bEnableDroneHarassment");
		RegV("m_bEnableEwJamming");
		RegV("m_bEnableCasevacMissions");
		RegV("m_bEnableIsrCrashMissions");
		RegV("m_bEnableTreelineStrongpoints");
		RegV("m_bEnableWideOpenArsenals");
		RegV("m_bEnableDynamicAiScaling");
		RegV("m_bEnablePersistence");

		RegV("m_iMaxServerSlots");
		RegV("m_iAiHardCap");
		RegV("m_iMaxActiveGreyZoneSites");
		RegV("m_fHarassmentIntervalSec");
		RegV("m_fUavSpotRadiusMeters");
		RegV("m_fEwJammerRadiusMeters");

		RegV("m_sOptionalDroneThreatPrefab");
		RegV("m_sOptionalDroneNestTargetPrefab");
		RegV("m_sOptionalEwJammerTargetPrefab");
		RegV("m_sOptionalIsrWreckPrefab");
		RegV("m_sOptionalCasualtyCharacterPrefab");
		RegV("m_sAnchorCompositionPrefab");
		RegV("m_aThirdFactionSquadPrefabs");
	}

	//------------------------------------------------------------------------------------------------
	static string GetProfilePath()
	{
		return "$profile:UkrainePvPvE/frontline_128_config.json";
	}

	//------------------------------------------------------------------------------------------------
	static SCR_UkraineModularConfig LoadOrCreate()
	{
		SCR_UkraineModularConfig cfg = new SCR_UkraineModularConfig();
		FileIO.MakeDirectory("$profile:UkrainePvPvE");

		string path = GetProfilePath();
		if (FileIO.FileExists(path))
		{
			cfg.LoadFromFile(path);
		}
		else
		{
			cfg.SaveToFile(path);
		}
		return cfg;
	}

	//------------------------------------------------------------------------------------------------
	void Save()
	{
		FileIO.MakeDirectory("$profile:UkrainePvPvE");
		SaveToFile(GetProfilePath());
	}

	//------------------------------------------------------------------------------------------------
	// Safely resolves a prefab GUID; falls back to vanilla prefab if optional mod is not loaded
	static ResourceName ResolveSafePrefab(string customGuid, ResourceName vanillaFallback)
	{
		if (customGuid != "")
		{
			Resource res = Resource.Load(customGuid);
			if (res && res.IsValid())
				return customGuid;
		}
		return vanillaFallback;
	}
}
