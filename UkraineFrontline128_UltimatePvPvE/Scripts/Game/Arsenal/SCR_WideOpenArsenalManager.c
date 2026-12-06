//------------------------------------------------------------------------------------------------
// SCR_WideOpenArsenalManager.c
// Unlocks all weapons, optics, suppressors, thermal/NVGs, drones, and cross-faction gear
// on every Conflict Arsenal crate with zero rank restrictions.
//------------------------------------------------------------------------------------------------

class SCR_WideOpenArsenalManager
{
	//------------------------------------------------------------------------------------------------
	static void UnlockAllArsenalsInWorld(bool allowCrossFaction)
	{
		if (!Replication.IsServer())
			return;

		// Hook into global Arsenal Manager if present
		SCR_ArsenalManagerComponent arsenalMgr;
		if (SCR_ArsenalManagerComponent.GetArsenalManager(arsenalMgr))
		{
			arsenalMgr.SetArsenalGameModeType(SCR_EArsenalGameModeType.FREE_ROAM);
		}

		// Scan all existing arsenal components and remove rank/faction locks
		array<IEntity> rootEntities = {};
		GetGame().GetWorld().GetActiveEntities(rootEntities);

		int unlockedCount = 0;
		foreach (IEntity ent : rootEntities)
		{
			if (!ent)
				continue;

			SCR_ArsenalComponent arsenal = SCR_ArsenalComponent.Cast(ent.FindComponent(SCR_ArsenalComponent));
			if (!arsenal)
				continue;

			// Enable all item types and flags
			arsenal.SetSupportedArsenalItemTypes(
				SCR_EArsenalItemType.RIFLE |
				SCR_EArsenalItemType.PISTOL |
				SCR_EArsenalItemType.MACHINE_GUN |
				SCR_EArsenalItemType.SNIPER_RIFLE |
				SCR_EArsenalItemType.ROCKET_LAUNCHER |
				SCR_EArsenalItemType.THROWABLE |
				SCR_EArsenalItemType.EXPLOSIVES |
				SCR_EArsenalItemType.EQUIPMENT |
				SCR_EArsenalItemType.HEADGEAR |
				SCR_EArsenalItemType.VEST_AND_WAIST |
				SCR_EArsenalItemType.BACKPACK |
				SCR_EArsenalItemType.RADIO_BACKPACK |
				SCR_EArsenalItemType.HEAL |
				SCR_EArsenalItemType.WEAPON_ATTACHMENT
			);

			arsenal.SetSupportedArsenalItemModes(
				SCR_EArsenalItemMode.WEAPON |
				SCR_EArsenalItemMode.WEAPON_VARIANTS |
				SCR_EArsenalItemMode.AMMUNITION |
				SCR_EArsenalItemMode.CONSUMABLE |
				SCR_EArsenalItemMode.ATTACHMENT
			);

			if (allowCrossFaction)
			{
				// Clearing overwrite faction allows full cross-faction Ukraine/Russia/NATO/FIA gear pools
				arsenal.SetOverwriteArsenalFaction(null);
			}

			unlockedCount++;
		}

		Print(string.Format("[Ukraine128] Wide-Open Arsenal unlocked across %1 supply depots.", unlockedCount), LogLevel.NORMAL);
	}
}
