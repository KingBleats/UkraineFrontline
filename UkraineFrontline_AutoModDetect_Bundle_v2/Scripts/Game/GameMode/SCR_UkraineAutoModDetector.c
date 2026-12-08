//------------------------------------------------------------------------------------------------
// SCR_UkraineAutoModDetector.c
// Runtime Plug-and-Play Mod & Prefab Auto-Detection System for UkraineFrontline
// Resolves valid loaded prefabs safely without crashing if optional mods are absent.
//------------------------------------------------------------------------------------------------

class SCR_UkraineAutoModDetector
{
	//------------------------------------------------------------------------------------------------
	// Checks if a single ResourceName exists and is valid in the currently loaded mod order
	//------------------------------------------------------------------------------------------------
	static bool IsPrefabLoaded(ResourceName prefabPath)
	{
		if (prefabPath.IsEmpty())
			return false;

		Resource res = Resource.Load(prefabPath);
		return (res && res.IsValid());
	}

	//------------------------------------------------------------------------------------------------
	// Filters a list of candidate prefabs, keeping only those present in currently loaded mods
	//------------------------------------------------------------------------------------------------
	static void ResolveValidPrefabs(notnull array<ResourceName> candidates, out array<ResourceName> outValidPrefabs)
	{
		if (!outValidPrefabs)
			outValidPrefabs = new array<ResourceName>();
		else
			outValidPrefabs.Clear();

		foreach (ResourceName prefabPath : candidates)
		{
			if (IsPrefabLoaded(prefabPath))
				outValidPrefabs.Insert(prefabPath);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Returns the first loaded prefab from a priority candidate list, or fallback if none exist
	//------------------------------------------------------------------------------------------------
	static ResourceName ResolveFirstAvailable(notnull array<ResourceName> candidates, ResourceName fallback = ResourceName.Empty)
	{
		foreach (ResourceName prefabPath : candidates)
		{
			if (IsPrefabLoaded(prefabPath))
				return prefabPath;
		}

		if (IsPrefabLoaded(fallback))
			return fallback;

		return ResourceName.Empty;
	}

	//------------------------------------------------------------------------------------------------
	// Populates an array from JSON/Config string arrays safely into ResourceName arrays
	//------------------------------------------------------------------------------------------------
	static void StringArrayToResourceArray(notnull array<string> sourceStrings, out array<ResourceName> outResources)
	{
		if (!outResources)
			outResources = new array<ResourceName>();
		else
			outResources.Clear();

		foreach (string s : sourceStrings)
		{
			if (!s.IsEmpty())
				outResources.Insert(s);
		}
	}
}
