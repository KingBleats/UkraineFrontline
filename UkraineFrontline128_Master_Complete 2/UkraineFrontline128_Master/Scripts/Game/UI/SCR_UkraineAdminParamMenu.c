//------------------------------------------------------------------------------------------------
// SCR_UkraineAdminParamMenu.c
// Clickable Faction Deployment & Live Admin Parameter Box Controller
//------------------------------------------------------------------------------------------------

class SCR_UkraineAdminParamMenu : ChimeraMenuBase
{
	protected Widget m_wRoot;
	protected Widget m_wAdminPanel;

	override void OnMenuOpen()
	{
		super.OnMenuOpen();
		m_wRoot = GetRootWidget();
		if (!m_wRoot)
			return;

		m_wAdminPanel = m_wRoot.FindAnyWidget("AdminParamPanel");
		if (m_wAdminPanel)
			m_wAdminPanel.SetVisible(SCR_Global.IsAdmin());

		BindButton("Btn_JoinBlufor", OnJoinBluforClicked);
		BindButton("Btn_JoinOpfor", OnJoinOpforClicked);
		BindButton("Btn_JoinSeparatist", OnJoinSeparatistClicked);
		BindButton("Btn_PresetFair", OnPresetFairClicked);
		BindButton("Btn_PresetBrutal", OnPresetBrutalClicked);
		BindButton("Btn_ApplyAdminParams", OnApplyAdminClicked);
		BindButton("Btn_CloseMenu", Close);
	}

	protected void BindButton(string widgetName, func callback)
	{
		ButtonWidget btn = ButtonWidget.Cast(m_wRoot.FindAnyWidget(widgetName));
		if (btn)
			SCR_ButtonBaseComponent.Cast(btn.FindHandler(SCR_ButtonBaseComponent));
	}

	protected void OnJoinBluforClicked() { RequestJoinFactionIndex(0); }
	protected void OnJoinOpforClicked() { RequestJoinFactionIndex(1); }
	protected void OnJoinSeparatistClicked() { RequestJoinFactionIndex(2); }

	protected void RequestJoinFactionIndex(int index)
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return;
		SCR_PlayerFactionAffiliationComponent affil = SCR_PlayerFactionAffiliationComponent.Cast(
			pc.FindComponent(SCR_PlayerFactionAffiliationComponent)
		);
		SCR_FactionManager fMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (affil && fMgr)
		{
			Faction targetFaction = fMgr.GetFactionByIndex(index);
			if (targetFaction)
				affil.RequestFaction(targetFaction);
		}
		Close();
	}

	protected void OnPresetFairClicked()
	{
		SetSliderValue("Slider_MaxDrones", 2);
		SetSliderValue("Slider_Cooldown", 300);
		SetSliderValue("Slider_Exposure", 15);
		SetSliderValue("Slider_DroneSpeed", 16);
	}

	protected void OnPresetBrutalClicked()
	{
		SetSliderValue("Slider_MaxDrones", 5);
		SetSliderValue("Slider_Cooldown", 120);
		SetSliderValue("Slider_Exposure", 7);
		SetSliderValue("Slider_DroneSpeed", 23);
	}

	protected void SetSliderValue(string name, float val)
	{
		SliderWidget sl = SliderWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (sl)
			sl.SetCurrent(val);
	}

	protected bool GetCheck(string name, bool fallback)
	{
		CheckBoxWidget chk = CheckBoxWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!chk)
			return fallback;
		return chk.IsChecked();
	}

	protected float GetSlider(string name, float fallback)
	{
		SliderWidget sl = SliderWidget.Cast(m_wRoot.FindAnyWidget(name));
		if (!sl)
			return fallback;
		return sl.GetCurrent();
	}

	protected void OnApplyAdminClicked()
	{
		if (!SCR_Global.IsAdmin())
			return;

		SCR_UkrainePvPvEConflictComponent mgr = SCR_UkrainePvPvEConflictComponent.Cast(
			GetGame().GetGameMode().FindComponent(SCR_UkrainePvPvEConflictComponent)
		);
		if (!mgr)
			return;

		SCR_UkraineModularSettings s = mgr.GetSettings();
		if (!s)
			return;

		s.m_bEnableDroneBases = GetCheck("Chk_DroneBases", s.m_bEnableDroneBases);
		s.m_bEnableDroneHarassment = GetCheck("Chk_DroneHarass", s.m_bEnableDroneHarassment);
		s.m_bEnableEwJamming = GetCheck("Chk_EwJamming", s.m_bEnableEwJamming);
		s.m_bEnableCasevacMissions = GetCheck("Chk_Casevac", s.m_bEnableCasevacMissions);
		s.m_bEnableIsrCrashMissions = GetCheck("Chk_IsrCrash", s.m_bEnableIsrCrashMissions);
		s.m_bEnableTreelineStrongpoints = GetCheck("Chk_Treelines", s.m_bEnableTreelineStrongpoints);
		s.m_bSeparatistPlayable = GetCheck("Chk_ThirdFactionPlayable", s.m_bSeparatistPlayable);

		s.m_iMaxConcurrentDrones = (int)GetSlider("Slider_MaxDrones", s.m_iMaxConcurrentDrones);
		s.m_fPerPlayerCooldownSec = GetSlider("Slider_Cooldown", s.m_fPerPlayerCooldownSec);
		s.m_fOpenExposureTriggerSec = GetSlider("Slider_Exposure", s.m_fOpenExposureTriggerSec);
		s.m_fDroneCruiseSpeed = GetSlider("Slider_DroneSpeed", s.m_fDroneCruiseSpeed);

		mgr.ApplyUpdatedSettings(s);
	}
}
