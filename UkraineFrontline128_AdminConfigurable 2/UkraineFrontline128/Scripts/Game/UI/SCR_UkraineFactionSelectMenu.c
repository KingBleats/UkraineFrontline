//------------------------------------------------------------------------------------------------
// SCR_UkraineFactionSelectMenu.c
// Clickable Faction Deployment Screen + Live In-Game Admin Parameter Settings Box
//------------------------------------------------------------------------------------------------

class SCR_UkraineFactionSelectMenu : ChimeraMenuBase
{
    protected static SCR_UkraineFactionSelectMenu s_ActiveMenu;

    // Faction Deployment Buttons & Labels
    protected ButtonWidget m_BtnJoinBlufor;
    protected ButtonWidget m_BtnJoinOpfor;
    protected ButtonWidget m_BtnJoinSeparatist;
    protected ButtonWidget m_BtnOpenAdminPanel;
    protected ButtonWidget m_BtnCloseMenu;

    protected TextWidget m_TxtBluforTitle;
    protected TextWidget m_TxtOpforTitle;
    protected TextWidget m_TxtSeparatistTitle;
    protected TextWidget m_TxtSeparatistStatus;

    // Admin Parameter Box Modal Widgets
    protected Widget m_AdminParamPanel;
    protected EditBoxWidget m_EditBluforKey;
    protected EditBoxWidget m_EditOpforKey;
    protected EditBoxWidget m_EditSeparatistKey;
    protected EditBoxWidget m_EditAiCap;
    protected EditBoxWidget m_EditMaxSites;
    protected EditBoxWidget m_EditHarassSec;
    protected EditBoxWidget m_EditThreatPrefab;

    protected ButtonWidget m_BtnToggleThirdFaction;
    protected ButtonWidget m_BtnToggleDrones;
    protected ButtonWidget m_BtnToggleCasevac;
    protected ButtonWidget m_BtnToggleEwJam;
    protected ButtonWidget m_BtnToggleArsenal;
    protected ButtonWidget m_BtnApplyAdminParams;
    protected ButtonWidget m_BtnCloseAdminPanel;

    protected TextWidget m_TxtToggleThirdFaction;
    protected TextWidget m_TxtToggleDrones;
    protected TextWidget m_TxtToggleCasevac;
    protected TextWidget m_TxtToggleEwJam;
    protected TextWidget m_TxtToggleArsenal;

    // Local staged toggle states inside Admin Box
    protected bool m_bStagedThirdPlayable;
    protected bool m_bStagedDrones;
    protected bool m_bStagedCasevac;
    protected bool m_bStagedEwJam;
    protected bool m_bStagedArsenal;

    //------------------------------------------------------------------------------------------------
    static SCR_UkraineFactionSelectMenu GetActiveMenu()
    {
        return s_ActiveMenu;
    }

