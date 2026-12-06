//------------------------------------------------------------------------------------------------
// SCR_UkraineAdminParamMenu.c
// Live Admin Parameter Box controller for module toggles, factions, and drone fairness dials
//------------------------------------------------------------------------------------------------

class SCR_UkraineAdminParamMenu : ChimeraMenuBase
{
    protected UkraineModularSettings m_Settings;

    // Module Toggle Checkboxes
    protected CheckBoxWidget m_ChkDroneBases;
    protected CheckBoxWidget m_ChkDroneHarassment;
    protected CheckBoxWidget m_ChkEwJamming;
    protected CheckBoxWidget m_ChkCasevac;
    protected CheckBoxWidget m_ChkIsrCrash;
    protected CheckBoxWidget m_ChkTreelines;
    protected CheckBoxWidget m_ChkWideArsenal;
    protected CheckBoxWidget m_ChkDynamicAi;
    protected CheckBoxWidget m_ChkSeparatistPlayable;

    // Faction & Prefab EditBoxes
    protected EditBoxWidget m_EditBlufor;
    protected EditBoxWidget m_EditOpfor;
    protected EditBoxWidget m_EditSeparatist;
    protected EditBoxWidget m_EditDronePrefab;

    // Fairness & Intensity Dials (Sliders / EditBoxes)
    protected EditBoxWidget m_EditMaxDrones;
    protected EditBoxWidget m_EditCooldownSec;
    protected EditBoxWidget m_EditExposureSec;
    protected EditBoxWidget m_EditSafeZoneRadius;
    protected EditBoxWidget m_EditDroneSpeed;
    protected EditBoxWidget m_EditGlobalAiCap;

    override void OnMenuOpen()
    {
        super.OnMenuOpen();
        m_Settings = SCR_UkraineConfigLoader.LoadOrCreate();
        Widget root = GetRootWidget();
        if (!root)
            return;

        // Bind Module Checkboxes
        m_ChkDroneBases = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_DroneBases"));
        m_ChkDroneHarassment = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_DroneHarassment"));
        m_ChkEwJamming = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_EwJamming"));
        m_ChkCasevac = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_Casevac"));
        m_ChkIsrCrash = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_IsrCrash"));
        m_ChkTreelines = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_Treelines"));
        m_ChkWideArsenal = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_WideArsenal"));
        m_ChkDynamicAi = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_DynamicAi"));
        m_ChkSeparatistPlayable = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_SeparatistPlayable"));

        // Bind Faction & Prefab Inputs
        m_EditBlufor = EditBoxWidget.Cast(root.FindAnyWidget("Edit_BluforKey"));
        m_EditOpfor = EditBoxWidget.Cast(root.FindAnyWidget("Edit_OpforKey"));
        m_EditSeparatist = EditBoxWidget.Cast(root.FindAnyWidget("Edit_SeparatistKey"));
        m_EditDronePrefab = EditBoxWidget.Cast(root.FindAnyWidget("Edit_DronePrefab"));

        // Bind Fairness & Difficulty Dials
        m_EditMaxDrones = EditBoxWidget.Cast(root.FindAnyWidget("Edit_MaxDrones"));
        m_EditCooldownSec = EditBoxWidget.Cast(root.FindAnyWidget("Edit_CooldownSec"));
        m_EditExposureSec = EditBoxWidget.Cast(root.FindAnyWidget("Edit_ExposureSec"));
        m_EditSafeZoneRadius = EditBoxWidget.Cast(root.FindAnyWidget("Edit_SafeZoneRadius"));
        m_EditDroneSpeed = EditBoxWidget.Cast(root.FindAnyWidget("Edit_DroneSpeed"));
        m_EditGlobalAiCap = EditBoxWidget.Cast(root.FindAnyWidget("Edit_GlobalAiCap"));

        PopulateUIFromSettings();
    }

    protected void PopulateUIFromSettings()
    {
        if (m_ChkDroneBases) m_ChkDroneBases.SetChecked(m_Settings.m_bEnableDroneBases);
        if (m_ChkDroneHarassment) m_ChkDroneHarassment.SetChecked(m_Settings.m_bEnableDroneHarassment);
        if (m_ChkEwJamming) m_ChkEwJamming.SetChecked(m_Settings.m_bEnableEwJamming);
        if (m_ChkCasevac) m_ChkCasevac.SetChecked(m_Settings.m_bEnableCasevacMissions);
        if (m_ChkIsrCrash) m_ChkIsrCrash.SetChecked(m_Settings.m_bEnableIsrCrashMissions);
        if (m_ChkTreelines) m_ChkTreelines.SetChecked(m_Settings.m_bEnableTreelineStrongpoints);
        if (m_ChkWideArsenal) m_ChkWideArsenal.SetChecked(m_Settings.m_bEnableWideOpenArsenals);
        if (m_ChkDynamicAi) m_ChkDynamicAi.SetChecked(m_Settings.m_bEnableDynamicAiScaling);
        if (m_ChkSeparatistPlayable) m_ChkSeparatistPlayable.SetChecked(m_Settings.m_bSeparatistPlayable);

        if (m_EditBlufor) m_EditBlufor.SetText(m_Settings.m_sBluforFactionKey);
        if (m_EditOpfor) m_EditOpfor.SetText(m_Settings.m_sOpforFactionKey);
        if (m_EditSeparatist) m_EditSeparatist.SetText(m_Settings.m_sSeparatistFactionKey);
        if (m_EditDronePrefab) m_EditDronePrefab.SetText(m_Settings.m_sCustomFpvDronePrefab);

        if (m_EditMaxDrones) m_EditMaxDrones.SetText(m_Settings.m_iMaxConcurrentDrones.ToString());
        if (m_EditCooldownSec) m_EditCooldownSec.SetText(m_Settings.m_fPerPlayerCooldownSec.ToString());
        if (m_EditExposureSec) m_EditExposureSec.SetText(m_Settings.m_fOpenExposureTriggerSec.ToString());
        if (m_EditSafeZoneRadius) m_EditSafeZoneRadius.SetText(m_Settings.m_fBaseSafeZoneRadius.ToString());
        if (m_EditDroneSpeed) m_EditDroneSpeed.SetText(m_Settings.m_fDroneCruiseSpeed.ToString());
        if (m_EditGlobalAiCap) m_EditGlobalAiCap.SetText(m_Settings.m_iGlobalAiHardCap.ToString());
    }

