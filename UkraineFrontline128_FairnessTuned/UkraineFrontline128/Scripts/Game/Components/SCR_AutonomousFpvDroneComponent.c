//------------------------------------------------------------------------------------------------
// SCR_AutonomousFpvDroneComponent.c
// Kinematic shoot-downable FPV drone that reads admin-tuned cruise speed & breaks lock in cover
//------------------------------------------------------------------------------------------------

enum EFpvFlightPhase
{
    CLIMBING,
    CRUISING,
    TERMINAL_DIVE,
    SHOT_DOWN
}

[ComponentEditorProps(category: "GameMode/UkrainePvPvE", description: "Shoot-downable kinematic AI FPV drone")]
class SCR_AutonomousFpvDroneComponentClass : ScriptComponentClass {}

class SCR_AutonomousFpvDroneComponent : ScriptComponent
{
    [Attribute("42.0", UIWidgets.EditBox, "Cruising altitude above terrain (m)")]
    protected float m_fCruiseAltitude;

    [Attribute("17.5", UIWidgets.EditBox, "Default cruising speed (m/s)")]
    protected float m_fCruiseSpeed;

    [Attribute("26.0", UIWidgets.EditBox, "Terminal dive speed (m/s) in final 60m")]
    protected float m_fDiveSpeed;

    [Attribute("60.0", UIWidgets.EditBox, "Distance (m) from target to start terminal dive")]
    protected float m_fDiveStartDistance;

    [Attribute("2.2", UIWidgets.EditBox, "Detonation proximity radius (m)")]
    protected float m_fDetonationRadius;

    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Warhead explosion prefab", "et")]
    protected ResourceName m_sWarheadExplosionPrefab;

    [Attribute("", UIWidgets.ResourcePickerThumbnail, "Mid-air shoot-down spark/burst prefab", "et")]
    protected ResourceName m_sAirburstPrefab;

    protected IEntity m_TargetEntity;
    protected vector m_vLastKnownTargetPos;
    protected EFpvFlightPhase m_ePhase = EFpvFlightPhase.CLIMBING;
    protected float m_fBatteryLifeSec = 95.0;
    protected bool m_bDetonated = false;

    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        if (!Replication.IsServer())
            return;

        SetEventMask(owner, EntityEvent.FRAME);

