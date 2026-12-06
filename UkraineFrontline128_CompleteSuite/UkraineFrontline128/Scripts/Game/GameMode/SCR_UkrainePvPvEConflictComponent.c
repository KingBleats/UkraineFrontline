//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Core 128-player Hardcore PvPvE Conflict Manager with Scalable AI, Posadka Spawning & FPV Threats
//------------------------------------------------------------------------------------------------

enum EUkraineSiteArchetype
{
    UAV_PILOT_NEST,
    EW_JAMMER_STATION,
    POSADKA_STRONGPOINT,
    HIDDEN_SUPPLY_CACHE
}

class UkraineActiveStrongpoint
{
    int m_iSiteId;
    EUkraineSiteArchetype m_eType;
    vector m_vPosition;
    IEntity m_AnchorEntity;
    IEntity m_ObjectiveTarget;
    ref array<IEntity> m_aSpawnedEntities = {};
    int m_iSupplyReward = 600;
    bool m_bActive = true;
}

[ComponentEditorProps(category: "GameMode/UkraineFrontline", description: "128-Player PvPvE Conflict & Drone Harassment")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
    [Attribute("{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et", UIWidgets.ResourcePickerThumbnail, "Defend Waypoint", "et")]
    protected ResourceName m_sDefendWaypointPrefab;

    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Destructible UAV/EW Antenna Target", "et")]
    protected ResourceName m_sAntennaTargetPrefab;

    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Destructible Ammo/Fuel Cache Target", "et")]
    protected ResourceName m_sCacheTargetPrefab;

    protected ref array<ref UkraineActiveStrongpoint> m_aStrongpoints = {};
    protected int m_iNextSiteId = 1;
    protected float m_fMaintAccumulator = 0;
    protected float m_fHarassAccumulator = 0;

    //------------------------------------------------------------------------------------------------
    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        if (!Replication.IsServer())
            return;

        SCR_UkraineConfigLoader.GetConfig();
        EnforceThreeWayFactionRelations();
        SetEventMask(owner, EntityEvent.FRAME);
    }

    //------------------------------------------------------------------------------------------------
    override void EOnFrame(IEntity owner, float timeSlice)
    {
        if (!Replication.IsServer())
            return;

        SCR_UkraineFrontlineJsonData cfg = SCR_UkraineConfigLoader.GetConfig();

        m_fMaintAccumulator += timeSlice;
        if (m_fMaintAccumulator >= 25.0)
        {
            m_fMaintAccumulator = 0;
            UpdateScaledStrongpoints(cfg);
        }

        m_fHarassAccumulator += timeSlice;
        if (m_fHarassAccumulator >= cfg.m_fHarassmentIntervalSec)
        {
            m_fHarassAccumulator = 0;
            ExecuteFpvAndMortarKillZone(cfg);
        }
    }

    //------------------------------------------------------------------------------------------------
    // Scales active strongpoints & AI spawns smoothly between 1 and 128 connected players
    int ComputeScaledMaxSites(SCR_UkraineFrontlineJsonData cfg)
    {
        int playerCount = GetGame().GetPlayerManager().GetPlayerCount();
        if (playerCount <= cfg.m_iLowPopPlayerThreshold)
            return cfg.m_iMaxSitesLowPop;

        if (playerCount >= cfg.m_iHighPopPlayerThreshold)
            return cfg.m_iMaxSitesHighPop;

        float alpha = (float)(playerCount - cfg.m_iLowPopPlayerThreshold) /
                      (float)(cfg.m_iHighPopPlayerThreshold - cfg.m_iLowPopPlayerThreshold);
        return Math.Round(Math.Lerp(cfg.m_iMaxSitesLowPop, cfg.m_iMaxSitesHighPop, alpha));
    }

    //------------------------------------------------------------------------------------------------
    protected int GetCurrentActiveAiCount()
    {
        SCR_AIWorld aiWorld = SCR_AIWorld.Cast(GetGame().GetAIWorld());
        if (!aiWorld)
            return 0;
        return aiWorld.GetCurrentNumOfActiveAIs();
    }

    //------------------------------------------------------------------------------------------------
    protected void UpdateScaledStrongpoints(SCR_UkraineFrontlineJsonData cfg)
    {
        SCR_UkraineTacticalMarkerSystem markerSys = SCR_UkraineTacticalMarkerSystem.GetInstance();

        for (int i = m_aStrongpoints.Count() - 1; i >= 0; i--)
        {
            UkraineActiveStrongpoint sp = m_aStrongpoints[i];
            if (!sp.m_bActive || IsEntityDestroyed(sp.m_ObjectiveTarget))
            {
                AwardNearestBaseSupplies(sp.m_vPosition, sp.m_iSupplyReward);
                if (markerSys)
                    markerSys.UnregisterSiteMarker(sp.m_iSiteId);

                GetGame().GetCallqueue().CallLater(CleanupStrongpoint, 240000, false, sp);
                m_aStrongpoints.Remove(i);
            }
        }

        int targetSites = ComputeScaledMaxSites(cfg);
        while (m_aStrongpoints.Count() < targetSites)
        {
            if (GetCurrentActiveAiCount() >= cfg.m_iHardAiCap128 - 8)
                break;

            if (!SpawnGreyZoneStrongpoint(cfg))
                break;
        }
    }

    //------------------------------------------------------------------------------------------------
    protected bool SpawnGreyZoneStrongpoint(SCR_UkraineFrontlineJsonData cfg)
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

        vector mid = vector.Lerp(b1.GetOwner().GetOrigin(), b2.GetOwner().GetOrigin(), Math.RandomFloat(0.25, 0.75));
        vector sitePos;
        if (!FindTreelineOrConcealedPos(mid, 140.0, 600.0, sitePos))
            return false;

        EUkraineSiteArchetype archetype = Math.RandomInt(0, 4);
        vector yaw = Vector(Math.RandomFloat(0, 360), 0, 0);

        IEntity anchor = SpawnPrefab(cfg.m_sAnchorComposition, sitePos, yaw);
        if (!anchor)
            return false;

        UkraineActiveStrongpoint sp = new UkraineActiveStrongpoint();
        sp.m_iSiteId = m_iNextSiteId++;
        sp.m_eType = archetype;
        sp.m_vPosition = sitePos;
        sp.m_AnchorEntity = anchor;
        sp.m_iSupplyReward = 750;
        sp.m_aSpawnedEntities.Insert(anchor);

        // Snap child sockets to terrain
        IEntity child = anchor.GetChildren();
        while (child)
        {
            vector cPos = child.GetOrigin();
            cPos[1] = GetGame().GetWorld().GetSurfaceY(cPos[0], cPos[2]);
            child.SetOrigin(cPos);
            child = child.GetSibling();
        }

        ResourceName targetRes = m_sAntennaTargetPrefab;
        if (archetype == EUkraineSiteArchetype.HIDDEN_SUPPLY_CACHE)
            targetRes = m_sCacheTargetPrefab;

        if (targetRes != "")
        {
            sp.m_ObjectiveTarget = SpawnPrefab(targetRes, sitePos, yaw);
            if (sp.m_ObjectiveTarget)
                sp.m_aSpawnedEntities.Insert(sp.m_ObjectiveTarget);
        }

        SpawnSeparatistDefenders(cfg, sitePos, sp);
        m_aStrongpoints.Insert(sp);

        SCR_UkraineTacticalMarkerSystem markerSys = SCR_UkraineTacticalMarkerSystem.GetInstance();
        if (markerSys)
            markerSys.RegisterSiteMarker(sp.m_iSiteId, archetype, sitePos);

        return true;
    }

    //------------------------------------------------------------------------------------------------
    protected void SpawnSeparatistDefenders(SCR_UkraineFrontlineJsonData cfg, vector center, UkraineActiveStrongpoint sp)
    {
        if (cfg.m_aSeparatistGroupPrefabs.IsEmpty())
            return;

        AIWaypoint wp = AIWaypoint.Cast(SpawnPrefab(m_sDefendWaypointPrefab, center, Vector.Zero));
        if (wp)
            sp.m_aSpawnedEntities.Insert(wp);

        int playerCount = GetGame().GetPlayerManager().GetPlayerCount();
        int squadCount = 2;
        if (playerCount > cfg.m_iHighPopPlayerThreshold)
            squadCount = 1;

        for (int i = 0; i < squadCount; i++)
        {
            if (GetCurrentActiveAiCount() >= cfg.m_iHardAiCap128)
                break;

            vector pos = center + Vector(Math.RandomFloat(-16, 16), 0, Math.RandomFloat(-16, 16));
            pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);

            ResourceName grpRes = cfg.m_aSeparatistGroupPrefabs.GetRandomElement();
            SCR_AIGroup grp = SCR_AIGroup.Cast(SpawnPrefab(grpRes, pos, Vector.Zero));
            if (grp)
            {
                sp.m_aSpawnedEntities.Insert(grp);
                if (wp)
                    grp.AddWaypoint(wp);
            }
        }
    }

    //------------------------------------------------------------------------------------------------
    // Active UAV Nests scan open terrain and dispatch acoustic-warned FPV/mortar strikes
    protected void ExecuteFpvAndMortarKillZone(SCR_UkraineFrontlineJsonData cfg)
    {
        if (cfg.m_sIncomingThreatPrefab == "")
            return;

        array<int> players = {};
        GetGame().GetPlayerManager().GetPlayers(players);
        if (players.IsEmpty())
            return;

        foreach (UkraineActiveStrongpoint sp : m_aStrongpoints)
        {
            if (sp.m_eType != EUkraineSiteArchetype.UAV_PILOT_NEST)
                continue;
            if (IsEntityDestroyed(sp.m_ObjectiveTarget))
                continue;

            foreach (int pid : players)
            {
                IEntity pEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
                SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(pEnt);
                if (!char || char.GetCharacterController().IsDead())
                    continue;

                vector pPos = char.GetOrigin();
                if (vector.Distance(sp.m_vPosition, pPos) > cfg.m_fUavSpotRadiusMeters)
                    continue;

                if (HasOverheadCanopyOrRoof(pPos))
                    continue;

                // Notify client for 3.5s FPV buzz audio cue, then drop ordnance
                Rpc(RpcDo_FpvAcousticWarning, pid);
                GetGame().GetCallqueue().CallLater(DropThreatAtTarget, 3500, false, cfg.m_sIncomingThreatPrefab, pPos);
                break;
            }
        }
    }

    //------------------------------------------------------------------------------------------------
    [RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
    protected void RpcDo_FpvAcousticWarning(int targetPlayerId)
    {
        if (SCR_PlayerController.GetLocalPlayerId() != targetPlayerId)
            return;

        SCR_HintManagerComponent.ShowCustomHint("HIGH-PITCHED FPV ROTOR BUZZ OVERHEAD — TAKE COVER!", "DRONE SPOTTER", 3.5);
    }

    //------------------------------------------------------------------------------------------------
    protected void DropThreatAtTarget(ResourceName threatPrefab, vector lastKnownPos)
    {
        vector dropPos = lastKnownPos + Vector(Math.RandomFloat(-14, 14), 50.0, Math.RandomFloat(-14, 14));
        SpawnPrefab(threatPrefab, dropPos, Vector(0, -80, 0));
    }

    //------------------------------------------------------------------------------------------------
    bool IsPositionInsideEwJammer(vector pos, out float outIntensity)
    {
        SCR_UkraineFrontlineJsonData cfg = SCR_UkraineConfigLoader.GetConfig();
        outIntensity = 0.0;

        foreach (UkraineActiveStrongpoint sp : m_aStrongpoints)
        {
            if (sp.m_eType != EUkraineSiteArchetype.EW_JAMMER_STATION)
                continue;
            if (IsEntityDestroyed(sp.m_ObjectiveTarget))
                continue;

            float d = vector.Distance(pos, sp.m_vPosition);
            if (d < cfg.m_fEwJammerRadiusMeters)
            {
                float norm = 1.0 - (d / cfg.m_fEwJammerRadiusMeters);
                if (norm > outIntensity)
                    outIntensity = norm;
            }
        }
        return outIntensity > 0.0;
    }

    //------------------------------------------------------------------------------------------------
    protected void EnforceThreeWayFactionRelations()
    {
        SCR_UkraineFrontlineJsonData cfg = SCR_UkraineConfigLoader.GetConfig();
        if (!cfg.m_bEnforceThreeWayHostility)
            return;

        FactionManager fm = GetGame().GetFactionManager();
        if (!fm)
            return;

        SCR_Faction blu = SCR_Faction.Cast(fm.GetFactionByKey(cfg.m_sBluforFactionKey));
        SCR_Faction opf = SCR_Faction.Cast(fm.GetFactionByKey(cfg.m_sOpforFactionKey));
        SCR_Faction sep = SCR_Faction.Cast(fm.GetFactionByKey(cfg.m_sSeparatistFactionKey));

        if (sep)
            sep.SetIsPlayable(cfg.m_bSeparatistPlayable);
    }

    //------------------------------------------------------------------------------------------------
    protected bool HasOverheadCanopyOrRoof(vector pos)
    {
        BaseWorld world = GetGame().GetWorld();
        TraceParam trace = new TraceParam();
        trace.Start = pos + Vector(0, 1.5, 0);
        trace.End = pos + Vector(0, 24.0, 0);
        trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
        return (world.TraceMove(trace, null) < 1.0 && trace.TraceEnt != null);
    }

    //------------------------------------------------------------------------------------------------
    protected bool FindTreelineOrConcealedPos(vector origin, float minR, float maxR, out vector outPos)
    {
        BaseWorld world = GetGame().GetWorld();
        for (int i = 0; i < 65; i++)
        {
            float ang = Math.RandomFloat(0, Math.PI2);
            float dist = Math.RandomFloat(minR, maxR);
            float x = origin[0] + Math.Cos(ang) * dist;
            float z = origin[2] + Math.Sin(ang) * dist;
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
    protected bool IsEntityDestroyed(IEntity ent)
    {
        if (!ent)
            return true;
        SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.Cast(ent.FindComponent(SCR_DamageManagerComponent));
        return (dmg && dmg.GetState() == EDamageState.DESTROYED);
    }

    //------------------------------------------------------------------------------------------------
    protected void AwardNearestBaseSupplies(vector pos, int amount)
    {
        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign || !campaign.GetBaseManager())
            return;
        SCR_CampaignMilitaryBaseComponent nearest = campaign.GetBaseManager().FindClosestBase(pos);
        if (nearest && nearest.GetFaction())
            nearest.AddSupplies(amount);
    }

    //------------------------------------------------------------------------------------------------
    protected void CleanupStrongpoint(UkraineActiveStrongpoint sp)
    {
        if (!sp)
            return;
        foreach (IEntity e : sp.m_aSpawnedEntities)
        {
            if (e)
                SCR_EntityHelper.DeleteEntityAndChildren(e);
        }
        sp.m_aSpawnedEntities.Clear();
    }

    //------------------------------------------------------------------------------------------------
    protected IEntity SpawnPrefab(ResourceName resName, vector pos, vector angles)
    {
        Resource res = Resource.Load(resName);
        if (!res || !res.IsValid())
            return null;
        EntitySpawnParams p = new EntitySpawnParams();
        p.TransformMode = TransformMode.WORLD;
        Math3D.AnglesToMatrix(angles, p.Transform);
        p.Transform[3] = pos;
        return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), p);
    }
}
