//------------------------------------------------------------------------------------------------
// SCR_WideOpenArsenalManager.c
// Unlocks rank restrictions on Conflict arsenals when enabled by Admin Parameter Box
//------------------------------------------------------------------------------------------------

modded class SCR_ArsenalItem
{
    override ECharacterRank GetRequiredRank()
    {
        SCR_UkrainePvPvEConflictComponent mgr = SCR_UkrainePvPvEConflictComponent.GetInstance();
        if (mgr && mgr.m_bRepWideOpenArsenal)
            return ECharacterRank.PRIVATE;

        return super.GetRequiredRank();
    }
}
