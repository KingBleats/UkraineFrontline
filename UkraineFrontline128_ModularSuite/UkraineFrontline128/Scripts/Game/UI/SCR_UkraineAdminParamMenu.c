//------------------------------------------------------------------------------------------------
// SCR_UkraineAdminParamMenu.c
// Clean, admin-friendly Parameter Box & Faction Deployment Menu.
// Allows server admins to toggle mod modules on/off and swap faction/prefab keys live.
//------------------------------------------------------------------------------------------------

class SCR_UkraineAdminParamMenu : ChimeraMenuBase
{
	protected EditBoxWidget m_wBluforKey;
	protected EditBoxWidget m_wOpforKey;
	protected EditBoxWidget m_wThirdKey;
	protected EditBoxWidget m_wAiCap;
	protected EditBoxWidget m_wMaxSites;
	protected EditBoxWidget m_wOptionalDroneGuid;

	protected CheckBoxWidget m_wChkThirdPlayable;
	protected CheckBoxWidget m_wChkDroneBases;
	protected CheckBoxWidget m_wChkDroneHarass;
	protected CheckBoxWidget m_wChkEwJamming;
	protected CheckBoxWidget m_wChkCasevac;
	protected CheckBoxWidget m_wChkIsrCrash;
	protected CheckBoxWidget m_wChkTreeline;
	protected CheckBoxWidget m_wChkWideArsenal;
	protected CheckBoxWidget m_wChkAiScaling;

	protected ButtonWidget m_wBtnJoinBlufor;
	protected ButtonWidget m_wBtnJoinOpfor;
	protected ButtonWidget m_wBtnJoinThird;
	protected ButtonWidget m_wBtnSaveParams;
	protected ButtonWidget m_wBtnClose;

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		Widget root = GetRootWidget();
		if (!root)
			return;

		m_wBluforKey = EditBoxWidget.Cast(root.FindAnyWidget("Edit_BluforKey"));
		m_wOpforKey = EditBoxWidget.Cast(root.FindAnyWidget("Edit_OpforKey"));
		m_wThirdKey = EditBoxWidget.Cast(root.FindAnyWidget("Edit_ThirdKey"));
		m_wAiCap = EditBoxWidget.Cast(root.FindAnyWidget("Edit_AiCap"));
		m_wMaxSites = EditBoxWidget.Cast(root.FindAnyWidget("Edit_MaxSites"));
		m_wOptionalDroneGuid = EditBoxWidget.Cast(root.FindAnyWidget("Edit_OptionalDroneGuid"));

		m_wChkThirdPlayable = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_ThirdPlayable"));
		m_wChkDroneBases = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_DroneBases"));
		m_wChkDroneHarass = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_DroneHarass"));
		m_wChkEwJamming = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_EwJamming"));
		m_wChkCasevac = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_Casevac"));
		m_wChkIsrCrash = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_IsrCrash"));
		m_wChkTreeline = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_Treeline"));
		m_wChkWideArsenal = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_WideArsenal"));
		m_wChkAiScaling = CheckBoxWidget.Cast(root.FindAnyWidget("Chk_AiScaling"));

		m_wBtnJoinBlufor = ButtonWidget.Cast(root.FindAnyWidget("Btn_JoinBlufor"));
		m_wBtnJoinOpfor = ButtonWidget.Cast(root.FindAnyWidget("Btn_JoinOpfor"));
		m_wBtnJoinThird = ButtonWidget.Cast(root.FindAnyWidget("Btn_JoinThird"));
		m_wBtnSaveParams = ButtonWidget.Cast(root.FindAnyWidget("Btn_SaveParams"));
		m_wBtnClose = ButtonWidget.Cast(root.FindAnyWidget("Btn_Close"));

