//------------------------------------------------------------------------------------------------
// SCR_UkraineTacticalMarkerSystem.c
// Replicated custom tactical map markers + R-330Zh EW Jammer GPS coordinate spoofing
//------------------------------------------------------------------------------------------------

[ComponentEditorProps(category: "GameMode/UkraineFrontline", description: "Replicated Markers & EW GPS Spoofing")]
class SCR_UkraineTacticalMarkerSystemClass : SCR_BaseGameModeComponentClass {}

class SCR_UkraineTacticalMarkerSystem : SCR_BaseGameModeComponent
{
    protected static SCR_UkraineTacticalMarkerSystem s_Instance;

    static SCR_UkraineTacticalMarkerSystem GetInstance()
    {
        return s_Instance;
    }

    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        s_Instance = this;
    }

    void RegisterSiteMarker(int siteId, EUkraineSiteArchetype type, vector pos)
    {
        string label = "CONTESTED POSADKA";
        if (type == EUkraineSiteArchetype.UAV_PILOT_NEST)
            label = "ENEMY UAV / FPV NEST";
        else if (type == EUkraineSiteArchetype.EW_JAMMER_STATION)
            label = "R-330ZH EW JAMMER";
        else if (type == EUkraineSiteArchetype.HIDDEN_SUPPLY_CACHE)
            label = "HIDDEN LOGISTICS CACHE";

        Rpc(RpcDo_SyncMarker, siteId, label, pos, true);
    }

    void UnregisterSiteMarker(int siteId)
    {
        Rpc(RpcDo_SyncMarker, siteId, "", Vector.Zero, false);
    }

    void RegisterCasevacMarker(vector pos, float bleedoutSec)
    {
        Rpc(RpcDo_SyncMarker, 9001, "CASEVAC SOS — WOUNDED EXTRACTION", pos, true);
    }

    void UnregisterCasevacMarker()
    {
        Rpc(RpcDo_SyncMarker, 9001, "", Vector.Zero, false);
    }

    void RegisterIsrCrashMarker(vector pos)
    {
        Rpc(RpcDo_SyncMarker, 9002, "DOWNED ISR DRONE — BLACK BOX", pos, true);
    }

    void UnregisterIsrCrashMarker()
    {
        Rpc(RpcDo_SyncMarker, 9002, "", Vector.Zero, false);
    }

    [RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
    protected void RpcDo_SyncMarker(int markerId, string label, vector worldPos, bool active)
    {
        SCR_MapMarkerManagerComponent markerMgr = SCR_MapMarkerManagerComponent.GetInstance();
        if (!markerMgr)
            return;

        if (!active)
        {
            SCR_MapMarkerBase existing = markerMgr.GetMarkerByID(markerId);
            if (existing)
                markerMgr.RemoveStaticMarker(existing);
            return;
        }

        // Apply GPS spoofing drift if local player is inside an active EW Jammer radius
        vector displayPos = worldPos;
        SCR_UkrainePvPvEConflictComponent core = SCR_UkrainePvPvEConflictComponent.Cast(
            GetGame().GetGameMode().FindComponent(SCR_UkrainePvPvEConflictComponent)
        );
        IEntity localEnt = SCR_PlayerController.GetLocalControlledEntity();
        float jamIntensity = 0;
        if (core && localEnt && core.IsPositionInsideEwJammer(localEnt.GetOrigin(), jamIntensity))
        {
            float drift = SCR_UkraineConfigLoader.GetConfig().m_fEwMarkerDriftMeters * jamIntensity;
            displayPos += Vector(Math.RandomFloat(-drift, drift), 0, Math.RandomFloat(-drift, drift));
        }

        SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
        marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
        marker.SetWorldPos(displayPos[0], displayPos[2]);
        marker.SetCustomText(label);
        markerMgr.InsertStaticMarker(marker, false, true);
    }
}
