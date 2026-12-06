//------------------------------------------------------------------------------------------------
// SCR_UkraineModularConfig.c
// Dependency-free JSON configuration & safe prefab fallback resolver
//------------------------------------------------------------------------------------------------

class SCR_UkraineModularSettings : JsonApiStruct
{
      string m_sBluforFactionKey = "US";
      string m_sOpforFactionKey = "USSR";
      string m_sSeparatistFactionKey = "FIA";
      bool m_bSeparatistPlayable = false;

      bool m_bEnableDroneBases = true;
      bool m_bEnableDroneHarassment = true;
      bool m_bEnableEwJamming = true;
      bool m_bEnableCasevacMissions = true;
      bool m_bEnableIsrCrashMissions = true;
      bool m_bEnableTreelineStrongpoints = true;
      bool m_bEnableWideOpenArsenals = true;
      bool m_bEnableDynamicAiScaling = true;

      int m_iGlobalAiHardCap = 140;
      int m_iMaxConcurrentSites = 4;
      int m_iMaxConcurrentDrones = 3;
      float m_fPerPlayerCooldownSec = 240.0;
      float m_fOpenExposureTriggerSec = 12.0;
      float m_fBaseSafeZoneRadius = 450.0;
      float m_fDroneCruiseSpeed = 17.5;
      float m_fUavSpotRadius = 1150.0;
      float m_fEwJammerRadius = 850.0;

      // Leave blank "" to use Inspector fallback prefabs, or paste {GUID}Prefabs/... for WCS/RHS/FPVUR
      string m_sCustomFpvDronePrefab = "";
      string m_sCustomAnchorPrefab = "";
      string m_sCustomSeparatistSquadPrefab = "";
      string m_sCustomObjectiveTargetPrefab = "";

      void SCR_UkraineModularSettings()
      {
            RegV("m_sBluforFactionKey");
            RegV("m_sOpforFactionKey");
            RegV("m_sSeparatistFactionKey");
            RegV("m_bSeparatistPlayable");
            RegV("m_bEnableDroneBases");
            RegV("m_bEnableDroneHarassment");
            RegV("m_bEnableEwJamming");
            RegV("m_bEnableCasevacMissions");
            RegV("m_bEnableIsrCrashMissions");
            RegV("m_bEnableTreelineStrongpoints");
            RegV("m_bEnableWideOpenArsenals");
            RegV("m_bEnableDynamicAiScaling");
            RegV("m_iGlobalAiHardCap");
            RegV("m_iMaxConcurrentSites");
            RegV("m_iMaxConcurrentDrones");
            RegV("m_fPerPlayerCooldownSec");
            RegV("m_fOpenExposureTriggerSec");
            RegV("m_fBaseSafeZoneRadius");
            RegV("m_fDroneCruiseSpeed");
            RegV("m_fUavSpotRadius");
            RegV("m_fEwJammerRadius");
            RegV("m_sCustomFpvDronePrefab");
            RegV("m_sCustomAnchorPrefab");
            RegV("m_sCustomSeparatistSquadPrefab");
            RegV("m_sCustomObjectiveTargetPrefab");
      }
}

class SCR_UkraineConfigLoader
{
      protected static const string PROFILE_DIR = "$profile:UkrainePvPvE";
      protected static const string PROFILE_PATH = "$profile:UkrainePvPvE/frontline_128_config.json";

      static SCR_UkraineModularSettings LoadSettings()
      {
            SCR_UkraineModularSettings settings = new SCR_UkraineModularSettings();
            FileIO.MakeDirectory(PROFILE_DIR);

            if (FileIO.FileExists(PROFILE_PATH) && settings.LoadFromFile(PROFILE_PATH))
            {
                  Print("[UkraineFrontline128] Loaded config from " + PROFILE_PATH, LogLevel.NORMAL);
            }
            else
            {
                  SaveSettings(settings);
                  Print("[UkraineFrontline128] Created default config at " + PROFILE_PATH, LogLevel.NORMAL);
            }
            return settings;
      }

      static void SaveSettings(SCR_UkraineModularSettings settings)
      {
            if (!settings)
                  return;

            FileIO.MakeDirectory(PROFILE_DIR);
            settings.SaveToFile(PROFILE_PATH);
      }

      static ResourceName ResolveSafePrefab(string customGuid, ResourceName vanillaFallback)
      {
            if (!customGuid.IsEmpty())
            {
                  Resource res = Resource.Load(customGuid);
                  if (res && res.IsValid())
                        return customGuid;

                  Print("[UkraineFrontline128] Optional prefab missing or invalid (" + customGuid + "), using fallback: " + vanillaFallback, LogLevel.WARNING);
            }
            return vanillaFallback;
      }
}
