//------------------------------------------------------------------------------------------------
// SCR_UkraineModularConfig.c
// Dependency-free runtime config with Bakhmut urban/treeline presets & fairness guardrails
//------------------------------------------------------------------------------------------------

class SCR_UkraineModularConfig : JsonApiStruct
{
	string m_sSectorProfileName = "Bakhmut Urban Ruins & Road of Life";

	// Modular Feature Toggles
	bool m_bEnableDroneBases = true;
	bool m_bEnableDroneHarassment = true;
	bool m_bEnableEwJamming = true;
	bool m_bEnableCasevacMissions = true;
	bool m_bEnableIsrCrashMissions = true;
	bool m_bEnableTreelineAndRuinStrongpoints = true;
	bool m_bEnableWideOpenArsenals = true;
	bool m_bEnableDynamicAiScaling = true;
	bool m_bEnableCareerPersistence = true;

	// Interchangeable Faction Keys (Default Vanilla US / USSR / FIA; swap to WCS/RHS keys live)
	string m_sBluforFactionKey = "US";
	string m_sOpforFactionKey = "USSR";
	string m_sSeparatistFactionKey = "FIA";
	bool m_bSeparatistPlayable = false;

	// 128-Player Scaling & Fairness Dials
	int m_iMaxPlayers = 128;
	int m_iGlobalAiHardCap = 135;
	int m_iMaxConcurrentGreyZoneSites = 5;
	float m_fHarassmentCheckIntervalSec = 35.0;
	float m_fUavSpotRadius = 1150.0;
	int m_iMaxConcurrentDrones = 3;
	float m_fPerPlayerCooldownSec = 240.0;
	float m_fOpenExposureTriggerSec = 12.0;
	float m_fBaseSafeZoneRadius = 450.0;
	float m_fDroneCruiseSpeed = 17.5;
	float m_fEwJammerRadius = 750.0;
	float m_fCasevacBleedoutSec = 480.0;

	// Optional Mod Prefab GUID Overrides (Leave empty for safe vanilla fallbacks)
	string m_sCustomFpvDroneGuid = "";
	string m_sCustomBluforGroupGuid = "";
	string m_sCustomOpforGroupGuid = "";
	string m_sCustomSeparatistGroupGuid = "";

	//------------------------------------------------------------------------------------------------
	void SCR_UkraineModularConfig()
	{
		RegV("m_sSectorProfileName");
		RegV("m_bEnableDroneBases");
		RegV("m_bEnableDroneHarassment");
		RegV("m_bEnableEwJamming");
		RegV("m_bEnableCasevacMissions");
		RegV("m_bEnableIsrCrashMissions");
		RegV("m_bEnableTreelineAndRuinStrongpoints");
		RegV("m_bEnableWideOpenArsenals");
		RegV("m_bEnableDynamicAiScaling");
		RegV("m_bEnableCareerPersistence");
		RegV("m_sBluforFactionKey");
		RegV("m_sOpforFactionKey");
		RegV("m_sSeparatistFactionKey");
		RegV("m_bSeparatistPlayable");
		RegV("m_iMaxPlayers");
		RegV("m_iGlobalAiHardCap");
		RegV("m_iMaxConcurrentGreyZoneSites");
		RegV("m_fHarassmentCheckIntervalSec");
		RegV("m_fUavSpotRadius");
		RegV("m_iMaxConcurrentDrones");
		RegV("m_fPerPlayerCooldownSec");
		RegV("m_fOpenExposureTriggerSec");
		RegV("m_fBaseSafeZoneRadius");
		RegV("m_fDroneCruiseSpeed");
		RegV("m_fEwJammerRadius");
		RegV("m_fCasevacBleedoutSec");
		RegV("m_sCustomFpvDroneGuid");
		RegV("m_sCustomBluforGroupGuid");
		RegV("m_sCustomOpforGroupGuid");
		RegV("m_sCustomSeparatistGroupGuid");
	}

	//------------------------------------------------------------------------------------------------
	static SCR_UkraineModularConfig LoadOrCreate()
	{
		SCR_UkraineModularConfig cfg = new SCR_UkraineModularConfig();
		FileIO.MakeDirectory("$profile:UkrainePvPvE");
		string path = "$profile:UkrainePvPvE/frontline_128_config.json";

		SCR_JsonLoadContext loadCtx = new SCR_JsonLoadContext();
		if (FileIO.FileExists(path) && loadCtx.LoadFromFile(path))
		{
			loadCtx.ReadValue("", cfg);
			return cfg;
		}

		cfg.SaveToProfile();
		return cfg;
	}

	//------------------------------------------------------------------------------------------------
	void SaveToProfile()
	{
		FileIO.MakeDirectory("$profile:UkrainePvPvE");
		SCR_JsonSaveContext saveCtx = new SCR_JsonSaveContext();
		saveCtx.WriteValue("", this);
		saveCtx.SaveToFile("$profile:UkrainePvPvE/frontline_128_config.json");
	}

	//------------------------------------------------------------------------------------------------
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