        SCR_DamageManagerComponent dmgMgr = SCR_DamageManagerComponent.Cast(
            owner.FindComponent(SCR_DamageManagerComponent)
        );
        if (dmgMgr)
            dmgMgr.GetOnDamageStateChanged().Insert(OnDroneDamageStateChanged);
    }

    void ConfigureAndLaunch(IEntity targetEnt, float adminCruiseSpeed)
    {
        m_TargetEntity = targetEnt;
        if (adminCruiseSpeed > 5.0)
        {
            m_fCruiseSpeed = adminCruiseSpeed;
            m_fDiveSpeed = adminCruiseSpeed * 1.45;
        }
        if (m_TargetEntity)
            m_vLastKnownTargetPos = m_TargetEntity.GetOrigin() + Vector(0, 1.0, 0);
    }

    override void EOnFrame(IEntity owner, float timeSlice)
    {
        if (!Replication.IsServer() || m_bDetonated)
            return;

        m_fBatteryLifeSec -= timeSlice;
        if (m_fBatteryLifeSec <= 0)
        {
            TriggerAirburstAndDelete(owner);
            return;
        }

        vector currentPos = owner.GetOrigin();
        BaseWorld world = GetGame().GetWorld();

        if (IsTargetStillExposed())
            m_vLastKnownTargetPos = m_TargetEntity.GetOrigin() + Vector(0, 1.0, 0);

        vector desiredPos = m_vLastKnownTargetPos;
        float moveSpeed = m_fCruiseSpeed;

        if (m_ePhase == EFpvFlightPhase.CLIMBING)
        {
            float climbY = world.GetSurfaceY(currentPos[0], currentPos[2]) + m_fCruiseAltitude;
            desiredPos = Vector(currentPos[0], climbY, currentPos[2]);
            moveSpeed = 14.0;
            if (currentPos[1] >= climbY - 1.5)
                m_ePhase = EFpvFlightPhase.CRUISING;
        }
        else if (m_ePhase == EFpvFlightPhase.CRUISING)
        {
            float horizDist = vector.DistanceXZ(currentPos, m_vLastKnownTargetPos);
            float terrainY = world.GetSurfaceY(currentPos[0], currentPos[2]);
            desiredPos = Vector(m_vLastKnownTargetPos[0], terrainY + m_fCruiseAltitude, m_vLastKnownTargetPos[2]);
            moveSpeed = m_fCruiseSpeed;
            if (horizDist <= m_fDiveStartDistance)
                m_ePhase = EFpvFlightPhase.TERMINAL_DIVE;
        }
        else if (m_ePhase == EFpvFlightPhase.TERMINAL_DIVE)
        {
            desiredPos = m_vLastKnownTargetPos;
            moveSpeed = m_fDiveSpeed;
        }

        vector toGoal = desiredPos - currentPos;
        if (toGoal.Length() > 0.05)
        {
            vector dir = toGoal.Normalized();
            vector nextPos = currentPos + (dir * moveSpeed * timeSlice);

            TraceParam trace = new TraceParam();
            trace.Start = currentPos;
            trace.End = nextPos;
            trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
            trace.Exclude = owner;

            float hitFrac = world.TraceMove(trace, null);
            if (hitFrac < 1.0)
            {
                DetonateWarhead(owner, vector.Lerp(currentPos, nextPos, hitFrac));
                return;
            }

            owner.SetAngles(dir.VectorToAngles());
            owner.SetOrigin(nextPos);
        }

        if (m_ePhase == EFpvFlightPhase.TERMINAL_DIVE && vector.Distance(owner.GetOrigin(), m_vLastKnownTargetPos) <= m_fDetonationRadius)
            DetonateWarhead(owner, owner.GetOrigin());
    }

    protected bool IsTargetStillExposed()
    {
        if (!m_TargetEntity)
            return false;

        SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(m_TargetEntity);
        if (!char || char.GetCharacterController().IsDead())
            return false;

        vector pos = m_TargetEntity.GetOrigin();
        TraceParam trace = new TraceParam();
        trace.Start = pos + Vector(0, 1.5, 0);
        trace.End = pos + Vector(0, 20.0, 0);
        trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
        trace.Exclude = m_TargetEntity;

        float hit = GetGame().GetWorld().TraceMove(trace, null);
        return !(hit < 1.0 && trace.TraceEnt != null);
    }

    protected void OnDroneDamageStateChanged(EDamageState state)
    {
        if (state == EDamageState.DESTROYED && !m_bDetonated)
        {
            m_ePhase = EFpvFlightPhase.SHOT_DOWN;
            TriggerAirburstAndDelete(GetOwner());
        }
    }

    protected void DetonateWarhead(IEntity owner, vector pos)
    {
        if (m_bDetonated)
            return;
        m_bDetonated = true;
        if (m_sWarheadExplosionPrefab != "")
            SpawnEffectAt(m_sWarheadExplosionPrefab, pos);
        SCR_EntityHelper.DeleteEntityAndChildren(owner);
    }

    protected void TriggerAirburstAndDelete(IEntity owner)
    {
        if (m_bDetonated)
            return;
        m_bDetonated = true;
        if (m_sAirburstPrefab != "")
            SpawnEffectAt(m_sAirburstPrefab, owner.GetOrigin());
        SCR_EntityHelper.DeleteEntityAndChildren(owner);
    }

    protected void SpawnEffectAt(ResourceName prefab, vector pos)
    {
        Resource res = Resource.Load(prefab);
        if (!res || !res.IsValid())
            return;
        EntitySpawnParams params = new EntitySpawnParams();
        params.TransformMode = TransformMode.WORLD;
        Math3D.MatrixIdentity4(params.Transform);
        params.Transform[3] = pos;
        GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
    }
}
