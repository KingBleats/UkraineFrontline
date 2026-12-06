//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Arma Reforger - Hardcore PvPvE Ukraine-Style Conflict GameMode Component
// Features:
//   - Procedural Treeline (Posadka) & Urban Strongpoints
//   - Third-Party Hostile Separatist FIA Garrisons (Unfriendly to Blufor & Opfor)
//   - Active UAV Pilot Nests with Open-Field Spotter & FPV/Mortar Harassment Loop
//   - Active EW Jammer Stations & Hidden Ammo Caches with Conflict Supply Rewards
//------------------------------------------------------------------------------------------------

enum EUkraineObjType
{
	UAV_PILOT_NEST,
	EW_JAMMER_STATION,
	FIA_TREELINE_STRONGPOINT,
	HIDDEN_AMMO_CACHE
}

[BaseContainerProps()]
class UkraineSocketPool
{
	[Attribute("", UIWidgets.EditBox, "Prefix of child socket entities to match (e.g., Socket_Wall, Socket_Bunker)")]
	string m_sSocketPrefix;

	[Attribute("0.85", UIWidgets.Slider, "Probability this socket spawns a prefab", "0 1 0.05")]
	float m_fSpawnChance;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Candidate prefabs for this socket type", "et")]
	ref array<ResourceName> m_aCandidatePrefabs;
}

[BaseContainerProps()]
class UkraineProceduralSiteConfig
{
	[Attribute("FIA Treeline Strongpoint")]
	string m_sSiteName;

	[Attribute("0", UIWidgets.ComboBox, "Site Archetype", "", ParamEnumArray.FromEnum(EUkraineObjType))]
	EUkraineObjType m_eType;

	[Attribute("1", UIWidgets.CheckBox, "Require overhead tree canopy (Posadka)")]
	bool m_bRequireTreelineCover;

	[Attribute("14.0", UIWidgets.EditBox, "Max terrain slope in degrees")]
	float m_fMaxSlopeDeg;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Anchor composition prefab with Socket_* children", "et")]
	ResourceName m_sAnchorComposition;

	[Attribute()]
	ref array<ref UkraineSocketPool> m_aSocketPools;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Main destructible objective target (Antenna, Ammo, Mortar)", "et")]
	ResourceName m_sTargetObjectPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Defending FIA AI Group prefabs", "et")]
	ref array<ResourceName> m_aDefenderGroups;

	[Attribute("500", UIWidgets.EditBox, "Conflict Supplies awarded to nearest base on completion")]
	int m_iSupplyReward;
}

class ActiveUkraineSite
{
	EUkraineObjType m_eType;
	string m_sSiteName;
	vector m_vPosition;
	IEntity m_AnchorEntity;
	IEntity m_TargetEntity;
	ref array<IEntity> m_aSpawnedActors = {};
	int m_iSupplyReward;
	bool m_bIsActive = true;
}