    //------------------------------------------------------------------------------------------------
    override void OnMenuOpen()
    {
        super.OnMenuOpen();
        s_ActiveMenu = this;

        Widget root = GetRootWidget();
        if (!root)
            return;

        // Bind Faction Select Buttons
        m_BtnJoinBlufor = ButtonWidget.Cast(root.FindAnyWidget("Btn_JoinBlufor"));
        m_BtnJoinOpfor = ButtonWidget.Cast(root.FindAnyWidget("Btn_JoinOpfor"));
        m_BtnJoinSeparatist = ButtonWidget.Cast(root.FindAnyWidget("Btn_JoinSeparatist"));
        m_BtnOpenAdminPanel = ButtonWidget.Cast(root.FindAnyWidget("Btn_OpenAdminPanel"));
        m_BtnCloseMenu = ButtonWidget.Cast(root.FindAnyWidget("Btn_CloseMenu"));

        m_TxtBluforTitle = TextWidget.Cast(root.FindAnyWidget("Txt_BluforTitle"));
        m_TxtOpforTitle = TextWidget.Cast(root.FindAnyWidget("Txt_OpforTitle"));
        m_TxtSeparatistTitle = TextWidget.Cast(root.FindAnyWidget("Txt_SeparatistTitle"));
        m_TxtSeparatistStatus = TextWidget.Cast(root.FindAnyWidget("Txt_SeparatistStatus"));

        // Bind Admin Parameter Panel & Controls
        m_AdminParamPanel = root.FindAnyWidget("AdminParamPanel");
        m_EditBluforKey = EditBoxWidget.Cast(root.FindAnyWidget("Edit_BluforKey"));
        m_EditOpforKey = EditBoxWidget.Cast(root.FindAnyWidget("Edit_OpforKey"));
        m_EditSeparatistKey = EditBoxWidget.Cast(root.FindAnyWidget("Edit_SeparatistKey"));
        m_EditAiCap = EditBoxWidget.Cast(root.FindAnyWidget("Edit_AiCap"));
        m_EditMaxSites = EditBoxWidget.Cast(root.FindAnyWidget("Edit_MaxSites"));
        m_EditHarassSec = EditBoxWidget.Cast(root.FindAnyWidget("Edit_HarassSec"));
        m_EditThreatPrefab = EditBoxWidget.Cast(root.FindAnyWidget("Edit_ThreatPrefab"));

        m_BtnToggleThirdFaction = ButtonWidget.Cast(root.FindAnyWidget("Btn_ToggleThirdFaction"));
        m_BtnToggleDrones = ButtonWidget.Cast(root.FindAnyWidget("Btn_ToggleDrones"));
        m_BtnToggleCasevac = ButtonWidget.Cast(root.FindAnyWidget("Btn_ToggleCasevac"));
        m_BtnToggleEwJam = ButtonWidget.Cast(root.FindAnyWidget("Btn_ToggleEwJam"));
        m_BtnToggleArsenal = ButtonWidget.Cast(root.FindAnyWidget("Btn_ToggleArsenal"));
        m_BtnApplyAdminParams = ButtonWidget.Cast(root.FindAnyWidget("Btn_ApplyAdminParams"));
        m_BtnCloseAdminPanel = ButtonWidget.Cast(root.FindAnyWidget("Btn_CloseAdminPanel"));

        m_TxtToggleThirdFaction = TextWidget.Cast(root.FindAnyWidget("Txt_ToggleThirdFaction"));
        m_TxtToggleDrones = TextWidget.Cast(root.FindAnyWidget("Txt_ToggleDrones"));
        m_TxtToggleCasevac = TextWidget.Cast(root.FindAnyWidget("Txt_ToggleCasevac"));
        m_TxtToggleEwJam = TextWidget.Cast(root.FindAnyWidget("Txt_ToggleEwJam"));
        m_TxtToggleArsenal = TextWidget.Cast(root.FindAnyWidget("Txt_ToggleArsenal"));

        // Show Admin Settings button only to logged-in Server Admins
        bool isAdmin = GetGame().GetPlayerManager().HasPlayerRole(SCR_PlayerController.GetLocalPlayerId(), EPlayerRole.ADMINISTRATOR);
        if (m_BtnOpenAdminPanel)
            m_BtnOpenAdminPanel.SetVisible(isAdmin);

        if (m_AdminParamPanel)
            m_AdminParamPanel.SetVisible(false);

        RefreshFromServerParams();
    }

    //------------------------------------------------------------------------------------------------
    override void OnMenuClose()
    {
        s_ActiveMenu = null;
        super.OnMenuClose();
    }

    //------------------------------------------------------------------------------------------------
    void RefreshFromServerParams()
    {
        SCR_UkrainePvPvEConflictComponent mgr = SCR_UkrainePvPvEConflictComponent.GetInstance();
        if (!mgr)
            return;

        if (m_TxtBluforTitle)
            m_TxtBluforTitle.SetText(mgr.m_sRepBluforLabel);
        if (m_TxtOpforTitle)
            m_TxtOpforTitle.SetText(mgr.m_sRepOpforLabel);
        if (m_TxtSeparatistTitle)
            m_TxtSeparatistTitle.SetText(mgr.m_sRepSeparatistLabel);

        if (m_TxtSeparatistStatus)
        {
            if (mgr.m_bRepThirdFactionPlayable)
                m_TxtSeparatistStatus.SetText("STATUS: PLAYABLE 3-WAY PvPvE");
            else
                m_TxtSeparatistStatus.SetText("STATUS: HOSTILE AI INSURGENTS");
        }

        if (m_BtnJoinSeparatist)
            m_BtnJoinSeparatist.SetEnabled(mgr.m_bRepThirdFactionPlayable);

        // Populate Admin Box fields with live replicated server parameters
        if (m_EditBluforKey) m_EditBluforKey.SetText(mgr.m_sRepBluforKey);
        if (m_EditOpforKey) m_EditOpforKey.SetText(mgr.m_sRepOpforKey);
        if (m_EditSeparatistKey) m_EditSeparatistKey.SetText(mgr.m_sRepSeparatistKey);
        if (m_EditAiCap) m_EditAiCap.SetText(mgr.m_iRepAiHardCap.ToString());
        if (m_EditMaxSites) m_EditMaxSites.SetText(mgr.m_iRepMaxSites.ToString());
        if (m_EditHarassSec) m_EditHarassSec.SetText(mgr.m_fRepHarassmentInterval.ToString());
        if (m_EditThreatPrefab) m_EditThreatPrefab.SetText(mgr.m_sRepThreatPrefab);

        m_bStagedThirdPlayable = mgr.m_bRepThirdFactionPlayable;
        m_bStagedDrones = mgr.m_bRepDroneHarassment;
        m_bStagedCasevac = mgr.m_bRepCasevacMissions;
        m_bStagedEwJam = mgr.m_bRepEwJamming;
        m_bStagedArsenal = mgr.m_bRepWideOpenArsenal;

        RefreshAdminToggleLabels();
    }

