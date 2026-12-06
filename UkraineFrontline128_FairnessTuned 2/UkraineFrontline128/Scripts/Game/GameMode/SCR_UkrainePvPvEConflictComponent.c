//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Server-authoritative PvPvE Conflict controller enforcing Admin Fairness Dials & Module Switches
//------------------------------------------------------------------------------------------------

[ComponentEditorProps(category: "GameMode/UkrainePvPvE", description: "Main PvPvE Conflict & Fairness-Tuned FPV Harassment Manager")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Fallback shoot-downable drone prefab", "et")]
    protected ResourceName m_sFallbackDronePrefab;

    protected ref UkraineModularSettings m_Settings;
    protected ref map<int, float> m_mPlayerCooldownUntil = new map<int, float>();
    protected ref map<int, float> m_mPlayerOpenExposureSec = new map<int, float>();
    protected ref array<IEntity> m_aLiveFpvDrones = {};
    protected ref array<vector> m_aActiveUavNestPositions = {};
    protected float m_fHarassTick = 0;

    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        if (Replication.IsServer())
        {
            m_Settings = SCR_UkraineConfigLoader.LoadOrCreate();
            SetEventMask(owner, EntityEvent.FRAME);
        }
    }

    void ReloadSettingsFromDisk()
    {
        if (!Replication.IsServer())
            return;
        m_Settings = SCR_UkraineConfigLoader.LoadOrCreate();
    }

    override void EOnFrame(IEntity owner, float timeSlice)
    {
        if (!Replication.IsServer() || !m_Settings)
            return;

        m_fHarassTick += timeSlice;
        if (m_fHarassTick >= 4.0)
        {
            float elapsed = m_fHarassTick;
            m_fHarassTick = 0;
            ProcessFairnessTunedDroneHarassment(elapsed);
        }
    }

    protected void ProcessFairnessTunedDroneHarassment(float dt)
    {
        if (!m_Settings.m_bEnableDroneHarassment || m_aActiveUavNestPositions.IsEmpty())
            return;

        for (int i = m_aLiveFpvDrones.Count() - 1; i >= 0; i--)
        {
            if (!m_aLiveFpvDrones[i])
                m_aLiveFpvDrones.Remove(i);
        }

        // Enforce Admin-configurable Max Concurrent Drones cap
        if (m_aLiveFpvDrones.Count() >= m_Settings.m_iMaxConcurrentDrones)
            return;

        ResourceName droneResName = SCR_UkraineConfigLoader.ResolveSafePrefab(
            m_Settings.m_sCustomFpvDronePrefab,
            m_sFallbackDronePrefab
        );
        if (droneResName == "")
            return;

        float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
        array<int> playerIds = {};
        GetGame().GetPlayerManager().GetPlayers(playerIds);

        foreach (vector nestPos : m_aActiveUavNestPositions)
        {
            foreach (int playerId : playerIds)
            {
                if (m_aLiveFpvDrones.Count() >= m_Settings.m_iMaxConcurrentDrones)
                    return;

                // 1. Check Admin-tuned Per-Player Immunity Cooldown
                float cooldownEnd = 0;
                if (m_mPlayerCooldownUntil.Find(playerId, cooldownEnd) && nowSec < cooldownEnd)
                    continue;

                IEntity playerEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
                SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(playerEnt);
                if (!char || char.GetCharacterController().IsDead())
                    continue;

                vector playerPos = playerEnt.GetOrigin();

                // 2. Check Admin-tuned Base Safe Zone Radius
                if (IsWithinFriendlySafeZone(playerPos, char.GetFactionKey(), m_Settings.m_fBaseSafeZoneRadius))
                    continue;

                // 3. Check UAV Spot Radius & Overhead Tree/Roof Cover
                bool inRange = (vector.Distance(nestPos, playerPos) <= m_Settings.m_fUavSpotRadius);
                bool exposed = inRange && !HasOverheadConcealment(playerPos);

                float exposure = 0;
                m_mPlayerOpenExposureSec.Find(playerId, exposure);

                if (!exposed)
                {
                    m_mPlayerOpenExposureSec.Set(playerId, 0);
                    continue;
                }

                exposure += dt;
                m_mPlayerOpenExposureSec.Set(playerId, exposure);

                // 4. Require Admin-tuned continuous open exposure seconds before launch
                if (exposure < m_Settings.m_fOpenExposureTriggerSec)
                    continue;

                // Launch drone from the UAV Nest with Admin-tuned cruise speed
                IEntity drone = SpawnDroneFromNest(droneResName, nestPos + Vector(0, 3.5, 0));
                if (drone)
                {
                    SCR_AutonomousFpvDroneComponent fpvComp = SCR_AutonomousFpvDroneComponent.Cast(
                        drone.FindComponent(SCR_AutonomousFpvDroneComponent)
                    );
                    if (fpvComp)
                        fpvComp.ConfigureAndLaunch(playerEnt, m_Settings.m_fDroneCruiseSpeed);

                    m_aLiveFpvDrones.Insert(drone);
                    m_mPlayerOpenExposureSec.Set(playerId, 0);
                    m_mPlayerCooldownUntil.Set(playerId, nowSec + m_Settings.m_fPerPlayerCooldownSec);
                    break;
                }
            }
        }
    }

    protected bool HasOverheadConcealment(vector pos)
    {
        TraceParam trace = new TraceParam();
        trace.Start = pos + Vector(0, 1.5, 0);
        trace.End = pos + Vector(0, 20.0, 0);
        trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
        float hit = GetGame().GetWorld().TraceMove(trace, null);
        return (hit < 1.0 && trace.TraceEnt != null);
    }

    protected bool IsWithinFriendlySafeZone(vector pos, FactionKey factionKey, float safeRadius)
    {
        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign || !campaign.GetBaseManager())
            return false;

        SCR_CampaignMilitaryBaseComponent nearest = campaign.GetBaseManager().FindClosestBase(pos);
        if (!nearest || !nearest.GetFaction())
            return false;

        if (nearest.GetFaction().GetFactionKey() == factionKey)
            return (vector.Distance(pos, nearest.GetOwner().GetOrigin()) <= safeRadius);

        return false;
    }

    protected IEntity SpawnDroneFromNest(ResourceName prefab, vector pos)
    {
        Resource res = Resource.Load(prefab);
        if (!res || !res.IsValid())
            return null;

        EntitySpawnParams params = new EntitySpawnParams();
        params.TransformMode = TransformMode.WORLD;
        Math3D.MatrixIdentity4(params.Transform);
        params.Transform[3] = pos;
        return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
    }
}
