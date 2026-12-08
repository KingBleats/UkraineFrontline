// Persistent feature-toggle configuration.
class UkraineFeatureConfig : JsonApiStruct
{
	protected static const string PROFILE_DIR = "$profile:UkraineFrontline";
	protected static const string PROFILE_PATH = "$profile:UkraineFrontline/feature_config.json";

	bool m_bEnablePvPvE = true;
	bool m_bEnableFPV = true;
	bool m_bEnableTacticalMarkers = true;
	bool m_bEnableAutoModDetect = true;
	bool m_bEnableAdminMenu = true;

	void UkraineFeatureConfig()
	{
		RegV("m_bEnablePvPvE");
		RegV("m_bEnableFPV");
		RegV("m_bEnableTacticalMarkers");
		RegV("m_bEnableAutoModDetect");
		RegV("m_bEnableAdminMenu");
	}

	static UkraineFeatureConfig LoadOrCreate()
	{
		UkraineFeatureConfig config = new UkraineFeatureConfig();
		FileIO.MakeDirectory(PROFILE_DIR);
		if (FileIO.FileExists(PROFILE_PATH) && config.LoadFromFile(PROFILE_PATH))
			return config;

		config.Save();
		return config;
	}

	bool IsFeatureEnabled(string featureId)
	{
		switch (featureId)
		{
			case "PvPvE": return m_bEnablePvPvE;
			case "FPV": return m_bEnableFPV;
			case "TacticalMarkers": return m_bEnableTacticalMarkers;
			case "AutoModDetect": return m_bEnableAutoModDetect;
			case "AdminMenu": return m_bEnableAdminMenu;
		}
		return false;
	}

	bool SetFeatureEnabled(string featureId, bool enabled)
	{
		switch (featureId)
		{
			case "PvPvE": m_bEnablePvPvE = enabled; return true;
			case "FPV": m_bEnableFPV = enabled; return true;
			case "TacticalMarkers": m_bEnableTacticalMarkers = enabled; return true;
			case "AutoModDetect": m_bEnableAutoModDetect = enabled; return true;
			case "AdminMenu": m_bEnableAdminMenu = enabled; return true;
		}
		return false;
	}

	void Save()
	{
		FileIO.MakeDirectory(PROFILE_DIR);
		SaveToFile(PROFILE_PATH);
	}
}
