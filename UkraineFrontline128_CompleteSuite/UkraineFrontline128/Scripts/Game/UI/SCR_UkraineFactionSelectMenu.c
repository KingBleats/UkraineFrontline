//------------------------------------------------------------------------------------------------
// SCR_UkraineFactionSelectMenu.c
// Upgraded tactical deployment & faction selection terminal (sas_faction_select style)
//------------------------------------------------------------------------------------------------

class SCR_UkraineFactionSelectMenu : ChimeraMenuBase
{
    protected TextWidget m_wBluforCount;
    protected TextWidget m_wOpforCount;
    protected TextWidget m_wSepCount;
    protected TextWidget m_wServerStatus;
    protected SCR_InputButtonComponent m_BtnJoinBlufor;
    protected SCR_InputButtonComponent m_BtnJoinOpfor;
    protected SCR_InputButtonComponent m_BtnJoinSeparatist;

    override void OnMenuOpen()
    {
        super.OnMenuOpen();
        Widget root = GetRootWidget();
        if (!root)
            return;

        m_wBluforCount = TextWidget.Cast(root.FindAnyWidget("TxtBluforCount"));
        m_wOpforCount = TextWidget.Cast(root.FindAnyWidget("TxtOpforCount"));
        m_wSepCount = TextWidget.Cast(root.FindAnyWidget("TxtSepCount"));
        m_wServerStatus = TextWidget.Cast(root.FindAnyWidget("TxtServerStatus"));

        m_BtnJoinBlufor = SCR_InputButtonComponent.GetInputButtonComponent("BtnJoinBlufor", root);
        m_BtnJoinOpfor = SCR_InputButtonComponent.GetInputButtonComponent("BtnJoinOpfor", root);
        m_BtnJoinSeparatist = SCR_InputButtonComponent.GetInputButtonComponent("BtnJoinSeparatist", root);

        if (m_BtnJoinBlufor)
            m_BtnJoinBlufor.m_OnActivated.Insert(OnSelectBlufor);
        if (m_BtnJoinOpfor)
            m_BtnJoinOpfor.m_OnActivated.Insert(OnSelectOpfor);
        if (m_BtnJoinSeparatist)
            m_BtnJoinSeparatist.m_OnActivated.Insert(OnSelectSeparatist);

        RefreshFactionCounts();
    }

    protected void RefreshFactionCounts()
    {
        SCR_UkraineFrontlineJsonData cfg = SCR_UkraineConfigLoader.GetConfig();
        FactionManager fm = GetGame().GetFactionManager();
        if (!fm)
            return;

        SCR_Faction blu = SCR_Faction.Cast(fm.GetFactionByKey(cfg.m_sBluforFactionKey));
        SCR_Faction opf = SCR_Faction.Cast(fm.GetFactionByKey(cfg.m_sOpforFactionKey));
        SCR_Faction sep = SCR_Faction.Cast(fm.GetFactionByKey(cfg.m_sSeparatistFactionKey));

        if (m_wBluforCount && blu)
            m_wBluforCount.SetText(string.Format("%1 OPERATORS", blu.GetPlayerCount()));
        if (m_wOpforCount && opf)
            m_wOpforCount.SetText(string.Format("%1 OPERATORS", opf.GetPlayerCount()));
        if (m_wSepCount)
        {
            if (cfg.m_bSeparatistPlayable && sep)
                m_wSepCount.SetText(string.Format("%1 INSURGENTS", sep.GetPlayerCount()));
            else
                m_wSepCount.SetText("AI HOSTILE — 3RD PARTY");
        }

        if (m_BtnJoinSeparatist)
            m_BtnJoinSeparatist.SetEnabled(cfg.m_bSeparatistPlayable);
    }

    protected void OnSelectBlufor()
    {
        RequestJoinFaction(SCR_UkraineConfigLoader.GetConfig().m_sBluforFactionKey);
    }

    protected void OnSelectOpfor()
    {
        RequestJoinFaction(SCR_UkraineConfigLoader.GetConfig().m_sOpforFactionKey);
    }

    protected void OnSelectSeparatist()
    {
        SCR_UkraineFrontlineJsonData cfg = SCR_UkraineConfigLoader.GetConfig();
        if (cfg.m_bSeparatistPlayable)
            RequestJoinFaction(cfg.m_sSeparatistFactionKey);
    }

    protected void RequestJoinFaction(string factionKey)
    {
        SCR_PlayerFactionAffiliationComponent aff = SCR_PlayerFactionAffiliationComponent.Cast(
            GetGame().GetPlayerController().FindComponent(SCR_PlayerFactionAffiliationComponent)
        );
        Faction f = GetGame().GetFactionManager().GetFactionByKey(factionKey);
        if (aff && f)
            aff.RequestFaction(f);

        Close();
    }
}
