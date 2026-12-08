// Central runtime registry for optional Ukraine Frontline systems.
class UkraineFeatureDefinition
{
	string m_sId;
	string m_sDisplayName;
	bool m_bEnabled;
}

class UkraineFeatureManager
{
	protected static ref UkraineFeatureManager s_Instance;
	protected ref map<string, ref UkraineFeatureDefinition> m_mFeatures = new map<string, ref UkraineFeatureDefinition>();
	protected ref UkraineFeatureConfig m_Config;
	protected bool m_bInitialized;

	static UkraineFeatureManager GetInstance()
	{
		if (!s_Instance)
		{
			s_Instance = new UkraineFeatureManager();
			s_Instance.Initialize();
		}
		return s_Instance;
	}

	void Initialize()
	{
		if (m_bInitialized)
			return;

		m_Config = UkraineFeatureConfig.LoadOrCreate();
		RegisterFeature("PvPvE", "PvPvE conflict and objectives", m_Config.m_bEnablePvPvE);
		RegisterFeature("FPV", "Autonomous FPV drone system", m_Config.m_bEnableFPV);
		RegisterFeature("TacticalMarkers", "Tactical map markers", m_Config.m_bEnableTacticalMarkers);
		RegisterFeature("AutoModDetect", "Optional mod and prefab detection", m_Config.m_bEnableAutoModDetect);
		RegisterFeature("AdminMenu", "Administrator parameter menu", m_Config.m_bEnableAdminMenu);
		m_bInitialized = true;
	}

	void RegisterFeature(string featureId, string displayName, bool enabledByDefault = true)
	{
		if (featureId.IsEmpty())
			return;

		UkraineFeatureDefinition definition;
		if (m_mFeatures.Find(featureId, definition))
		{
			definition.m_sDisplayName = displayName;
			return;
		}

		definition = new UkraineFeatureDefinition();
		definition.m_sId = featureId;
		definition.m_sDisplayName = displayName;
		definition.m_bEnabled = enabledByDefault;
		m_mFeatures.Insert(featureId, definition);
	}

	bool IsFeatureEnabled(string featureId)
	{
		UkraineFeatureDefinition definition;
		return m_mFeatures.Find(featureId, definition) && definition.m_bEnabled;
	}

	bool SetFeatureEnabled(string featureId, bool enabled)
	{
		UkraineFeatureDefinition definition;
		if (!m_mFeatures.Find(featureId, definition))
			return false;

		definition.m_bEnabled = enabled;
		if (!m_Config)
			m_Config = UkraineFeatureConfig.LoadOrCreate();
		m_Config.SetFeatureEnabled(featureId, enabled);
		m_Config.Save();
		return true;
	}

	array<string> GetRegisteredFeatureIds()
	{
		array<string> ids = {};
		foreach (string featureId, UkraineFeatureDefinition definition : m_mFeatures)
			ids.Insert(featureId);
		return ids;
	}
}
