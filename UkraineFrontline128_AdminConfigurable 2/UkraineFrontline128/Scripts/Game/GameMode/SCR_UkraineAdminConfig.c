//------------------------------------------------------------------------------------------------
// SCR_UkraineAdminConfig.c
// Minimal-dependency JSON config + runtime parameter container
//------------------------------------------------------------------------------------------------

class SCR_UkraineAdminParams : JsonApiStruct
{
    string m_sConfigVersion = "2.0-MinimalAdmin";
    string m_sBluforFactionKey = "US";
    string m_sBluforDisplayName = "BLUFOR // UKRAINE (UAF)";
    string m_sOpforFactionKey = "USSR";
    string m_sOpforDisplayName = "OPFOR // RUSSIA (AFRF)";
    string m_sSeparatistFactionKey = "FIA";
    string m_sSeparatistDisplayName = "3RD FORCE // SEPARATISTS";

    bool m_bThirdFactionPlayable = false;
    bool m_bEnableDroneHarassment = true;
    bool m_bEnableCasevacMissions = true;
    bool m_bEnableEwJamming = true;
    bool m_bEnableWideOpenArsenal = true;

    int m_iGlobalAiHardCap = 135;
    int m_iMaxActiveGreyZoneSites = 4;
    float m_fHarassmentIntervalSec = 45.0;
    float m_fUavSpotRadiusMeters = 1150.0;
    float m_fEwJamRadiusMeters = 850.0;

    string m_sIncomingDroneOrMortarPrefab = "{5A1B2C3D4E5F6071}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et";
    string m_sAnchorCompositionPrefab = "{7B8C9D0E1F2A3B4C}Prefabs/Compositions/Ukraine_Posadka_Anchor.et";
    string m_sObjectiveTargetPrefab = "{3C4D5E6F7A8B9C0D}Prefabs/Props/Military/Comms/FieldRadio_01.et";
    string m_sCasevacCasualtyPrefab = "{2B3C4D5E6F7A8B9C}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
    ref array<string> m_aSeparatistSquadPrefabs = {
        "{1A2B3C4D5E6F7A8B}Prefabs/Groups/INDFOR/Group_FIA_FireTeam.et"
    };

    //------------------------------------------------------------------------------------------------
    void SCR_UkraineAdminParams()
    {
        RegV("m_sConfigVersion");
        RegV("m_sBluforFactionKey");
        RegV("m_sBluforDisplayName");
        RegV("m_sOpforFactionKey");
        RegV("m_sOpforDisplayName");
        RegV("m_sSeparatistFactionKey");
        RegV("m_sSeparatistDisplayName");
        RegV("m_bThirdFactionPlayable");
        RegV("m_bEnableDroneHarassment");
        RegV("m_bEnableCasevacMissions");
        RegV("m_bEnableEwJamming");
        RegV("m_bEnableWideOpenArsenal");
        RegV("m_iGlobalAiHardCap");
        RegV("m_iMaxActiveGreyZoneSites");
        RegV("m_fHarassmentIntervalSec");
        RegV("m_fUavSpotRadiusMeters");
        RegV("m_fEwJamRadiusMeters");
        RegV("m_sIncomingDroneOrMortarPrefab");
        RegV("m_sAnchorCompositionPrefab");
        RegV("m_sObjectiveTargetPrefab");
        RegV("m_sCasevacCasualtyPrefab");
        RegV("m_aSeparatistSquadPrefabs");
    }
}

class SCR_UkraineConfigIO
{
    static const string PROFILE_DIR = "$profile:UkrainePvPvE";
    static const string PROFILE_PATH = "$profile:UkrainePvPvE/frontline_128_config.json";
    static const string DEFAULT_ADDON_PATH = "{9D8C7B6A5F4E3D2C}Configs/UkrainePvPvE/frontline_128_config.json";

    //------------------------------------------------------------------------------------------------
    static SCR_UkraineAdminParams LoadOrCreate()
    {
        SCR_UkraineAdminParams params = new SCR_UkraineAdminParams();
        FileIO.MakeDirectory(PROFILE_DIR);

        if (FileIO.FileExists(PROFILE_PATH))
        {
            params.LoadFromFile(PROFILE_PATH);
            Print("[UkraineFrontline128] Loaded admin parameters from profile JSON.", LogLevel.NORMAL);
        }
        else
        {
            Save(params);
            Print("[UkraineFrontline128] Created default profile JSON at " + PROFILE_PATH, LogLevel.NORMAL);
        }
        return params;
    }

    //------------------------------------------------------------------------------------------------
    static void Save(SCR_UkraineAdminParams params)
    {
        if (!params)
            return;
        FileIO.MakeDirectory(PROFILE_DIR);
        params.SaveToFile(PROFILE_PATH);
    }
}
