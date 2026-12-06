//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// 128-Player Dedicated Server Authoritative + Replicated PvPvE Ukraine Conflict Component
// Supports:
//  - Hot-reloadable JSON config ($profile:UkrainePvPvE/ukraine_pvpve_rules.json or addon fallback)
//  - 128-slot AI budget cap (prevents server FPS drops under full player load)
//  - Three-way hostility enforcement (FIA attacks both BLUFOR and OPFOR)
//  - Replicated Map Markers & EW Jamming state synced to all 128 clients via RplProp
//  - Active UAV/FPV & Mortar kill-zone strikes against players exposed in open fields
//------------------------------------------------------------------------------------------------

enum EUkraineObjType
{
	UAV_PILOT_NEST,
	EW_JAMMER_STATION,
	FIA_TREELINE_STRONGPOINT,
	HIDDEN_AMMO_CACHE
}

class ActiveUkraineSite
{
	string m_sSiteName;
	EUkraineObjType m_eType;
	vector m_vPosition;
	IEntity m_AnchorEntity;
	IEntity m_TargetEntity;
	ref array<IEntity> m_aSpawnedActors = {};
	ref array<SCR_AIGroup> m_aSpawnedGroups = {};
	int m_iSupplyReward;
	bool m_bIsActive = true;
}