    //------------------------------------------------------------------------------------------------
    protected void RefreshAdminToggleLabels()
    {
        if (m_TxtToggleThirdFaction)
            m_TxtToggleThirdFaction.SetText("3RD FACTION PLAYABLE: " + BoolToOnOff(m_bStagedThirdPlayable));
        if (m_TxtToggleDrones)
            m_TxtToggleDrones.SetText("FPV / MORTAR HARASSMENT: " + BoolToOnOff(m_bStagedDrones));
        if (m_TxtToggleCasevac)
            m_TxtToggleCasevac.SetText("CASEVAC MISSIONS: " + BoolToOnOff(m_bStagedCasevac));
        if (m_TxtToggleEwJam)
            m_TxtToggleEwJam.SetText("EW GPS SPOOFING: " + BoolToOnOff(m_bStagedEwJam));
        if (m_TxtToggleArsenal)
            m_TxtToggleArsenal.SetText("WIDE-OPEN ARSENALS: " + BoolToOnOff(m_bStagedArsenal));
    }

    //------------------------------------------------------------------------------------------------
    protected string BoolToOnOff(bool val)
    {
        if (val)
            return "ON";
        return "OFF";
    }

    //------------------------------------------------------------------------------------------------
    override bool OnClick(Widget w, int x, int y, int button)
    {
        SCR_UkrainePvPvEConflictComponent mgr = SCR_UkrainePvPvEConflictComponent.GetInstance();
        int localPid = SCR_PlayerController.GetLocalPlayerId();

        if (w == m_BtnJoinBlufor && mgr)
        {
            mgr.Rpc(mgr.RpcAsk_JoinFactionByKey, localPid, mgr.m_sRepBluforKey);
            Close();
            return true;
        }
        if (w == m_BtnJoinOpfor && mgr)
        {
            mgr.Rpc(mgr.RpcAsk_JoinFactionByKey, localPid, mgr.m_sRepOpforKey);
            Close();
            return true;
        }
        if (w == m_BtnJoinSeparatist && mgr && mgr.m_bRepThirdFactionPlayable)
        {
            mgr.Rpc(mgr.RpcAsk_JoinFactionByKey, localPid, mgr.m_sRepSeparatistKey);
            Close();
            return true;
        }
        if (w == m_BtnCloseMenu)
        {
            Close();
            return true;
        }
        if (w == m_BtnOpenAdminPanel && m_AdminParamPanel)
        {
            RefreshFromServerParams();
            m_AdminParamPanel.SetVisible(true);
            return true;
        }
        if (w == m_BtnCloseAdminPanel && m_AdminParamPanel)
        {
            m_AdminParamPanel.SetVisible(false);
            return true;
        }

        // Admin Parameter Toggle Buttons
        if (w == m_BtnToggleThirdFaction)
        {
            m_bStagedThirdPlayable = !m_bStagedThirdPlayable;
            RefreshAdminToggleLabels();
            return true;
        }
        if (w == m_BtnToggleDrones)
        {
            m_bStagedDrones = !m_bStagedDrones;
            RefreshAdminToggleLabels();
            return true;
        }
        if (w == m_BtnToggleCasevac)
        {
            m_bStagedCasevac = !m_bStagedCasevac;
            RefreshAdminToggleLabels();
            return true;
        }
        if (w == m_BtnToggleEwJam)
        {
            m_bStagedEwJam = !m_bStagedEwJam;
            RefreshAdminToggleLabels();
            return true;
        }
        if (w == m_BtnToggleArsenal)
        {
            m_bStagedArsenal = !m_bStagedArsenal;
            RefreshAdminToggleLabels();
            return true;
        }

        // Apply & Save Admin Parameters RPC
        if (w == m_BtnApplyAdminParams && mgr)
        {
            string bKey = m_EditBluforKey.GetText();
            string oKey = m_EditOpforKey.GetText();
            string sKey = m_EditSeparatistKey.GetText();
            int aiCap = m_EditAiCap.GetText().ToInt();
            int maxSites = m_EditMaxSites.GetText().ToInt();
            float harassSec = m_EditHarassSec.GetText().ToFloat();
            string threatGuid = m_EditThreatPrefab.GetText();

            mgr.Rpc(
                mgr.RpcAsk_ApplyAdminParameters,
                localPid,
                bKey,
                oKey,
                sKey,
                m_bStagedThirdPlayable,
                m_bStagedDrones,
                m_bStagedCasevac,
                m_bStagedEwJam,
                m_bStagedArsenal,
                aiCap,
                maxSites,
                harassSec,
                threatGuid
            );

            if (m_AdminParamPanel)
                m_AdminParamPanel.SetVisible(false);
            return true;
        }

        return super.OnClick(w, x, y, button);
    }
}
