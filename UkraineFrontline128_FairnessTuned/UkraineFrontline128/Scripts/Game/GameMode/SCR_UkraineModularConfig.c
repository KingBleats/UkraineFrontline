//------------------------------------------------------------------------------------------------
// SCR_UkraineModularConfig.c
// Modular configuration with live Admin Parameter Box dials for Drone Fairness & Intensity
//------------------------------------------------------------------------------------------------

class UkraineModularSettings
{
    // Core Module Toggles
    bool m_bEnableDroneBases = true;
    bool m_bEnableDroneHarassment = true;
    bool m_bEnableEwJamming = true;
    bool m_bEnableCasevacMissions = true;
    bool m_bEnableIsrCrashMissions = true;
    bool m_bEnableTreelineStrongpoints = true;
    bool m_bEnableWideOpenArsenals = true;
    bool m_bEnableDynamicAiScaling = true;

    // Faction Keys (Interchangeable with Vanilla, WCS, or RHS)
    string m_sBluforFactionKey = "US";
    string m_sOpforFactionKey = "USSR";
    string m_sSeparatistFactionKey = "FIA";
    bool m_bSeparatistPlayable = false;

    // 128-Player Server & AI Limits
    int m_iGlobalAiHardCap = 140;
    int m_iMaxActiveSites = 4;

    // Drone Fairness & Intensity Dials (Prevents Spawn-Camping & Spam)
    int m_iMaxConcurrentDrones = 3;          // Hard server-wide cap of airborne AI FPVs
    float m_fPerPlayerCooldownSec = 240.0;   // Immunity timer (sec) after being targeted
    float m_fOpenExposureTriggerSec = 12.0;  // Continuous seconds in open before launch
    float m_fBaseSafeZoneRadius = 500.0;     // Safe radius (m) around friendly bases
    float m_fDroneCruiseSpeed = 17.5;        // Flight speed (m/s) - lower = easier to shoot down
    float m_fUavSpotRadius = 1100.0;         // Max detection radius (m) from UAV Nest

    // Optional Mod Prefab GUIDs (Leave blank for safe vanilla fallback)
    string m_sCustomFpvDronePrefab = "";
    string m_sCustomEwJammerPrefab = "";
    string m_sCustomIsrWreckPrefab = "";
}

class SCR_UkraineConfigLoader
{
    static const string CONFIG_PATH = "$profile:UkrainePvPvE/frontline_128_config.json";

    static ref UkraineModularSettings LoadOrCreate()
    {
        UkraineModularSettings settings = new UkraineModularSettings();
        FileIO.MakeDirectory("$profile:UkrainePvPvE");

        if (FileIO.FileExists(CONFIG_PATH))
        {
            SCR_JsonLoadContext loadCtx = new SCR_JsonLoadContext();
            if (loadCtx.LoadFromFile(CONFIG_PATH))
                loadCtx.ReadValue("Settings", settings);
        }
        else
        {
            Save(settings);
        }
        return settings;
    }

    static void Save(UkraineModularSettings settings)
    {
        if (!settings)
            return;

        FileIO.MakeDirectory("$profile:UkrainePvPvE");
        SCR_JsonSaveContext saveCtx = new SCR_JsonSaveContext();
        saveCtx.WriteValue("Settings", settings);
        saveCtx.SaveToFile(CONFIG_PATH);
    }

    static ResourceName ResolveSafePrefab(string customGuid, ResourceName fallbackVanilla)
    {
        if (customGuid != "")
        {
            Resource res = Resource.Load(customGuid);
            if (res && res.IsValid())
                return customGuid;
        }
        return fallbackVanilla;
    }
}
