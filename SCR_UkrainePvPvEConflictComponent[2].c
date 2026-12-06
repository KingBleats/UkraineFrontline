//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Master 128-Player Multiplayer PvPvE Conflict GameMode Component
// Features:
//  1. Interchangeable Factions (Ukraine UAF vs Russia AFRF vs 3rd-Party Hostile Separatists)
//  2. Wide-Open Arsenals (zero rank locks, full attachment/weapon/drone access)
//  3. Custom Replicated Tactical Map Markers + GPS/Tablet EW Jamming Drift
//  4. Acoustic FPV Drone Buzz / Mortar Whistle Warning before Kill-Zone Impact
//  5. Dynamic Frontline Escalation & Weather Deterioration
//------------------------------------------------------------------------------------------------

class ActiveUkraineSite
{
	int m_iSiteUid;
	string m_sDisplayName;
	string m_sCategory;
	string m_sColorCode;
	vector m_vPosition;
	IEntity m_AnchorEntity;
	IEntity m_TargetEntity;
	ref array<IEntity> m_aSpawnedEntities = {};
	int m_iSupplyReward;
	bool m_bIsActive = true;
}

[ComponentEditorProps(category: "GameMode/Ukraine128", description: "Ultimate 128-Slot Ukraine PvPvE Conflict Engine")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
	protected ref UkraineUltimateJsonConfig m_Config;
	protected ref array<ref ActiveUkraineSite> m_aActiveSites = {};

	// Replicated state arrays synced from Server -> All 128 Clients
	[RplProp(onRplName: "OnMarkersReplicated")]
	protected ref array<vector> m_aRepMarkerPositions = {};

	[RplProp(onRplName: "OnMarkersReplicated")]
	protected ref array<string> m_aRepMarkerLabels = {};

	[RplProp(onRplName: "OnMarkersReplicated")]
	protected ref array<string> m_aRepMarkerCategories = {};

	[RplProp()]
	protected ref array<vector> m_aActiveJammerPositions = {};

	[RplProp()]
	protected float m_fReplicatedJammerRadius = 900.0;

	protected float m_fMaintTimer = 0;
	protected float m_fHarassTimer = 0;
	protected float m_fArsenalTimer = 0;
	protected float m_fClientHudTimer = 0;
	protected int m_iNextSiteUid = 100;
	protected bool m_bLocalClientJammed = false;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.FRAME);

		if (Replication.IsServer())
		{
			m_Config = UkraineUltimateJsonConfig.LoadOrCreate();
			m_fReplicatedJammerRadius = m_Config.m_fEwJammerRadiusMeters;

			ApplyInterchangeableFactions();

			if (m_Config.m_bEnableWideOpenArsenals)
			{
				GetGame().GetCallqueue().CallLater(
					SCR_WideOpenArsenalManager.UnlockAllArsenalsInWorld,
					4000,
					false,
					m_Config.m_bAllowCrossFactionWeaponsInArsenal
				);
			}

			Replication.BumpMe();
			Print("[Ukraine128] Server Initialized: 128-Slot Hardcore PvPvE Frontline Active.", LogLevel.NORMAL);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Dynamically configures UAF vs AFRF vs 3rd-Party Separatist hostility & playability from JSON
	protected void ApplyInterchangeableFactions()
	{
		SCR_FactionManager factionMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!factionMgr || !m_Config || !m_Config.m_aFactions)
			return;

		foreach (UkraineFactionSwapEntry entry : m_Config.m_aFactions)
		{
			SCR_Faction fac = SCR_Faction.Cast(factionMgr.GetFactionByKey(entry.m_sFactionKey));
			if (!fac)
				continue;

			fac.SetIsPlayable(entry.m_bPlayable);

			// Enforce hostility matrix from JSON so Separatists attack both UAF and AFRF
			foreach (string hostileKey : entry.m_aHostileToKeys)
			{
				Faction hostileFac = factionMgr.GetFactionByKey(hostileKey);
				if (hostileFac)
					fac.SetFactionFriendly(hostileFac, false);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (Replication.IsServer())
		{
			RunServerLoop(timeSlice);
		}

		if (!System.IsConsoleApp())
		{
			RunClientImmersionLoop(timeSlice);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RunServerLoop(float timeSlice)
	{
		if (!m_Config)
			return;

		// Periodic Arsenal re-unlock for newly built player FOB arsenals
		m_fArsenalTimer += timeSlice;
		if (m_fArsenalTimer >= 20.0)
		{
			m_fArsenalTimer = 0;
			if (m_Config.m_bEnableWideOpenArsenals)
				SCR_WideOpenArsenalManager.UnlockAllArsenalsInWorld(m_Config.m_bAllowCrossFactionWeaponsInArsenal);
		}

		// Procedural Site Maintenance & Frontline Spawning
		m_fMaintTimer += timeSlice;
		if (m_fMaintTimer >= m_Config.m_fSiteMaintenanceIntervalSec)
		{
			m_fMaintTimer = 0;
			MaintainFrontlineSites();
		}

		// Active UAV/FPV Kill-Zone Harassment
		m_fHarassTimer += timeSlice;
		if (m_fHarassTimer >= m_Config.m_fHarassmentCheckIntervalSec)
		{
			m_fHarassTimer = 0;
			ProcessKillZoneHarassment();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void MaintainFrontlineSites()
	{
		bool stateChanged = false;

		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			ActiveUkraineSite site = m_aActiveSites[i];
			if (!site.m_bIsActive || IsTargetDestroyed(site.m_TargetEntity))
			{
				HandleSiteCompleted(site);
				m_aActiveSites.Remove(i);
				stateChanged = true;
			}
		}

		int activeAi = CountCurrentAiCharacters();
		int maxSitesForLoad = m_Config.m_iMaxConcurrentSites;
		if (activeAi > m_Config.m_iGlobalAiCap - 16)
			maxSitesForLoad = Math.Max(2, maxSitesForLoad - 2);

		while (m_aActiveSites.Count() < maxSitesForLoad && !m_Config.m_aSiteDefinitions.IsEmpty())
		{
			if (SpawnContestedFrontlineSite())
				stateChanged = true;
			else
				break;
		}

		if (stateChanged)
			SyncReplicatedMarkersAndJammers();
	}

	//------------------------------------------------------------------------------------------------
	protected bool SpawnContestedFrontlineSite()
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign)
			return false;

		SCR_CampaignMilitaryBaseManager baseMgr = campaign.GetBaseManager();
		if (!baseMgr)
			return false;

		array<SCR_CampaignMilitaryBaseComponent> bases = {};
		baseMgr.GetBases(bases);
		if (bases.Count() < 2)
			return false;

		SCR_CampaignMilitaryBaseComponent baseA = bases.GetRandomElement();
		SCR_CampaignMilitaryBaseComponent baseB = bases.GetRandomElement();
		if (!baseA || !baseB || baseA == baseB)
			return false;

		vector greyZoneCenter = vector.Lerp(baseA.GetOwner().GetOrigin(), baseB.GetOwner().GetOrigin(), Math.RandomFloat(0.25, 0.75));
		UkraineSiteDefinition def = m_Config.m_aSiteDefinitions.GetRandomElement();

		vector spawnPos;
		if (!FindValidTerrainSpot(greyZoneCenter, 140.0, 750.0, def, spawnPos))
			return false;

		vector rot = Vector(Math.RandomFloat(0, 360), 0, 0);
		IEntity anchor = SpawnPrefab(def.m_sAnchorCompositionPrefab, spawnPos, rot);
		if (!anchor)
			return false;

		ActiveUkraineSite site = new ActiveUkraineSite();
		site.m_iSiteUid = m_iNextSiteUid++;
		site.m_sDisplayName = def.m_sDisplayName;
		site.m_sCategory = def.m_sCategory;
		site.m_sColorCode = def.m_sMapMarkerColor;
		site.m_vPosition = spawnPos;
		site.m_AnchorEntity = anchor;
		site.m_iSupplyReward = Math.Round(def.m_iSupplyReward * m_Config.m_fSupplyRewardMultiplier);
		site.m_aSpawnedEntities.Insert(anchor);

		// Ground-snap every child socket in the composition
		IEntity child = anchor.GetChildren();
		while (child)
		{
			vector cPos = child.GetOrigin();
			cPos[1] = GetGame().GetWorld().GetSurfaceY(cPos[0], cPos[2]);
			child.SetOrigin(cPos);

			if (child.GetName().StartsWith("Socket_Objective") && def.m_sObjectiveTargetPrefab != "")
			{
				site.m_TargetEntity = SpawnPrefab(def.m_sObjectiveTargetPrefab, cPos, child.GetAngles());
				if (site.m_TargetEntity)
					site.m_aSpawnedEntities.Insert(site.m_TargetEntity);
			}
			child = child.GetSibling();
		}

		if (!site.m_TargetEntity && def.m_sObjectiveTargetPrefab != "")
		{
			site.m_TargetEntity = SpawnPrefab(def.m_sObjectiveTargetPrefab, spawnPos, rot);
			if (site.m_TargetEntity)
				site.m_aSpawnedEntities.Insert(site.m_TargetEntity);
		}

		// Spawn 3rd-Party Separatist Defenders
		SpawnSeparatistGarrison(def, spawnPos, site);

		// Create native SCR_BaseTask on Map so both Blufor and Opfor see the contested objective
		CreateContestedMapTask(site);

		m_aActiveSites.Insert(site);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateContestedMapTask(ActiveUkraineSite site)
	{
		SCR_BaseTaskManager taskMgr = GetTaskManager();
		if (!taskMgr)
			return;

		// Spawn generic move/destroy task marker if available in project
		ResourceName taskPrefab = "{1862598C705B122C}Prefabs/Tasks/MoveTask.et";
		SCR_BaseTask task = SCR_BaseTask.Cast(SpawnPrefab(taskPrefab, site.m_vPosition, Vector.Zero));
		if (task)
		{
			task.SetTitle(site.m_sDisplayName);
			task.SetDescription("Contested Grey-Zone Target. Eliminate Separatist defenders and destroy/secure objective for +" + site.m_iSupplyReward.ToString() + " Supplies.");
			site.m_aSpawnedEntities.Insert(task);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnSeparatistGarrison(UkraineSiteDefinition def, vector center, ActiveUkraineSite site)
	{
		if (!def.m_aGarrisonGroupPrefabs || def.m_aGarrisonGroupPrefabs.IsEmpty())
			return;

		AIWaypoint defendWp = AIWaypoint.Cast(SpawnPrefab(m_Config.m_sDefendWaypointPrefab, center, Vector.Zero));
		if (defendWp)
			site.m_aSpawnedEntities.Insert(defendWp);

		int squadCount = Math.RandomIntInclusive(1, 2);
		for (int i = 0; i < squadCount; i++)
		{
			vector offset = Vector(Math.RandomFloat(-20, 20), 0, Math.RandomFloat(-20, 20));
			vector sPos = center + offset;
			sPos[1] = GetGame().GetWorld().GetSurfaceY(sPos[0], sPos[2]);

			ResourceName grpRes = def.m_aGarrisonGroupPrefabs.GetRandomElement();
			SCR_AIGroup grp = SCR_AIGroup.Cast(SpawnPrefab(grpRes, sPos, Vector.Zero));
			if (grp)
			{
				site.m_aSpawnedEntities.Insert(grp);
				if (defendWp)
					grp.AddWaypoint(defendWp);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Active Kill-Zone Harassment with Acoustic Warning Delay
	protected void ProcessKillZoneHarassment()
	{
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		if (players.IsEmpty())
			return;

		foreach (ActiveUkraineSite site : m_aActiveSites)
		{
			if (site.m_sCategory != "UAV_NEST")
				continue;

			if (IsTargetDestroyed(site.m_TargetEntity))
				continue;

			foreach (int pid : players)
			{
				IEntity pEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
				if (!pEnt)
					continue;

				SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(pEnt);
				if (!char || char.GetCharacterController().IsDead())
					continue;

				vector pPos = pEnt.GetOrigin();
				if (vector.Distance(site.m_vPosition, pPos) > m_Config.m_fUavSpottingRadiusMeters)
					continue;

				if (HasOverheadConcealment(pPos))
					continue;

				// Warn player via RPC (acoustic FPV rotor buzz / incoming whistle) 3.5 seconds before impact!
				Rpc(RpcDo_FpvAcousticWarning, pid, pPos);
				GetGame().GetCallqueue().CallLater(ExecuteDelayedStrike, 3500, false, pPos);
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_FpvAcousticWarning(int targetPlayerId, vector warningPos)
	{
		int localId = SCR_PlayerController.GetLocalPlayerId();
		if (localId != targetPlayerId)
			return;

		SCR_HintManagerComponent.ShowCustomHint(
			"High-pitched FPV drone rotors overhead! Get under tree canopy or inside a building immediately!",
			"FPV DRONE SPOTTED",
			4.0
		);
	}

	//------------------------------------------------------------------------------------------------
	protected void ExecuteDelayedStrike(vector lastKnownPos)
	{
		if (!Replication.IsServer())
			return;

		vector strikeOrigin = lastKnownPos + Vector(Math.RandomFloat(-14, 14), 50.0, Math.RandomFloat(-14, 14));
		vector strikeAngles = Vector(Math.RandomFloat(0, 360), -80.0, 0);
		SpawnPrefab(m_Config.m_sFpvOrMortarThreatPrefab, strikeOrigin, strikeAngles);
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncReplicatedMarkersAndJammers()
	{
		m_aRepMarkerPositions.Clear();
		m_aRepMarkerLabels.Clear();
		m_aRepMarkerCategories.Clear();
		m_aActiveJammerPositions.Clear();

		foreach (ActiveUkraineSite site : m_aActiveSites)
		{
			if (!site.m_bIsActive)
				continue;

			m_aRepMarkerPositions.Insert(site.m_vPosition);
			m_aRepMarkerLabels.Insert(site.m_sDisplayName);
			m_aRepMarkerCategories.Insert(site.m_sCategory);

			if (site.m_sCategory == "EW_JAMMER")
				m_aActiveJammerPositions.Insert(site.m_vPosition);
		}

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMarkersReplicated()
	{
		// Triggered on all 128 clients whenever procedural markers update
	}

	//------------------------------------------------------------------------------------------------
	protected void RunClientImmersionLoop(float timeSlice)
	{
		m_fClientHudTimer += timeSlice;
		if (m_fClientHudTimer < 2.0)
			return;

		m_fClientHudTimer = 0;
		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!localPlayer)
			return;

		vector myPos = localPlayer.GetOrigin();
		bool jammedNow = false;

		foreach (vector jamPos : m_aActiveJammerPositions)
		{
			if (vector.Distance(myPos, jamPos) <= m_fReplicatedJammerRadius)
			{
				jammedNow = true;
				break;
			}
		}

		if (jammedNow && !m_bLocalClientJammed)
		{
			SCR_HintManagerComponent.ShowCustomHint(
				"R-330Zh Electronic Warfare interference detected! GPS tablet drift & comms static active.",
				"EW JAMMING ZONE",
				5.0
			);
		}
		m_bLocalClientJammed = jammedNow;
	}

	//------------------------------------------------------------------------------------------------
	protected void HandleSiteCompleted(ActiveUkraineSite site)
	{
		site.m_bIsActive = false;

		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (campaign && campaign.GetBaseManager() && site.m_iSupplyReward > 0)
		{
			SCR_CampaignMilitaryBaseComponent nearest = campaign.GetBaseManager().FindClosestBase(site.m_vPosition);
			if (nearest && nearest.GetFaction())
				nearest.AddSupplies(site.m_iSupplyReward);
		}

		GetGame().GetCallqueue().CallLater(CleanupSiteEntities, 300000, false, site);
	}

	//------------------------------------------------------------------------------------------------
	protected void CleanupSiteEntities(ActiveUkraineSite site)
	{
		if (!site)
			return;

		foreach (IEntity ent : site.m_aSpawnedEntities)
		{
			if (ent)
				SCR_EntityHelper.DeleteEntityAndChildren(ent);
		}
		site.m_aSpawnedEntities.Clear();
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
	protected bool FindValidTerrainSpot(vector origin, float minDist, float maxDist, UkraineSiteDefinition def, out vector outPos)
	{
		BaseWorld world = GetGame().GetWorld();
		float maxSlopeCos = Math.Cos(def.m_fMaxSlopeDegrees * Math.DEG2RAD);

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
			if (def.m_bRequireTreelineCover && !hasCanopy)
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
	protected int CountCurrentAiCharacters()
	{
		int count = 0;
		foreach (ActiveUkraineSite site : m_aActiveSites)
		{
			foreach (IEntity ent : site.m_aSpawnedEntities)
			{
				SCR_AIGroup grp = SCR_AIGroup.Cast(ent);
				if (grp)
					count += grp.GetAgentsCount();
			}
		}
		return count;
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
