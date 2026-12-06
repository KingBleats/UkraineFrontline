//------------------------------------------------------------------------------------------------
// SCR_WideOpenArsenalManager.c
// Unlocks rank-restricted gear & cross-faction arsenals across Conflict depots
//------------------------------------------------------------------------------------------------

[ComponentEditorProps(category: "GameMode/UkraineFrontline", description: "Wide-Open Rankless Arsenal Unlocker")]
class SCR_WideOpenArsenalManagerClass : SCR_BaseGameModeComponentClass {}

class SCR_WideOpenArsenalManager : SCR_BaseGameModeComponent
{
    override void OnPostInit(IEntity owner)
    {
        super.OnPostInit(owner);
        if (!Replication.IsServer())
            return;

        if (!SCR_UkraineConfigLoader.GetConfig().m_bEnableWideOpenArsenal)
            return;

        GetGame().GetCallqueue().CallLater(UnlockAllArsenals, 5000, true);
    }

    protected void UnlockAllArsenals()
    {
        SCR_ArsenalManagerComponent arsenalMgr;
        if (!SCR_ArsenalManagerComponent.GetArsenalManager(arsenalMgr))
            return;

        arsenalMgr.SetArsenalTypes(SCR_EArsenalTypes.GADGETS | SCR_EArsenalTypes.EQUIPMENT | SCR_EArsenalTypes.WEAPONS | SCR_EArsenalTypes.VEHICLES);
    }
}
