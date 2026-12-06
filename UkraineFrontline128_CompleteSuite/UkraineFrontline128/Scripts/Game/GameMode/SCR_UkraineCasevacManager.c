//------------------------------------------------------------------------------------------------
// SCR_UkraineCasevacManager.c
// Dynamic CASEVAC wounded extraction missions from grey-zone treelines to Conflict Field Hospitals
//------------------------------------------------------------------------------------------------

[ComponentEditorProps(category: "GameMode/UkraineFrontline", description: "Dynamic CASEVAC Wounded Extraction")]
class SCR_UkraineCasevacManagerClass : SCR_BaseGameModeComponentClass {}

class SCR_UkraineCasevacManager : SCR_BaseGameModeComponent
{
    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Wounded Soldier AI Prefab", "et")]
    protected ResourceName m_sWoundedSoldierPrefab;

    [Attribute("{000EE87B6C749312}Prefabs/Groups/INDFOR/Group_FIA_FireTeam.et", UIWidgets.ResourcePickerThumbnail, "Ambusher FIA Squad", "et")]
    protected ResourceName m_sAmbushSquadPrefab;

    protected IEntity m_ActiveCasualty;
    protected vector m_vPickupPos;
    protected float m_fRemainingBleedout = 0;
    protected float m_fCheckTimer = 0;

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

        if (m_ActiveCasualty)
        {
            m_fRemainingBleedout -= timeSlice;
            CheckExtractionOrDeath();
            return;
        }

        m_fCheckTimer += timeSlice;
        if (m_fCheckTimer >= 180.0)
        {
            m_fCheckTimer = 0;
            TrySpawnCasevacMission();
        }
    }

    //------------------------------------------------------------------------------------------------
    protected void TrySpawnCasevacMission()
    {
        if (m_sWoundedSoldierPrefab == "")
            return;

        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign || !campaign.GetBaseManager())
            return;

        array<SCR_CampaignMilitaryBaseComponent> bases = {};
        campaign.GetBaseManager().GetBases(bases);
        if (bases.Count() < 2)
            return;

        vector p1 = bases.GetRandomElement().GetOwner().GetOrigin();
        vector p2 = bases.GetRandomElement().GetOwner().GetOrigin();
        vector spawnPos = vector.Lerp(p1, p2, 0.5) + Vector(Math.RandomFloat(-120, 120), 0, Math.RandomFloat(-120, 120));
        spawnPos[1] = GetGame().GetWorld().GetSurfaceY(spawnPos[0], spawnPos[2]);

        Resource res = Resource.Load(m_sWoundedSoldierPrefab);
        if (!res || !res.IsValid())
            return;

        EntitySpawnParams params = new EntitySpawnParams();
        params.TransformMode = TransformMode.WORLD;
        params.Transform[3] = spawnPos;

        m_ActiveCasualty = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
        if (!m_ActiveCasualty)
            return;

        m_vPickupPos = spawnPos;
        m_fRemainingBleedout = SCR_UkraineConfigLoader.GetConfig().m_fCasevacBleedoutSec;

        // Apply non-lethal combat injuries so casualty must be stabilized & transported
        SCR_CharacterDamageManagerComponent dmg = SCR_CharacterDamageManagerComponent.Cast(
            m_ActiveCasualty.FindComponent(SCR_CharacterDamageManagerComponent)
        );
        if (dmg)
            dmg.AddParticularBleeding(HitZone.Cast(dmg.GetDefaultHitZone()), 0.35);

        SCR_UkraineTacticalMarkerSystem markerSys = SCR_UkraineTacticalMarkerSystem.GetInstance();
        if (markerSys)
            markerSys.RegisterCasevacMarker(spawnPos, m_fRemainingBleedout);
    }

    //------------------------------------------------------------------------------------------------
    protected void CheckExtractionOrDeath()
    {
        SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(m_ActiveCasualty);
        if (!char || char.GetCharacterController().IsDead() || m_fRemainingBleedout <= 0)
        {
            CleanupCasevac(false, null);
            return;
        }

        // Check if casualty has been transported inside 45m of any active Conflict Military Base
        SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
        if (!campaign || !campaign.GetBaseManager())
            return;

        vector curPos = char.GetOrigin();
        SCR_CampaignMilitaryBaseComponent nearestBase = campaign.GetBaseManager().FindClosestBase(curPos);
        if (nearestBase && nearestBase.GetFaction() && vector.Distance(curPos, nearestBase.GetOwner().GetOrigin()) <= 45.0)
        {
            int reward = SCR_UkraineConfigLoader.GetConfig().m_iCasevacSupplyReward;
            nearestBase.AddSupplies(reward);
            CleanupCasevac(true, nearestBase.GetFaction());
        }
    }

    //------------------------------------------------------------------------------------------------
    protected void CleanupCasevac(bool success, Faction rescuingFaction)
    {
        if (m_ActiveCasualty)
            SCR_EntityHelper.DeleteEntityAndChildren(m_ActiveCasualty);
        m_ActiveCasualty = null;

        SCR_UkraineTacticalMarkerSystem markerSys = SCR_UkraineTacticalMarkerSystem.GetInstance();
        if (markerSys)
            markerSys.UnregisterCasevacMarker();
    }
}