[ComponentEditorProps(category: "GameMode/UkrainePvPvE", description: "Manages PvPvE FIA insurgents, treeline bases, and FPV/mortar harassment")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
	[Attribute("4", UIWidgets.EditBox, "Max concurrent FIA / Procedural sites active on map")]
	protected int m_iMaxActiveSites;

	[Attribute("45.0", UIWidgets.EditBox, "Seconds between UAV/Mortar harassment checks")]
	protected float m_fHarassmentIntervalSec;

	[Attribute("1100.0", UIWidgets.EditBox, "Max range (m) an active UAV Nest can spot exposed players")]
	protected float m_fUavSpotRadius;

	[Attribute("{F62A5F7D9E320892}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et", UIWidgets.ResourcePickerThumbnail, "FPV Strike Drone or Mortar Shell prefab spawned on exposed players", "et")]
	protected ResourceName m_sIncomingThreatPrefab;

	[Attribute("{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et", UIWidgets.ResourcePickerThumbnail, "AI Defend Waypoint", "et")]
	protected ResourceName m_sDefendWaypointPrefab;

	[Attribute()]
	protected ref array<ref UkraineProceduralSiteConfig> m_aSiteConfigs;

	protected ref array<ref ActiveUkraineSite> m_aActiveSites = {};
	protected float m_fHarassmentTimer = 0;
	protected float m_fSiteMaintTimer = 0;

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

		// 1. Maintain active FIA strongpoints & procedural objectives every 30s
		m_fSiteMaintTimer += timeSlice;
		if (m_fSiteMaintTimer >= 30.0)
		{
			m_fSiteMaintTimer = 0;
			MaintainProceduralSites();
		}

		// 2. Run Drone / Mortar Kill-Zone Harassment loop
		m_fHarassmentTimer += timeSlice;
		if (m_fHarassmentTimer >= m_fHarassmentIntervalSec)
		{
			m_fHarassmentTimer = 0;
			ProcessDroneAndMortarHarassment();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MaintainProceduralSites()
	{
		// Purge destroyed/completed sites
		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			ActiveUkraineSite site = m_aActiveSites[i];
			if (!site.m_bIsActive || IsTargetDestroyed(site.m_TargetEntity))
			{
				OnSiteNeutralized(site);
				m_aActiveSites.Remove(i);
			}
		}

		// Spawn new sites in contested grey-zone between Conflict bases
		while (m_aActiveSites.Count() < m_iMaxActiveSites && !m_aSiteConfigs.IsEmpty())
		{
			if (!TrySpawnContestedSite())
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool TrySpawnContestedSite()
	{
		SCR_CampaignMilitaryBaseManager baseMgr = GetCampaignBaseManager();
		if (!baseMgr)
			return false;

		array<SCR_CampaignMilitaryBaseComponent> allBases = {};
		baseMgr.GetBases(allBases);
		if (allBases.Count() < 2)
			return false;

		// Pick two random Conflict bases and sample midpoint (active frontline / grey zone)
		SCR_CampaignMilitaryBaseComponent baseA = allBases.GetRandomElement();
		SCR_CampaignMilitaryBaseComponent baseB = allBases.GetRandomElement();
		if (!baseA || !baseB || baseA == baseB)
			return false;

		vector midPoint = vector.Lerp(baseA.GetOwner().GetOrigin(), baseB.GetOwner().GetOrigin(), Math.RandomFloat(0.3, 0.7));
		UkraineProceduralSiteConfig cfg = m_aSiteConfigs.GetRandomElement();

		vector sitePos;
		if (!FindTacticalSitePosition(midPoint, 150.0, 650.0, cfg, sitePos))
			return false;

		// Spawn Anchor Composition
		vector yawAngles = Vector(Math.RandomFloat(0, 360), 0, 0);
		IEntity anchor = SpawnPrefab(cfg.m_sAnchorComposition, sitePos, yawAngles);
		if (!anchor)
			return false;

		ActiveUkraineSite newSite = new ActiveUkraineSite();
		newSite.m_eType = cfg.m_eType;
		newSite.m_sSiteName = cfg.m_sSiteName;
		newSite.m_vPosition = sitePos;
		newSite.m_AnchorEntity = anchor;
		newSite.m_iSupplyReward = cfg.m_iSupplyReward;
		newSite.m_aSpawnedActors.Insert(anchor);

		// Ground-snap all child sockets and populate modular pools
		IEntity child = anchor.GetChildren();
		while (child)
		{
			string socketName = child.GetName();
			vector childPos = child.GetOrigin();
			vector childAngles = child.GetAngles();
			childPos[1] = GetGame().GetWorld().GetSurfaceY(childPos[0], childPos[2]);
			child.SetOrigin(childPos);

			if (socketName.StartsWith("Socket_Objective") && cfg.m_sTargetObjectPrefab != "")
			{
				newSite.m_TargetEntity = SpawnPrefab(cfg.m_sTargetObjectPrefab, childPos, childAngles);
				if (newSite.m_TargetEntity)
					newSite.m_aSpawnedActors.Insert(newSite.m_TargetEntity);
			}
			else
			{
				TryPopulateSocket(cfg, socketName, childPos, childAngles, newSite);
			}
			child = child.GetSibling();
		}

		// Fallback target spawn at center if no Socket_Objective existed
		if (!newSite.m_TargetEntity && cfg.m_sTargetObjectPrefab != "")
		{
			newSite.m_TargetEntity = SpawnPrefab(cfg.m_sTargetObjectPrefab, sitePos, yawAngles);
			if (newSite.m_TargetEntity)
				newSite.m_aSpawnedActors.Insert(newSite.m_TargetEntity);
		}

		// Spawn Hostile FIA Separatist Garrison (Unfriendly to both UAF and AFRF)
		SpawnFIAGarrison(cfg, sitePos, newSite);

		m_aActiveSites.Insert(newSite);
		Print(string.Format("[UkrainePvPvE] Spawned %1 at %2", cfg.m_sSiteName, sitePos.ToString()), LogLevel.NORMAL);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void TryPopulateSocket(UkraineProceduralSiteConfig cfg, string socketName, vector pos, vector angles, ActiveUkraineSite site)
	{
		if (!cfg.m_aSocketPools)
			return;

		foreach (UkraineSocketPool pool : cfg.m_aSocketPools)
		{
			if (!socketName.StartsWith(pool.m_sSocketPrefix))
				continue;

			if (Math.RandomFloat01() > pool.m_fSpawnChance || pool.m_aCandidatePrefabs.IsEmpty())
				return;

			ResourceName prefab = pool.m_aCandidatePrefabs.GetRandomElement();
			IEntity spawned = SpawnPrefab(prefab, pos, angles);
			if (spawned)
				site.m_aSpawnedActors.Insert(spawned);
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnFIAGarrison(UkraineProceduralSiteConfig cfg, vector center, ActiveUkraineSite site)
	{
		if (!cfg.m_aDefenderGroups || cfg.m_aDefenderGroups.IsEmpty())
			return;

		AIWaypoint defendWp = AIWaypoint.Cast(SpawnPrefab(m_sDefendWaypointPrefab, center, Vector.Zero));
		if (defendWp)
			site.m_aSpawnedActors.Insert(defendWp);

		int squads = Math.RandomIntInclusive(1, 2);
		for (int i = 0; i < squads; i++)
		{
			vector spawnOffset = Vector(Math.RandomFloat(-18, 18), 0, Math.RandomFloat(-18, 18));
			vector squadPos = center + spawnOffset;
			squadPos[1] = GetGame().GetWorld().GetSurfaceY(squadPos[0], squadPos[2]);

			ResourceName groupRes = cfg.m_aDefenderGroups.GetRandomElement();
			SCR_AIGroup group = SCR_AIGroup.Cast(SpawnPrefab(groupRes, squadPos, Vector.Zero));
			if (group)
			{
				site.m_aSpawnedActors.Insert(group);
				if (defendWp)
					group.AddWaypoint(defendWp);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Active Kill-Zone Logic: Active UAV Nests spot players in open fields & launch FPV/Mortar strikes
	protected void ProcessDroneAndMortarHarassment()
	{
		if (m_sIncomingThreatPrefab == "")
			return;

		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);
		if (playerIds.IsEmpty())
			return;

		foreach (ActiveUkraineSite site : m_aActiveSites)
		{
			if (site.m_eType != EUkraineObjType.UAV_PILOT_NEST)
				continue;

			if (IsTargetDestroyed(site.m_TargetEntity))
				continue;

			foreach (int playerId : playerIds)
			{
				IEntity playerEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
				if (!playerEnt)
					continue;

				SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(playerEnt);
				if (!char || char.GetCharacterController().IsDead())
					continue;

				vector playerPos = playerEnt.GetOrigin();
				if (vector.Distance(site.m_vPosition, playerPos) > m_fUavSpotRadius)
					continue;

				// Check if player has overhead tree canopy or building roof concealment
				if (HasOverheadConcealment(playerPos))
					continue;

				// Player is exposed in the open! Spawn incoming FPV drone or mortar round overhead
				vector strikeOrigin = playerPos + Vector(Math.RandomFloat(-20, 20), 55.0, Math.RandomFloat(-20, 20));
				vector strikeAngles = Vector(Math.RandomFloat(0, 360), -80.0, 0);
				SpawnPrefab(m_sIncomingThreatPrefab, strikeOrigin, strikeAngles);

				// 1 strike per active UAV nest per pulse
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasOverheadConcealment(vector pos)
	{
		BaseWorld world = GetGame().GetWorld();
		TraceParam trace = new TraceParam();
		trace.Start = pos + Vector(0, 1.5, 0);
		trace.End = pos + Vector(0, 22.0, 0);
		trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;

		float hit = world.TraceMove(trace, null);
		return (hit < 1.0 && trace.TraceEnt != null);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FindTacticalSitePosition(vector origin, float minDist, float maxDist, UkraineProceduralSiteConfig cfg, out vector outPos)
	{
		BaseWorld world = GetGame().GetWorld();
		float maxSlopeCos = Math.Cos(cfg.m_fMaxSlopeDeg * Math.DEG2RAD);

		for (int attempt = 0; attempt < 60; attempt++)
		{
			float angle = Math.RandomFloat(0, Math.PI2);
			float dist = Math.RandomFloat(minDist, maxDist);
			float x = origin[0] + Math.Cos(angle) * dist;
			float z = origin[2] + Math.Sin(angle) * dist;
			float surfaceY = world.GetSurfaceY(x, z);

			if (surfaceY <= world.GetOceanBaseHeight() + 1.5)
				continue;

			// Slope check
			TraceParam slopeTrace = new TraceParam();
			slopeTrace.Start = Vector(x, surfaceY + 2.0, z);
			slopeTrace.End = Vector(x, surfaceY - 2.0, z);
			slopeTrace.Flags = TraceFlags.WORLD;
			world.TraceMove(slopeTrace, null);

			if (slopeTrace.TraceNorm[1] < maxSlopeCos)
				continue;

			// Treeline / Canopy check if required for Posadka placement
			bool hasCanopy = HasOverheadConcealment(Vector(x, surfaceY, z));
			if (cfg.m_bRequireTreelineCover && !hasCanopy)
				continue;

			outPos = Vector(x, surfaceY, z);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsTargetDestroyed(IEntity target)
	{
		if (!target)
			return true;

		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.Cast(target.FindComponent(SCR_DamageManagerComponent));
		if (!dmg)
			return false;

		return (dmg.GetState() == EDamageState.DESTROYED);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSiteNeutralized(ActiveUkraineSite site)
	{
		site.m_bIsActive = false;

		SCR_CampaignMilitaryBaseManager baseMgr = GetCampaignBaseManager();
		if (baseMgr && site.m_iSupplyReward > 0)
		{
			SCR_CampaignMilitaryBaseComponent nearestBase = baseMgr.FindClosestBase(site.m_vPosition);
			if (nearestBase && nearestBase.GetFaction())
				nearestBase.AddSupplies(site.m_iSupplyReward);
		}

		// Delayed cleanup (5 min) so players can loot FIA weapons, ammo, & drones
		GetGame().GetCallqueue().CallLater(CleanupSiteEntities, 300000, false, site);
	}

	//------------------------------------------------------------------------------------------------
	protected void CleanupSiteEntities(ActiveUkraineSite site)
	{
		if (!site)
			return;

		foreach (IEntity ent : site.m_aSpawnedActors)
		{
			if (ent)
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
		}
		site.m_aSpawnedActors.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_CampaignMilitaryBaseManager GetCampaignBaseManager()
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign)
			return null;
		return campaign.GetBaseManager();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnPrefab(ResourceName prefab, vector pos, vector angles)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = TransformMode.WORLD;
		Math3D.AnglesToMatrix(angles, params.Transform);
		params.Transform[3] = pos;

		return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
	}
}
