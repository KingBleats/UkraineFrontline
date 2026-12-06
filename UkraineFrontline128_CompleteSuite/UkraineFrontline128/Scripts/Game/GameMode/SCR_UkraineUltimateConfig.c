//------------------------------------------------------------------------------------------------
// SCR_UkraineUltimateConfig.c
// Hot-reloadable JSON config loader for 128-slot Ukraine PvPvE Conflict
//------------------------------------------------------------------------------------------------

class SCR_UkraineFrontlineJsonData : JsonApiStruct
{
    string m_sConfigVersion = "2.4.0";
    bool m_bEnableWideOpenArsenal = true;
    bool m_bEnforceThreeWayHostility = true;
    string m_sBluforFactionKey = "UAF";
    string m_sOpforFactionKey = "AFRF";
    string m_sSeparatistFactionKey = "FIA";
    bool m_bSeparatistPlayable = false;

    int m_iHardAiCap128 = 145;
    int m_iLowPopPlayerThreshold = 32;
    int m_iHighPopPlayerThreshold = 96;
    int m_iMaxSitesLowPop = 6;
    int m_iMaxSitesHighPop = 3;

    float m_fHarassmentIntervalSec = 45.0;
    float m_fUavSpotRadiusMeters = 1250.0;
    float m_fEwJammerRadiusMeters = 850.0;
    float m_fEwMarkerDriftMeters = 240.0;

    float m_fCasevacBleedoutSec = 480.0;
    int m_iCasevacSupplyReward = 1400;
    int m_iIsrBlackBoxSupplyReward = 1100;
    float m_fIsrDownloadTimeSec = 45.0;

    string m_sIncomingThreatPrefab = "{922F95F91943F69A}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et";
    string m_sAnchorComposition = "{7A1B2C3D4E5F6071}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";
    ref array<string> m_aSeparatistGroupPrefabs = {};

    void SCR_UkraineFrontlineJsonData()
    {
        RegV("m_sConfigVersion");
        RegV("m_bEnableWideOpenArsenal");
        RegV("m_bEnforceThreeWayHostility");
        RegV("m_sBluforFactionKey");
        RegV("m_sOpforFactionKey");
        RegV("m_sSeparatistFactionKey");
        RegV("m_bSeparatistPlayable");
        RegV("m_iHardAiCap128");
        RegV("m_iLowPopPlayerThreshold");
        RegV("m_iHighPopPlayerThreshold");
        RegV("m_iMaxSitesLowPop");
        RegV("m_iMaxSitesHighPop");
        RegV("m_fHarassmentIntervalSec");
        RegV("m_fUavSpotRadiusMeters");
        RegV("m_fEwJammerRadiusMeters");
        RegV("m_fEwMarkerDriftMeters");
        RegV("m_fCasevacBleedoutSec");
        RegV("m_iCasevacSupplyReward");
        RegV("m_iIsrBlackBoxSupplyReward");
        RegV("m_fIsrDownloadTimeSec");
        RegV("m_sIncomingThreatPrefab");
        RegV("m_sAnchorComposition");
        RegV("m_aSeparatistGroupPrefabs");
    }
}

class SCR_UkraineConfigLoader
{
    protected static const string PROFILE_DIR = "$profile:UkraineFrontline";
    protected static const string PROFILE_PATH = "$profile:UkraineFrontline/frontline_128_config.json";
    protected static ref SCR_UkraineFrontlineJsonData s_Instance;

    static SCR_UkraineFrontlineJsonData GetConfig()
    {
        if (s_Instance)
            return s_Instance;

        s_Instance = new SCR_UkraineFrontlineJsonData();
        FileIO.MakeDirectory(PROFILE_DIR);

        if (FileIO.FileExists(PROFILE_PATH))
        {
            s_Instance.LoadFromFile(PROFILE_PATH);
            Print("[UkraineFrontline] Loaded server config from " + PROFILE_PATH, LogLevel.NORMAL);
        }
        else
        {
            s_Instance.PackToFile(PROFILE_PATH);
            Print("[UkraineFrontline] Exported default config to " + PROFILE_PATH, LogLevel.NORMAL);
        }
        return s_Instance;
    }

    static void ReloadConfig()
    {
        s_Instance = null;
        GetConfig();
    }
}