[ComponentEditorProps(category: "GameMode/UkrainePvPvE", description: "128-Slot MP PvPvE Ukraine Conflict Manager")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
	[Attribute("$profile:UkrainePvPvE/ukraine_pvpve_rules.json", UIWidgets.EditBox, "Server Profile JSON override path")]
	protected string m_sProfileJsonPath;

	[Attribute("{6A8F4C219D3B5E30}Configs/UkrainePvPvE/ukraine_pvpve_rules.json", UIWidgets.EditBox, "Addon fallback JSON path")]
	protected string m_sAddonJsonPath;

	[Attribute("{00931B36B2097149}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et", UIWidgets.ResourcePickerThumbnail, "Incoming FPV Drone or 82mm Mortar prefab", "et")]
	protected ResourceName m_sIncomingThreatPrefab;

	[Attribute("{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et", UIWidgets.ResourcePickerThumbnail, "AI Defend Waypoint", "et")]
	protected ResourceName m_sDefendWaypointPrefab;

	// Replicated EW Jammer coordinates synced to all 128 clients for client-side radio/map interference
	[RplProp(onRplName: "OnJammerPositionsUpdated")]
	protected ref array<vector> m_aReplicatedJammerPositions = {};

	[RplProp()]
	protected float m_fReplicatedJammerRadius = 850.0;

	protected ref UkraineRulesRootJson m_Rules;
	protected ref array<ref ActiveUkraineSite> m_aActiveSites = {};
	protected float m_fHarassmentTimer = 0;
	protected float m_fSiteMaintTimer = 0;
	protected float m_fFactionCheckTimer = 0;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (Replication.IsServer())
		{
			LoadJsonConfiguration();
			EnforceThreeWayHostility();
			SetEventMask(owner, EntityEvent.FRAME);
			Print("[UkrainePvPvE-128] Server initialized successfully.", LogLevel.NORMAL);
		}
		else
		{
			// Client-side EW interference check every 2 seconds
			GetGame().GetCallqueue().CallLater(ClientUpdateEWInterference, 2000, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void LoadJsonConfiguration()
	{
		m_Rules = new UkraineRulesRootJson();

		// Ensure profile directory exists for server admins
		FileIO.MakeDirectory("$profile:UkrainePvPvE");

		if (FileIO.FileExists(m_sProfileJsonPath))
		{
			m_Rules.LoadFromFile(m_sProfileJsonPath);
			Print("[UkrainePvPvE-128] Loaded server profile JSON: " + m_sProfileJsonPath, LogLevel.NORMAL);
		}
		else if (FileIO.FileExists(m_sAddonJsonPath))
		{
			m_Rules.LoadFromFile(m_sAddonJsonPath);
			// Copy default JSON to $profile so admins can edit it easily
			m_Rules.SaveToFile(m_sProfileJsonPath);
			Print("[UkrainePvPvE-128] Loaded addon JSON & exported editable copy to: " + m_sProfileJsonPath, LogLevel.NORMAL);
		}
		else
		{
			Print("[UkrainePvPvE-128] JSON config not found, using built-in defaults.", LogLevel.WARNING);
		}

		m_fReplicatedJammerRadius = m_Rules.ewJammerRadiusMeters;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	// Enforce FIA third-party hostility against both playable PvP factions
	protected void EnforceThreeWayHostility()
	{
		SCR_FactionManager factionMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!factionMgr)
			return;

		array<Faction> allFactions = {};
		factionMgr.GetFactionsList(allFactions);

		SCR_Faction fiaFaction = SCR_Faction.Cast(factionMgr.GetFactionByKey("FIA"));
		if (!fiaFaction)
			return;

		foreach (Faction other : allFactions)
		{
			SCR_Faction scrOther = SCR_Faction.Cast(other);
			if (!scrOther || scrOther == fiaFaction)
				continue;

			fiaFaction.SetFactionFriendly(scrOther, false);
			scrOther.SetFactionFriendly(fiaFaction, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!Replication.IsServer() || !m_Rules)
			return;

		// 1. Maintain FIA sites & enforce 128-player AI performance budget
		m_fSiteMaintTimer += timeSlice;
		if (m_fSiteMaintTimer >= m_Rules.siteMaintenanceIntervalSec)
		{
			m_fSiteMaintTimer = 0;
			MaintainProceduralSites();
			SyncJammerPositionsToClients();
		}

		// 2. Kill-zone UAV/FPV & Mortar harassment pulse
		m_fHarassmentTimer += timeSlice;
		if (m_fHarassmentTimer >= m_Rules.harassmentIntervalSec)
		{
			m_fHarassmentTimer = 0;
			ProcessDroneAndMortarHarassment();
		}

		// 3. Periodic hostility safeguard
		m_fFactionCheckTimer += timeSlice;
		if (m_fFactionCheckTimer >= 120.0)
		{
			m_fFactionCheckTimer = 0;
			EnforceThreeWayHostility();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int GetActiveFIAAICount()
	{
		int total = 0;
		foreach (ActiveUkraineSite site : m_aActiveSites)
		{
			foreach (SCR_AIGroup grp : site.m_aSpawnedGroups)
			{
				if (grp)
					total += grp.GetAgentsCount();
			}
		}
		return total;
	}

	//------------------------------------------------------------------------------------------------
	protected void MaintainProceduralSites()
	{
		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			ActiveUkraineSite site = m_aActiveSites[i];
			if (!site.m_bIsActive || IsTargetDestroyed(site.m_TargetEntity))
			{
				OnSiteNeutralized(site);
				m_aActiveSites.Remove(i);
			}
		}

		// Scale active AI budget dynamically based on connected player count (128-slot protection)
		int connectedPlayers = GetGame().GetPlayerManager().GetPlayerCount();
		int dynamicAICap = m_Rules.maxTotalFIAAI;
		if (connectedPlayers > 90)
			dynamicAICap = Math.Max(24, m_Rules.maxTotalFIAAI - 16);

		while (m_aActiveSites.Count() < m_Rules.maxConcurrentSites && !m_Rules.sites.IsEmpty())
		{
			if (GetActiveFIAAICount() >= dynamicAICap)
				break;

			if (!TrySpawnContestedSite())
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool TrySpawnContestedSite()
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign)
			return false;

		SCR_CampaignMilitaryBaseManager baseMgr = campaign.GetBaseManager();
		if (!baseMgr)
			return false;

		array<SCR_CampaignMilitaryBaseComponent> allBases = {};
		baseMgr.GetBases(allBases);
		if (allBases.Count() < 2)
			return false;

		SCR_CampaignMilitaryBaseComponent baseA = allBases.GetRandomElement();
		SCR_CampaignMilitaryBaseComponent baseB = allBases.GetRandomElement();
		if (!baseA || !baseB || baseA == baseB)
			return false;

		// Sample grey-zone midpoint between two Conflict bases
		vector midPoint = vector.Lerp(baseA.GetOwner().GetOrigin(), baseB.GetOwner().GetOrigin(), Math.RandomFloat(0.25, 0.75));
		UkraineSiteEntryJson cfg = m_Rules.sites.GetRandomElement();

		vector sitePos;
		if (!FindTacticalSitePosition(midPoint, 180.0, 750.0, cfg, sitePos))
			return false;

		// Prevent overlapping existing procedural sites
		foreach (ActiveUkraineSite existing : m_aActiveSites)
		{
			if (vector.Distance(existing.m_vPosition, sitePos) < 350.0)
				return false;
		}

		vector yawAngles = Vector(Math.RandomFloat(0, 360), 0, 0);
		IEntity anchor = SpawnPrefab(cfg.anchorComposition, sitePos, yawAngles);
		if (!anchor)
			return false;

		ActiveUkraineSite newSite = new ActiveUkraineSite();
		newSite.m_sSiteName = cfg.siteName;
		newSite.m_eType = ParseObjType(cfg.siteType);
		newSite.m_vPosition = sitePos;
		newSite.m_AnchorEntity = anchor;
		newSite.m_iSupplyReward = Math.Round(cfg.supplyReward * m_Rules.hardcoreSettings.supplyRewardMultiplier);
		newSite.m_aSpawnedActors.Insert(anchor);

		// Ground-snap all child sockets
		IEntity child = anchor.GetChildren();
		while (child)
		{
			vector childPos = child.GetOrigin();
			childPos[1] = GetGame().GetWorld().GetSurfaceY(childPos[0], childPos[2]);
			child.SetOrigin(childPos);

			if (child.GetName().StartsWith("Socket_Objective") && cfg.targetObjectPrefab != "")
			{
				newSite.m_TargetEntity = SpawnPrefab(cfg.targetObjectPrefab, childPos, child.GetAngles());
				if (newSite.m_TargetEntity)
					newSite.m_aSpawnedActors.Insert(newSite.m_TargetEntity);
			}
			child = child.GetSibling();
		}

		if (!newSite.m_TargetEntity && cfg.targetObjectPrefab != "")
		{
			newSite.m_TargetEntity = SpawnPrefab(cfg.targetObjectPrefab, sitePos, yawAngles);
			if (newSite.m_TargetEntity)
				newSite.m_aSpawnedActors.Insert(newSite.m_TargetEntity);
		}

		SpawnFIAGarrison(cfg, sitePos, newSite);
		m_aActiveSites.Insert(newSite);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnFIAGarrison(UkraineSiteEntryJson cfg, vector center, ActiveUkraineSite site)
	{
		if (cfg.defenderGroups.IsEmpty())
			return;

		AIWaypoint defendWp = AIWaypoint.Cast(SpawnPrefab(m_sDefendWaypointPrefab, center, Vector.Zero));
		if (defendWp)
			site.m_aSpawnedActors.Insert(defendWp);

		int squads = Math.RandomIntInclusive(1, 2);
		for (int i = 0; i < squads; i++)
		{
			vector offset = Vector(Math.RandomFloat(-18, 18), 0, Math.RandomFloat(-18, 18));
			vector squadPos = center + offset;
			squadPos[1] = GetGame().GetWorld().GetSurfaceY(squadPos[0], squadPos[2]);

			string groupRes = cfg.defenderGroups.GetRandomElement();
			SCR_AIGroup group = SCR_AIGroup.Cast(SpawnPrefab(groupRes, squadPos, Vector.Zero));
			if (group)
			{
				site.m_aSpawnedActors.Insert(group);
				site.m_aSpawnedGroups.Insert(group);
				if (defendWp)
					group.AddWaypoint(defendWp);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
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

			// Shuffle player check order for fairness in 128-slot matches
			int startIdx = Math.RandomInt(0, playerIds.Count());
			for (int k = 0; k < playerIds.Count(); k++)
			{
				int pid = playerIds[(startIdx + k) % playerIds.Count()];
				IEntity playerEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
				if (!playerEnt)
					continue;

				SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(playerEnt);
				if (!char || char.GetCharacterController().IsDead())
					continue;

				vector playerPos = playerEnt.GetOrigin();
				if (vector.Distance(site.m_vPosition, playerPos) > m_Rules.uavSpotRadiusMeters)
					continue;

				if (HasOverheadConcealment(playerPos))
					continue;

				// Spawn incoming FPV/Mortar strike 60m above exposed player
				vector strikePos = playerPos + Vector(Math.RandomFloat(-20, 20), 60.0, Math.RandomFloat(-20, 20));
				vector strikeAng = Vector(Math.RandomFloat(0, 360), -80.0, 0);
				SpawnPrefab(m_sIncomingThreatPrefab, strikePos, strikeAng);
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncJammerPositionsToClients()
	{
		m_aReplicatedJammerPositions.Clear();
		foreach (ActiveUkraineSite site : m_aActiveSites)
		{
			if (site.m_eType == EUkraineObjType.EW_JAMMER_STATION && !IsTargetDestroyed(site.m_TargetEntity))
				m_aReplicatedJammerPositions.Insert(site.m_vPosition);
		}
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	// Client-side EW Jammer effect when within jammer radius
	protected void ClientUpdateEWInterference()
	{
		if (Replication.IsServer() && System.IsConsoleApp())
			return;

		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!localPlayer)
			return;

		vector myPos = localPlayer.GetOrigin();
		bool isJammed = false;

		foreach (vector jamPos : m_aReplicatedJammerPositions)
		{
			if (vector.Distance(myPos, jamPos) <= m_fReplicatedJammerRadius)
			{
				isJammed = true;
				break;
			}
		}

		if (isJammed)
		{
			SCR_HintManagerComponent.ShowCustomHint(
				"Strong electromagnetic interference detected. Friendly UAV/GPS signals degraded.",
				"EW JAMMING ZONE",
				2.5
			);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnJammerPositionsUpdated()
	{
		// Hook for custom UI static/glitch overlays when jammer list replicates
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
	protected bool FindTacticalSitePosition(vector origin, float minDist, float maxDist, UkraineSiteEntryJson cfg, out vector outPos)
	{
		BaseWorld world = GetGame().GetWorld();
		float maxSlopeCos = Math.Cos(cfg.maxSlopeDeg * Math.DEG2RAD);

		for (int attempt = 0; attempt < 60; attempt++)
		{
			float angle = Math.RandomFloat(0, Math.PI2);
			float dist = Math.RandomFloat(minDist, maxDist);
			float x = origin[0] + Math.Cos(angle) * dist;
			float z = origin[2] + Math.Sin(angle) * dist;
			float surfaceY = world.GetSurfaceY(x, z);

			if (surfaceY <= world.GetOceanBaseHeight() + 1.5)
				continue;

			TraceParam slopeTrace = new TraceParam();
			slopeTrace.Start = Vector(x, surfaceY + 2.0, z);
			slopeTrace.End = Vector(x, surfaceY - 2.0, z);
			slopeTrace.Flags = TraceFlags.WORLD;
			world.TraceMove(slopeTrace, null);

			if (slopeTrace.TraceNorm[1] < maxSlopeCos)
				continue;

			bool hasCanopy = HasOverheadConcealment(Vector(x, surfaceY, z));
			if (cfg.requireTreelineCover && !hasCanopy)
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

		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (campaign && site.m_iSupplyReward > 0)
		{
			SCR_CampaignMilitaryBaseManager baseMgr = campaign.GetBaseManager();
			if (baseMgr)
			{
				SCR_CampaignMilitaryBaseComponent nearestBase = baseMgr.FindClosestBase(site.m_vPosition);
				if (nearestBase && nearestBase.GetFaction())
					nearestBase.AddSupplies(site.m_iSupplyReward);
			}
		}

		int cleanupMs = Math.Round(m_Rules.corpseCleanupDelaySec * 1000);
		GetGame().GetCallqueue().CallLater(CleanupSiteEntities, cleanupMs, false, site);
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
		site.m_aSpawnedGroups.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected EUkraineObjType ParseObjType(string typeStr)
	{
		if (typeStr == "UAV_PILOT_NEST")
			return EUkraineObjType.UAV_PILOT_NEST;
		if (typeStr == "EW_JAMMER_STATION")
			return EUkraineObjType.EW_JAMMER_STATION;
		if (typeStr == "HIDDEN_AMMO_CACHE")
			return EUkraineObjType.HIDDEN_AMMO_CACHE;
		return EUkraineObjType.FIA_TREELINE_STRONGPOINT;
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnPrefab(ResourceName prefab, vector pos, vector angles)
	{
		if (prefab == "")
			return null;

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
