//------------------------------------------------------------------------------------------------
// SCR_WideOpenArsenalAutoModHook.c
// Provides plug-and-play arsenal prefab resolution so any loaded drone, controller, or gear
// mod listed in frontline_128_config.json is automatically available without missing-prefab errors.
//------------------------------------------------------------------------------------------------

class SCR_UkraineArsenalAutoModHelper
{
	//------------------------------------------------------------------------------------------------
	// Returns all valid, loaded mod prefabs configured for the wide-open arsenal
	//------------------------------------------------------------------------------------------------
	static void GetAvailableModArsenalPrefabs(out array<ResourceName> outValidPrefabs)
	{
		SCR_UkraineAutoModRegistry.GetDetectedArsenalPrefabs(outValidPrefabs);
	}

	//------------------------------------------------------------------------------------------------
	// Spawns any detected mod arsenal items directly into a target inventory/storage manager
	//------------------------------------------------------------------------------------------------
	static int PopulateStorageWithDetectedModItems(InventoryStorageManagerComponent storageMgr)
	{
		if (!storageMgr)
			return 0;

		array<ResourceName> validItems = {};
		SCR_UkraineAutoModRegistry.GetDetectedArsenalPrefabs(validItems);

		int addedCount = 0;
		foreach (ResourceName itemPrefab : validItems)
		{
			if (storageMgr.TrySpawnPrefabToStorage(itemPrefab))
				addedCount++;
		}

		return addedCount;
	}
}
