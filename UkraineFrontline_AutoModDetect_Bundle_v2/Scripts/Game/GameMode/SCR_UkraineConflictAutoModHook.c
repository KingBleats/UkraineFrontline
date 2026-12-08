//------------------------------------------------------------------------------------------------
// SCR_UkraineConflictAutoModHook.c
// Modded extension of SCR_UkrainePvPvEConflictComponent so existing suites gain plug-and-play
// mod detection automatically without needing manual edits across every suite folder.
//------------------------------------------------------------------------------------------------

modded class SCR_UkrainePvPvEConflictComponent
{
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer())
			return;

		SCR_UkraineAutoModRegistry.Initialize();
		SCR_UkraineAutoModRegistry.ApplyToConflictSettings(m_Settings);
	}

	override void ApplyUpdatedSettings(SCR_UkraineModularSettings newSettings)
	{
		SCR_UkraineAutoModRegistry.RefreshAll();
		SCR_UkraineAutoModRegistry.ApplyToConflictSettings(newSettings);
		super.ApplyUpdatedSettings(newSettings);
	}

	override protected void ProcessFairDroneHarassment(float dt)
	{
		// Rotate among any loaded drone mod prefabs before spawning harassment waves
		if (m_Settings)
		{
			ResourceName detectedDrone = SCR_UkraineAutoModRegistry.GetRandomActiveFpvDrone(m_Settings.m_sCustomFpvDronePrefab);
			if (!detectedDrone.IsEmpty())
				m_Settings.m_sCustomFpvDronePrefab = detectedDrone;
		}

		super.ProcessFairDroneHarassment(dt);
	}
}
