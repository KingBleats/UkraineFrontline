//------------------------------------------------------------------------------------------------
// SCR_UkraineJsonConfig.c
// Runtime JSON config loader for 128-player dedicated server tuning without recompiling
//------------------------------------------------------------------------------------------------

class UkraineHardcoreJson : JsonApiStruct
{
	bool forceFirstPerson = true;
	bool enableKillZoneWarnings = true;
	float supplyRewardMultiplier = 1.25;

	void UkraineHardcoreJson()
	{
		RegV("forceFirstPerson");
		RegV("enableKillZoneWarnings");
		RegV("supplyRewardMultiplier");
	}
}

class UkraineSiteEntryJson : JsonApiStruct
{
	string siteName;
	string siteType;
	bool requireTreelineCover;
	float maxSlopeDeg;
	int supplyReward;
	string anchorComposition;
	string targetObjectPrefab;
	ref array<string> defenderGroups = {};

	void UkraineSiteEntryJson()
	{
		RegV("siteName");
		RegV("siteType");
		RegV("requireTreelineCover");
		RegV("maxSlopeDeg");
		RegV("supplyReward");
		RegV("anchorComposition");
		RegV("targetObjectPrefab");
		RegV("defenderGroups");
	}
}

class UkraineRulesRootJson : JsonApiStruct
{
	int maxPlayers = 128;
	int maxConcurrentSites = 5;
	int maxTotalFIAAI = 48;
	float harassmentIntervalSec = 50.0;
	float uavSpotRadiusMeters = 1150.0;
	float ewJammerRadiusMeters = 850.0;
	float siteMaintenanceIntervalSec = 35.0;
	float corpseCleanupDelaySec = 240.0;
	ref UkraineHardcoreJson hardcoreSettings = new UkraineHardcoreJson();
	ref array<ref UkraineSiteEntryJson> sites = {};

	void UkraineRulesRootJson()
	{
		RegV("maxPlayers");
		RegV("maxConcurrentSites");
		RegV("maxTotalFIAAI");
		RegV("harassmentIntervalSec");
		RegV("uavSpotRadiusMeters");
		RegV("ewJammerRadiusMeters");
		RegV("siteMaintenanceIntervalSec");
		RegV("corpseCleanupDelaySec");
		RegV("hardcoreSettings");
		RegV("sites");
	}
}
