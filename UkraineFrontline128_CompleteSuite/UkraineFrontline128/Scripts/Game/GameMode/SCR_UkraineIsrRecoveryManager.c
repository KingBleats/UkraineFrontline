//------------------------------------------------------------------------------------------------
// SCR_UkraineIsrRecoveryManager.c
// Downed ISR Recon Drone "Black Box" crash sites in contested grey zones
//------------------------------------------------------------------------------------------------

[ComponentEditorProps(category: "GameMode/UkraineFrontline", description: "Downed ISR Drone Black Box Recovery")]
class SCR_UkraineIsrRecoveryManagerClass : SCR_BaseGameModeComponentClass {}

class SCR_UkraineIsrRecoveryManager : SCR_BaseGameModeComponent
{
    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Crashed ISR Drone Wreck Prefab", "et")]
    protected ResourceName m_sCrashedDronePrefab;

    protected IEntity m_ActiveWreck;
    protected vector m_vCrashPos;
    protected float m_fDownloadProgress = 0;
    protected float m_fSpawnTimer = 0;

    //------------------------------------------------------------------------------------------------
    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        if (Replication.IsServer())
            SetEventMask(owner, EntityEvent.FRAME);
    }

    //------------------------------------------------------------------------------------------------
    override void EOnFrame(IEntity owner, float timeSlice)
    {
        if (!Replication.IsServer())
            return;

        if (m_ActiveWreck)
        {
            ProcessTelemetryDownload(timeSlice);
            return;
        }

        m_fSpawnTimer += timeSlice;
        if (m_fSpawnTimer >= 240.0)
        {
            m_fSpawnTimer = 0;
            SpawnDownedIsrDrone();
        }
    }

    //------------------------------------------------------------------------------------------------
    protected void SpawnDownedIsrDrone()
    {
        if (m_sCrashedDronePrefab == "")
            return;

        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign || !campaign.GetBaseManager())
            return;

        array<SCR_CampaignMilitaryBaseComponent> bases = {};
        campaign.GetBaseManager().GetBases(bases);
        if (bases.Count() < 2)
            return;

        vector pos = vector.Lerp(bases.GetRandomElement().GetOwner().GetOrigin(), bases.GetRandomElement().GetOwner().GetOrigin(), 0.5);
        pos += Vector(Math.RandomFloat(-200, 200), 0, Math.RandomFloat(-200, 200));
        pos[1] = GetGame().GetWorld().GetSurfaceY(pos[0], pos[2]);

        Resource res = Resource.Load(m_sCrashedDronePrefab);
        if (!res || !res.IsValid())
            return;

        EntitySpawnParams params = new EntitySpawnParams();
        params.TransformMode = TransformMode.WORLD;
        params.Transform[3] = pos;

        m_ActiveWreck = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
        if (m_ActiveWreck)
        {
            m_vCrashPos = pos;
            m_fDownloadProgress = 0;
            SCR_UkraineTacticalMarkerSystem markerSys = SCR_UkraineTacticalMarkerSystem.GetInstance();
            if (markerSys)
                markerSys.RegisterIsrCrashMarker(pos);
        }
    }

    //------------------------------------------------------------------------------------------------
    protected void ProcessTelemetryDownload(float timeSlice)
    {
        SCR_UkraineFrontlineJsonData cfg = SCR_UkraineConfigLoader.GetConfig();
        array<int> players = {};
        GetGame().GetPlayerManager().GetPlayers(players);

        Faction downloadingFaction = null;
        foreach (int pid : players)
        {
            IEntity pEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
            SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(pEnt);
            if (!char || char.GetCharacterController().IsDead())
                continue;

            if (vector.Distance(char.GetOrigin(), m_vCrashPos) <= 12.0)
            {
                downloadingFaction = char.GetFaction();
                break;
            }
        }

        if (!downloadingFaction)
            return;

        m_fDownloadProgress += timeSlice;
        if (m_fDownloadProgress >= cfg.m_fIsrDownloadTimeSec)
        {
            SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
            if (campaign && campaign.GetBaseManager())
            {
                SCR_CampaignMilitaryBaseComponent baseComp = campaign.GetBaseManager().FindClosestBase(m_vCrashPos);
                if (baseComp)
                    baseComp.AddSupplies(cfg.m_iIsrBlackBoxSupplyReward);
            }

            SCR_EntityHelper.DeleteEntityAndChildren(m_ActiveWreck);
            m_ActiveWreck = null;

            SCR_UkraineTacticalMarkerSystem markerSys = SCR_UkraineTacticalMarkerSystem.GetInstance();
            if (markerSys)
                markerSys.UnregisterIsrCrashMarker();
        }
    }
}
