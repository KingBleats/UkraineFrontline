//------------------------------------------------------------------------------------------------
// SCR_UkraineAutoModRegistry.c
// Reads auto-detection candidate pools from frontline_128_config.json and auto-populates
// drone, separatist squad, warhead, and arsenal prefabs for plug-and-play mod support.
//------------------------------------------------------------------------------------------------

class SCR_UkraineAutoModConfigData
{
	bool m_bEnableAutoModDetection = true;
	ref array<string> m_aAutoDetectFpvDroneCandidates = {};
	ref array<string> m_aAutoDetectSeparatistSquadCandidates = {};
	ref array<string> m_aAutoDetectWarheadExplosionCandidates = {};
	ref array<string> m_aAutoDetectAirburstCandidates = {};
	ref array<string> m_aAutoDetectArsenalCandidates = {};
}

class SCR_UkraineAutoModRegistry
{
	protected static ref SCR_UkraineAutoModConfigData s_ConfigData;
	protected static ref array<ResourceName> s_aActiveFpvDrones = {};
	protected static ref array<ResourceName> s_aActiveArsenalPrefabs = {};
	protected static ResourceName s_sResolvedWarheadPrefab;
	protected static ResourceName s_sResolvedAirburstPrefab;
	protected static bool s_bInitialized = false;

	//------------------------------------------------------------------------------------------------
	static void Initialize(string configPath = "$profile:UkrainePvPvE/frontline_128_config.json")
	{
		s_ConfigData = new SCR_UkraineAutoModConfigData();

		SCR_JsonLoadContext loadCtx = new SCR_JsonLoadContext();
		if (FileIO.FileExists(configPath) && loadCtx.LoadFromFile(configPath))
		{
			loadCtx.ReadValue("m_bEnableAutoModDetection", s_ConfigData.m_bEnableAutoModDetection);
			loadCtx.ReadValue("m_aAutoDetectFpvDroneCandidates", s_ConfigData.m_aAutoDetectFpvDroneCandidates);
			loadCtx.ReadValue("m_aAutoDetectSeparatistSquadCandidates", s_ConfigData.m_aAutoDetectSeparatistSquadCandidates);
			loadCtx.ReadValue("m_aAutoDetectWarheadExplosionCandidates", s_ConfigData.m_aAutoDetectWarheadExplosionCandidates);
			loadCtx.ReadValue("m_aAutoDetectAirburstCandidates", s_ConfigData.m_aAutoDetectAirburstCandidates);
			loadCtx.ReadValue("m_aAutoDetectArsenalCandidates", s_ConfigData.m_aAutoDetectArsenalCandidates);
		}

		RefreshAll();
		s_bInitialized = true;
	}

	//------------------------------------------------------------------------------------------------
	static void RefreshAll()
	{
		if (!s_ConfigData)
			return;

		array<ResourceName> candidates = {};

		// 1. FPV Drones
		SCR_UkraineAutoModDetector.StringArrayToResourceArray(s_ConfigData.m_aAutoDetectFpvDroneCandidates, candidates);
		SCR_UkraineAutoModDetector.ResolveValidPrefabs(candidates, s_aActiveFpvDrones);

		// 2. Warhead & Airburst Effects
		SCR_UkraineAutoModDetector.StringArrayToResourceArray(s_ConfigData.m_aAutoDetectWarheadExplosionCandidates, candidates);
		s_sResolvedWarheadPrefab = SCR_UkraineAutoModDetector.ResolveFirstAvailable(candidates);

		SCR_UkraineAutoModDetector.StringArrayToResourceArray(s_ConfigData.m_aAutoDetectAirburstCandidates, candidates);
		s_sResolvedAirburstPrefab = SCR_UkraineAutoModDetector.ResolveFirstAvailable(candidates);

		// 3. Arsenal Items & Drones
		SCR_UkraineAutoModDetector.StringArrayToResourceArray(s_ConfigData.m_aAutoDetectArsenalCandidates, candidates);
		SCR_UkraineAutoModDetector.ResolveValidPrefabs(candidates, s_aActiveArsenalPrefabs);

		Print(string.Format("[UkraineFrontline AutoMod] Detected %1 FPV drone(s), %2 arsenal item(s).",
			s_aActiveFpvDrones.Count(), s_aActiveArsenalPrefabs.Count()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void EnsureInitialized()
	{
		if (!s_bInitialized)
			Initialize();
	}

	//------------------------------------------------------------------------------------------------
	static void ApplyToConflictSettings(SCR_UkraineModularSettings settings)
	{
		EnsureInitialized();
		if (!settings || !s_ConfigData || !s_ConfigData.m_bEnableAutoModDetection)
			return;

		array<ResourceName> candidates = {};

		if (!s_aActiveFpvDrones.IsEmpty())
			settings.m_sCustomFpvDronePrefab = s_aActiveFpvDrones.GetRandomElement();

		SCR_UkraineAutoModDetector.StringArrayToResourceArray(s_ConfigData.m_aAutoDetectSeparatistSquadCandidates, candidates);
		ResourceName squad = SCR_UkraineAutoModDetector.ResolveFirstAvailable(candidates);
		if (!squad.IsEmpty())
			settings.m_sCustomSeparatistSquadPrefab = squad;
	}

	//------------------------------------------------------------------------------------------------
	static ResourceName GetRandomActiveFpvDrone(ResourceName fallback = ResourceName.Empty)
	{
		EnsureInitialized();
		if (!s_aActiveFpvDrones.IsEmpty())
			return s_aActiveFpvDrones.GetRandomElement();
		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	static ResourceName GetWarheadExplosionPrefab(ResourceName fallback = ResourceName.Empty)
	{
		EnsureInitialized();
		if (!s_sResolvedWarheadPrefab.IsEmpty())
			return s_sResolvedWarheadPrefab;
		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	static ResourceName GetAirburstPrefab(ResourceName fallback = ResourceName.Empty)
	{
		EnsureInitialized();
		if (!s_sResolvedAirburstPrefab.IsEmpty())
			return s_sResolvedAirburstPrefab;
		return fallback;
	}

	//------------------------------------------------------------------------------------------------
	static void GetDetectedArsenalPrefabs(out array<ResourceName> outPrefabs)
	{
		EnsureInitialized();
		if (!outPrefabs)
			outPrefabs = new array<ResourceName>();
		else
			outPrefabs.Clear();

		foreach (ResourceName res : s_aActiveArsenalPrefabs)
			outPrefabs.Insert(res);
	}
}
