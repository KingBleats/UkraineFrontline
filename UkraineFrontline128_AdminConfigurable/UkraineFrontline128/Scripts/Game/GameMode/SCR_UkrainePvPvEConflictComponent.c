//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Server-authoritative 128-slot PvPvE Conflict + Admin Parameter Replication
//------------------------------------------------------------------------------------------------

class UkraineGreyZoneSite
{
    vector m_vPos;
    IEntity m_Anchor;
    IEntity m_Target;
    IEntity m_CasevacUnit;
    bool m_bIsCasevac;
    bool m_bIsEwJammer;
    float m_fSpawnTime;
    ref array<IEntity> m_aEntities = {};
}

[ComponentEditorProps(category: "GameMode/UkraineFrontline128", description: "Admin-configurable PvPvE Conflict controller")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
    protected static SCR_UkrainePvPvEConflictComponent s_Instance;
    protected ref SCR_UkraineAdminParams m_Params;

    // Replicated live parameters for client Faction Select & Admin Parameter UI
    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepBluforKey = "US";

    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepBluforLabel = "BLUFOR // UKRAINE (UAF)";

    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepOpforKey = "USSR";

    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepOpforLabel = "OPFOR // RUSSIA (AFRF)";

    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepSeparatistKey = "FIA";

    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepSeparatistLabel = "3RD FORCE // SEPARATISTS";

    [RplProp(onRplName: "OnParamsReplicated")]
    bool m_bRepThirdFactionPlayable = false;

    [RplProp(onRplName: "OnParamsReplicated")]
    bool m_bRepDroneHarassment = true;

    [RplProp(onRplName: "OnParamsReplicated")]
    bool m_bRepCasevacMissions = true;

    [RplProp(onRplName: "OnParamsReplicated")]
    bool m_bRepEwJamming = true;

    [RplProp(onRplName: "OnParamsReplicated")]
    bool m_bRepWideOpenArsenal = true;

    [RplProp(onRplName: "OnParamsReplicated")]
    int m_iRepAiHardCap = 135;

    [RplProp(onRplName: "OnParamsReplicated")]
    int m_iRepMaxSites = 4;

    [RplProp(onRplName: "OnParamsReplicated")]
    float m_fRepHarassmentInterval = 45.0;

    [RplProp(onRplName: "OnParamsReplicated")]
    string m_sRepThreatPrefab = "{5A1B2C3D4E5F6071}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et";

    protected ref array<ref UkraineGreyZoneSite> m_aSites = {};
    protected float m_fSiteTick = 0;
    protected float m_fHarassTick = 0;

    //------------------------------------------------------------------------------------------------
    static SCR_UkrainePvPvEConflictComponent GetInstance()
    {
        return s_Instance;
    }

    //------------------------------------------------------------------------------------------------
    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        s_Instance = this;

        if (Replication.IsServer())
        {
            m_Params = SCR_UkraineConfigIO.LoadOrCreate();
            SyncParamsToRplProps();
            ApplyFactionAndArsenalRules();
            SetEventMask(owner, EntityEvent.FRAME);
        }
    }

    //------------------------------------------------------------------------------------------------
    protected void SyncParamsToRplProps()
    {
        if (!m_Params)
            return;

        m_sRepBluforKey = m_Params.m_sBluforFactionKey;
        m_sRepBluforLabel = m_Params.m_sBluforDisplayName;
        m_sRepOpforKey = m_Params.m_sOpforFactionKey;
        m_sRepOpforLabel = m_Params.m_sOpforDisplayName;
        m_sRepSeparatistKey = m_Params.m_sSeparatistFactionKey;
        m_sRepSeparatistLabel = m_Params.m_sSeparatistDisplayName;
        m_bRepThirdFactionPlayable = m_Params.m_bThirdFactionPlayable;
        m_bRepDroneHarassment = m_Params.m_bEnableDroneHarassment;
        m_bRepCasevacMissions = m_Params.m_bEnableCasevacMissions;
        m_bRepEwJamming = m_Params.m_bEnableEwJamming;
        m_bRepWideOpenArsenal = m_Params.m_bEnableWideOpenArsenal;
        m_iRepAiHardCap = m_Params.m_iGlobalAiHardCap;
        m_iRepMaxSites = m_Params.m_iMaxActiveGreyZoneSites;
        m_fRepHarassmentInterval = m_Params.m_fHarassmentIntervalSec;
        m_sRepThreatPrefab = m_Params.m_sIncomingDroneOrMortarPrefab;

        Replication.BumpMe();
    }

    //------------------------------------------------------------------------------------------------
    protected void OnParamsReplicated()
    {
        SCR_UkraineFactionSelectMenu activeMenu = SCR_UkraineFactionSelectMenu.GetActiveMenu();
        if (activeMenu)
            activeMenu.RefreshFromServerParams();
    }

    //------------------------------------------------------------------------------------------------
    // Server-side application of interchangeable factions & rankless arsenals
    protected void ApplyFactionAndArsenalRules()
    {
        SCR_FactionManager factionMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
        if (factionMgr)
        {
            SCR_Faction thirdFaction = SCR_Faction.Cast(factionMgr.GetFactionByKey(m_sRepSeparatistKey));
            if (thirdFaction)
                thirdFaction.SetIsPlayable(m_bRepThirdFactionPlayable);
        }
    }

    //------------------------------------------------------------------------------------------------
    // Admin RPC: Apply & persist live parameter box changes from Admin UI
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    void RpcAsk_ApplyAdminParameters(
        int senderPlayerId,
        string bluforKey,
        string opforKey,
        string sepKey,
        bool thirdPlayable,
        bool droneHarass,
        bool casevacOn,
        bool ewJamOn,
        bool wideArsenal,
        int aiCap,
        int maxSites,
        float harassSec,
        string threatPrefab)
    {
        if (!GetGame().GetPlayerManager().HasPlayerRole(senderPlayerId, EPlayerRole.ADMINISTRATOR))
        {
            Print("[UkraineFrontline128] Rejected unauthorized parameter update from PlayerID " + senderPlayerId, LogLevel.WARNING);
            return;
        }

        if (!m_Params)
            m_Params = new SCR_UkraineAdminParams();

        m_Params.m_sBluforFactionKey = bluforKey;
        m_Params.m_sOpforFactionKey = opforKey;
        m_Params.m_sSeparatistFactionKey = sepKey;
        m_Params.m_bThirdFactionPlayable = thirdPlayable;
        m_Params.m_bEnableDroneHarassment = droneHarass;
        m_Params.m_bEnableCasevacMissions = casevacOn;
        m_Params.m_bEnableEwJamming = ewJamOn;
        m_Params.m_bEnableWideOpenArsenal = wideArsenal;
        m_Params.m_iGlobalAiHardCap = Math.ClampInt(aiCap, 10, 250);
        m_Params.m_iMaxActiveGreyZoneSites = Math.ClampInt(maxSites, 0, 12);
        m_Params.m_fHarassmentIntervalSec = Math.Clamp(harassSec, 15.0, 300.0);
        if (threatPrefab != "")
            m_Params.m_sIncomingDroneOrMortarPrefab = threatPrefab;

        SCR_UkraineConfigIO.Save(m_Params);
        SyncParamsToRplProps();
        ApplyFactionAndArsenalRules();

        Print("[UkraineFrontline128] Admin PlayerID " + senderPlayerId + " saved & synced new game parameters.", LogLevel.NORMAL);
    }

    //------------------------------------------------------------------------------------------------
    // Player RPC: Switch faction via Faction Select Menu buttons
    [RplRpc(RplChannel.Reliable, RplRcver.Server)]
    void RpcAsk_JoinFactionByKey(int playerId, string targetFactionKey)
    {
        if (targetFactionKey == m_sRepSeparatistKey && !m_bRepThirdFactionPlayable)
            return;

        SCR_FactionManager factionMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
        if (!factionMgr)
            return;

        Faction targetFaction = factionMgr.GetFactionByKey(targetFactionKey);
        if (!targetFaction)
            return;

        SCR_PlayerFactionAffiliationComponent affil = SCR_PlayerFactionAffiliationComponent.Cast(
            GetGame().GetPlayerManager().GetPlayerController(playerId).FindComponent(SCR_PlayerFactionAffiliationComponent)
        );
        if (affil)
            affil.RequestFaction(targetFaction);
    }

    //------------------------------------------------------------------------------------------------
    override void EOnFrame(IEntity owner, float timeSlice)
    {
        if (!Replication.IsServer())
            return;

        m_fSiteTick += timeSlice;
        if (m_fSiteTick >= 30.0)
        {
            m_fSiteTick = 0;
            UpdateGreyZoneObjectives();
        }

        if (m_bRepDroneHarassment)
        {
            m_fHarassTick += timeSlice;
            if (m_fHarassTick >= m_fRepHarassmentInterval)
            {
                m_fHarassTick = 0;
                RunDroneKillZonePulse();
            }
        }
    }

    //------------------------------------------------------------------------------------------------
    // Dynamic Player-Count AI Scaling (protects 128-slot server tick rate)
    protected int ComputeScaledMaxSites()
    {
        int playerCount = GetGame().GetPlayerManager().GetPlayerCount();
        if (playerCount >= 100)
            return Math.Max(1, m_iRepMaxSites / 2);
        if (playerCount >= 65)
            return Math.Max(2, (m_iRepMaxSites * 3) / 4);
        return m_iRepMaxSites;
    }

    //------------------------------------------------------------------------------------------------
    protected void UpdateGreyZoneObjectives()
    {
        for (int i = m_aSites.Count() - 1; i >= 0; i--)
        {
            UkraineGreyZoneSite site = m_aSites[i];
            if (IsEntityDestroyedOrGone(site.m_Target))
            {
                RewardNearestBase(site.m_vPos, 650);
                CleanupSite(site);
                m_aSites.Remove(i);
            }
        }

        int allowedSites = ComputeScaledMaxSites();
        while (m_aSites.Count() < allowedSites)
        {
            if (!SpawnGreyZonePosadkaSite())
                break;
        }
    }

    //------------------------------------------------------------------------------------------------
    protected bool SpawnGreyZonePosadkaSite()
    {
        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign)
            return false;

        SCR_CampaignMilitaryBaseManager baseMgr = campaign.GetBaseManager();
        if (!baseMgr)
            return false;

        array<SCR_CampaignMilitaryBaseComponent> bases = {};
        baseMgr.GetBases(bases);
        if (bases.Count() < 2)
            return false;

        SCR_CampaignMilitaryBaseComponent b1 = bases.GetRandomElement();
        SCR_CampaignMilitaryBaseComponent b2 = bases.GetRandomElement();
        if (!b1 || !b2 || b1 == b2)
            return false;

        vector mid = vector.Lerp(b1.GetOwner().GetOrigin(), b2.GetOwner().GetOrigin(), Math.RandomFloat(0.3, 0.7));
        vector pos;
        if (!FindTreelineCoverPosition(mid, 120.0, 600.0, pos))
            return false;

        UkraineGreyZoneSite site = new UkraineGreyZoneSite();
        site.m_vPos = pos;
        site.m_bIsEwJammer = m_bRepEwJamming && (Math.RandomFloat01() < 0.35);
        site.m_bIsCasevac = m_bRepCasevacMissions && !site.m_bIsEwJammer && (Math.RandomFloat01() < 0.40);

        IEntity anchor = SpawnSafePrefab(m_Params.m_sAnchorCompositionPrefab, pos, Vector(Math.RandomFloat(0, 360), 0, 0));
        if (anchor)
            site.m_aEntities.Insert(anchor);

        site.m_Target = SpawnSafePrefab(m_Params.m_sObjectiveTargetPrefab, pos, Vector.Zero);
        if (site.m_Target)
            site.m_aEntities.Insert(site.m_Target);

        if (m_Params && !m_Params.m_aSeparatistSquadPrefabs.IsEmpty())
        {
            string squadPrefab = m_Params.m_aSeparatistSquadPrefabs.GetRandomElement();
            IEntity squad = SpawnSafePrefab(squadPrefab, pos + Vector(6, 0, 6), Vector.Zero);
            if (squad)
                site.m_aEntities.Insert(squad);
        }

        m_aSites.Insert(site);
        return true;
    }

    //------------------------------------------------------------------------------------------------
    protected void RunDroneKillZonePulse()
    {
        if (m_sRepThreatPrefab == "")
            return;

        array<int> players = {};
        GetGame().GetPlayerManager().GetPlayers(players);
        if (players.IsEmpty())
            return;

        foreach (UkraineGreyZoneSite site : m_aSites)
        {
            if (IsEntityDestroyedOrGone(site.m_Target))
                continue;

            foreach (int pid : players)
            {
                IEntity ent = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
                if (!ent)
                    continue;

                vector pPos = ent.GetOrigin();
                if (vector.Distance(site.m_vPos, pPos) > m_Params.m_fUavSpotRadiusMeters)
                    continue;

                if (HasOverheadCanopyOrRoof(pPos))
                    continue;

                // Acoustic warning to exposed player 3.5s before drone/mortar drop
                Rpc(RpcDo_DroneRotorWarning, pid);
                GetGame().GetCallqueue().CallLater(SpawnDelayedStrikeAt, 3500, false, pPos);
                break;
            }
        }
    }

    //------------------------------------------------------------------------------------------------
    [RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
    protected void RpcDo_DroneRotorWarning(int targetPlayerId)
    {
        if (SCR_PlayerController.GetLocalPlayerId() != targetPlayerId)
            return;

        SCR_HintManagerComponent.GetInstance().ShowCustomHint(
            "Overhead UAV/FPV rotor buzz detected! Get under tree cover or inside a building immediately!",
            "KILL-ZONE THREAT",
            4.0
        );
    }

    //------------------------------------------------------------------------------------------------
    protected void SpawnDelayedStrikeAt(vector targetPos)
    {
        if (!Replication.IsServer())
            return;
        vector dropPos = targetPos + Vector(Math.RandomFloat(-18, 18), 55.0, Math.RandomFloat(-18, 18));
        SpawnSafePrefab(m_sRepThreatPrefab, dropPos, Vector(0, -80, 0));
    }

    //------------------------------------------------------------------------------------------------
    protected bool HasOverheadCanopyOrRoof(vector pos)
    {
        TraceParam tr = new TraceParam();
        tr.Start = pos + Vector(0, 1.5, 0);
        tr.End = pos + Vector(0, 22.0, 0);
        tr.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
        return (GetGame().GetWorld().TraceMove(tr, null) < 1.0 && tr.TraceEnt != null);
    }

    //------------------------------------------------------------------------------------------------
    protected bool FindTreelineCoverPosition(vector origin, float minD, float maxD, out vector outPos)
    {
        BaseWorld world = GetGame().GetWorld();
        for (int i = 0; i < 50; i++)
        {
            float a = Math.RandomFloat(0, Math.PI2);
            float d = Math.RandomFloat(minD, maxD);
            float x = origin[0] + Math.Cos(a) * d;
            float z = origin[2] + Math.Sin(a) * d;
            float y = world.GetSurfaceY(x, z);
            if (y <= world.GetOceanBaseHeight() + 1.5)
                continue;

            vector candidate = Vector(x, y, z);
            if (HasOverheadCanopyOrRoof(candidate))
            {
                outPos = candidate;
                return true;
            }
        }
        return false;
    }

    //------------------------------------------------------------------------------------------------
    protected bool IsEntityDestroyedOrGone(IEntity ent)
    {
        if (!ent)
            return true;
        SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.Cast(ent.FindComponent(SCR_DamageManagerComponent));
        return (dmg && dmg.GetState() == EDamageState.DESTROYED);
    }

    //------------------------------------------------------------------------------------------------
    protected void RewardNearestBase(vector pos, int supplies)
    {
        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign || !campaign.GetBaseManager())
            return;
        SCR_CampaignMilitaryBaseComponent nearest = campaign.GetBaseManager().FindClosestBase(pos);
        if (nearest)
            nearest.AddSupplies(supplies);
    }

    //------------------------------------------------------------------------------------------------
    protected void CleanupSite(UkraineGreyZoneSite site)
    {
        if (!site)
            return;
        foreach (IEntity e : site.m_aEntities)
        {
            if (e)
                SCR_EntityHelper.DeleteEntityAndChildren(e);
        }
        site.m_aEntities.Clear();
    }

    //------------------------------------------------------------------------------------------------
    protected IEntity SpawnSafePrefab(string prefabPath, vector pos, vector angles)
    {
        if (prefabPath == "")
            return null;
        Resource res = Resource.Load(prefabPath);
        if (!res || !res.IsValid())
            return null;

        EntitySpawnParams p = new EntitySpawnParams();
        p.TransformMode = TransformMode.WORLD;
        Math3D.AnglesToMatrix(angles, p.Transform);
        p.Transform[3] = pos;
        return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), p);
    }
}
