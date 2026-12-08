class SCR_UkraineAutoModDetector
{
	// Returns only prefab paths that exist in the currently loaded mods/addons
	static void ResolveValidPrefabs(notnull array<ResourceName> candidates, out array<ResourceName> outValidPrefabs)
	{
		if (!outValidPrefabs)
			outValidPrefabs = new array<ResourceName>();
		else
			outValidPrefabs.Clear();

		foreach (ResourceName prefabPath : candidates)
		{
			if (prefabPath.IsEmpty())
				continue;

			Resource res = Resource.Load(prefabPath);
			if (res && res.IsValid())
			{
				outValidPrefabs.Insert(prefabPath);
			}
		}
	}

	// Returns the first valid prefab from a priority list, or string.Empty if none are loaded
	static ResourceName ResolveFirstAvailable(notnull array<ResourceName> candidates)
	{
		foreach (ResourceName prefabPath : candidates)
		{
			if (prefabPath.IsEmpty())
				continue;

			Resource res = Resource.Load(prefabPath);
			if (res && res.IsValid())
				return prefabPath;
		}

		return ResourceName.Empty;
	}
}