		PopulateFromCurrentConfig();
	}

	//------------------------------------------------------------------------------------------------
	protected void PopulateFromCurrentConfig()
	{
		SCR_UkrainePvPvEConflictComponent mgr = SCR_UkrainePvPvEConflictComponent.GetInstance();
		SCR_UkraineModularConfig cfg;
		if (mgr)
			cfg = mgr.GetConfig();
		else
			cfg = SCR_UkraineModularConfig.LoadOrCreate();

		if (!cfg)
			return;

		if (m_wBluforKey) m_wBluforKey.SetText(cfg.m_sBluforFactionKey);
		if (m_wOpforKey) m_wOpforKey.SetText(cfg.m_sOpforFactionKey);
		if (m_wThirdKey) m_wThirdKey.SetText(cfg.m_sThirdFactionKey);
		if (m_wAiCap) m_wAiCap.SetText(cfg.m_iAiHardCap.ToString());
		if (m_wMaxSites) m_wMaxSites.SetText(cfg.m_iMaxActiveGreyZoneSites.ToString());
		if (m_wOptionalDroneGuid) m_wOptionalDroneGuid.SetText(cfg.m_sOptionalDroneThreatPrefab);

		if (m_wChkThirdPlayable) m_wChkThirdPlayable.SetChecked(cfg.m_bThirdFactionPlayable);
		if (m_wChkDroneBases) m_wChkDroneBases.SetChecked(cfg.m_bEnableDroneBases);
		if (m_wChkDroneHarass) m_wChkDroneHarass.SetChecked(cfg.m_bEnableDroneHarassment);
		if (m_wChkEwJamming) m_wChkEwJamming.SetChecked(cfg.m_bEnableEwJamming);
		if (m_wChkCasevac) m_wChkCasevac.SetChecked(cfg.m_bEnableCasevacMissions);
		if (m_wChkIsrCrash) m_wChkIsrCrash.SetChecked(cfg.m_bEnableIsrCrashMissions);
		if (m_wChkTreeline) m_wChkTreeline.SetChecked(cfg.m_bEnableTreelineStrongpoints);
		if (m_wChkWideArsenal) m_wChkWideArsenal.SetChecked(cfg.m_bEnableWideOpenArsenals);
		if (m_wChkAiScaling) m_wChkAiScaling.SetChecked(cfg.m_bEnableDynamicAiScaling);
	}

	//------------------------------------------------------------------------------------------------
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w == m_wBtnClose)
		{
			Close();
			return true;
		}
		if (w == m_wBtnJoinBlufor && m_wBluforKey)
		{
			RequestFactionJoin(m_wBluforKey.GetText());
			Close();
			return true;
		}
		if (w == m_wBtnJoinOpfor && m_wOpforKey)
		{
			RequestFactionJoin(m_wOpforKey.GetText());
			Close();
			return true;
		}
		if (w == m_wBtnJoinThird && m_wThirdKey)
		{
			RequestFactionJoin(m_wThirdKey.GetText());
			Close();
			return true;
		}
		if (w == m_wBtnSaveParams)
		{
			ApplyAdminChanges();
			return true;
		}
		return super.OnClick(w, x, y, button);
	}

	//------------------------------------------------------------------------------------------------
	protected void RequestFactionJoin(string factionKey)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		SCR_PlayerFactionAffiliationComponent aff = SCR_PlayerFactionAffiliationComponent.Cast(
			pc.FindComponent(SCR_PlayerFactionAffiliationComponent)
		);
		Faction targetFaction = GetGame().GetFactionManager().GetFactionByKey(factionKey);
		if (aff && targetFaction)
			aff.RequestFaction(targetFaction);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyAdminChanges()
	{
		if (!SCR_Global.IsAdmin())
			return;

		SCR_UkraineModularConfig updated = new SCR_UkraineModularConfig();
		if (m_wBluforKey) updated.m_sBluforFactionKey = m_wBluforKey.GetText();
		if (m_wOpforKey) updated.m_sOpforFactionKey = m_wOpforKey.GetText();
		if (m_wThirdKey) updated.m_sThirdFactionKey = m_wThirdKey.GetText();
		if (m_wAiCap) updated.m_iAiHardCap = m_wAiCap.GetText().ToInt();
		if (m_wMaxSites) updated.m_iMaxActiveGreyZoneSites = m_wMaxSites.GetText().ToInt();
		if (m_wOptionalDroneGuid) updated.m_sOptionalDroneThreatPrefab = m_wOptionalDroneGuid.GetText();

		if (m_wChkThirdPlayable) updated.m_bThirdFactionPlayable = m_wChkThirdPlayable.IsChecked();
		if (m_wChkDroneBases) updated.m_bEnableDroneBases = m_wChkDroneBases.IsChecked();
		if (m_wChkDroneHarass) updated.m_bEnableDroneHarassment = m_wChkDroneHarass.IsChecked();
		if (m_wChkEwJamming) updated.m_bEnableEwJamming = m_wChkEwJamming.IsChecked();
		if (m_wChkCasevac) updated.m_bEnableCasevacMissions = m_wChkCasevac.IsChecked();
		if (m_wChkIsrCrash) updated.m_bEnableIsrCrashMissions = m_wChkIsrCrash.IsChecked();
		if (m_wChkTreeline) updated.m_bEnableTreelineStrongpoints = m_wChkTreeline.IsChecked();
		if (m_wChkWideArsenal) updated.m_bEnableWideOpenArsenals = m_wChkWideArsenal.IsChecked();
		if (m_wChkAiScaling) updated.m_bEnableDynamicAiScaling = m_wChkAiScaling.IsChecked();

		SCR_UkrainePvPvEConflictComponent mgr = SCR_UkrainePvPvEConflictComponent.GetInstance();
		if (mgr)
			mgr.ApplyNewConfigFromAdmin(updated);
	}
}