    // Presets for 1-Click Balance Tuning ("Chill / Fair" vs "Brutal Realism")
    void ApplyPreset_FairBalance()
    {
        m_Settings.m_iMaxConcurrentDrones = 2;
        m_Settings.m_fPerPlayerCooldownSec = 300.0;
        m_Settings.m_fOpenExposureTriggerSec = 15.0;
        m_Settings.m_fBaseSafeZoneRadius = 600.0;
        m_Settings.m_fDroneCruiseSpeed = 16.0;
        PopulateUIFromSettings();
    }

    void ApplyPreset_BrutalRealism()
    {
        m_Settings.m_iMaxConcurrentDrones = 5;
        m_Settings.m_fPerPlayerCooldownSec = 120.0;
        m_Settings.m_fOpenExposureTriggerSec = 7.0;
        m_Settings.m_fBaseSafeZoneRadius = 350.0;
        m_Settings.m_fDroneCruiseSpeed = 23.0;
        PopulateUIFromSettings();
    }

    override bool OnClick(Widget w, int x, int y, int button)
    {
        string name = w.GetName();

        if (name == "Btn_PresetFair")
        {
            ApplyPreset_FairBalance();
            return true;
        }
        if (name == "Btn_PresetBrutal")
        {
            ApplyPreset_BrutalRealism();
            return true;
        }
        if (name == "Btn_SaveAdminParams")
        {
            ReadSettingsFromUI();
            SCR_UkraineConfigLoader.Save(m_Settings);
            Close();
            return true;
        }
        if (name == "Btn_CloseMenu")
        {
            Close();
            return true;
        }
        return super.OnClick(w, x, y, button);
    }

    protected void ReadSettingsFromUI()
    {
        if (m_ChkDroneBases) m_Settings.m_bEnableDroneBases = m_ChkDroneBases.IsChecked();
        if (m_ChkDroneHarassment) m_Settings.m_bEnableDroneHarassment = m_ChkDroneHarassment.IsChecked();
        if (m_ChkEwJamming) m_Settings.m_bEnableEwJamming = m_ChkEwJamming.IsChecked();
        if (m_ChkCasevac) m_Settings.m_bEnableCasevacMissions = m_ChkCasevac.IsChecked();
        if (m_ChkIsrCrash) m_Settings.m_bEnableIsrCrashMissions = m_ChkIsrCrash.IsChecked();
        if (m_ChkTreelines) m_Settings.m_bEnableTreelineStrongpoints = m_ChkTreelines.IsChecked();
        if (m_ChkWideArsenal) m_Settings.m_bEnableWideOpenArsenals = m_ChkWideArsenal.IsChecked();
        if (m_ChkDynamicAi) m_Settings.m_bEnableDynamicAiScaling = m_ChkDynamicAi.IsChecked();
        if (m_ChkSeparatistPlayable) m_Settings.m_bSeparatistPlayable = m_ChkSeparatistPlayable.IsChecked();

        if (m_EditBlufor && m_EditBlufor.GetText() != "") m_Settings.m_sBluforFactionKey = m_EditBlufor.GetText();
        if (m_EditOpfor && m_EditOpfor.GetText() != "") m_Settings.m_sOpforFactionKey = m_EditOpfor.GetText();
        if (m_EditSeparatist && m_EditSeparatist.GetText() != "") m_Settings.m_sSeparatistFactionKey = m_EditSeparatist.GetText();
        if (m_EditDronePrefab) m_Settings.m_sCustomFpvDronePrefab = m_EditDronePrefab.GetText();

        if (m_EditMaxDrones) m_Settings.m_iMaxConcurrentDrones = Math.ClampInt(m_EditMaxDrones.GetText().ToInt(), 1, 12);
        if (m_EditCooldownSec) m_Settings.m_fPerPlayerCooldownSec = Math.Clamp(m_EditCooldownSec.GetText().ToFloat(), 30.0, 900.0);
        if (m_EditExposureSec) m_Settings.m_fOpenExposureTriggerSec = Math.Clamp(m_EditExposureSec.GetText().ToFloat(), 3.0, 60.0);
        if (m_EditSafeZoneRadius) m_Settings.m_fBaseSafeZoneRadius = Math.Clamp(m_EditSafeZoneRadius.GetText().ToFloat(), 150.0, 1500.0);
        if (m_EditDroneSpeed) m_Settings.m_fDroneCruiseSpeed = Math.Clamp(m_EditDroneSpeed.GetText().ToFloat(), 8.0, 35.0);
        if (m_EditGlobalAiCap) m_Settings.m_iGlobalAiHardCap = Math.ClampInt(m_EditGlobalAiCap.GetText().ToInt(), 20, 250);
    }
}
