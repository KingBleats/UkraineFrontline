//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Master Server-Authoritative Manager:
// - 3-Way Interchangeable Factions (BLUFOR vs OPFOR vs Hostile Separatists)
// - Dynamic 128-Player AI Scaling
// - Procedural Treeline/Rubble Sites (UAV Nests, EW Jammers, CASEVAC, Downed ISR Drones)
// - Fairness-Tuned Shoot-Downable FPV Drone Harassment
//------------------------------------------------------------------------------------------------

enum EUkraineSiteArchetype
{
	UAV_PILOT_NEST,
	EW_JAMMER_STATION,
	TREELINE_STRONGPOINT,
	CASEVAC_EXTRACTION,
	DOWNED_ISR_DRONE
}

class UkraineActiveSite
{
	EUkraineSiteArchetype m_eType;
	vector m_vPosition;
	IEntity m_AnchorEntity;
	IEntity m_TargetEntity;
	ref array<IEntity> m_aSpawnedEntities = {};
	float m_fExpireTimer = 600.0;
	int m_iSupplyReward = 650;
}

[ComponentEditorProps(category: "GameMode/UkrainePvPvE", description: "Master Ukraine Frontline 128 PvPvE Manager")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Vanilla fallback Anchor Composition", "et")]
	protected ResourceName m_sFallbackAnchorPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Vanilla fallback Objective Target (Radio/Ammo/Crate)", "et")]
	protected ResourceName m_sFallbackTargetPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Vanilla fallback Separatist AI Fireteam", "et")]
	protected ResourceName m_sFallbackSeparatistGroup;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Vanilla fallback FPV Drone / Mortar Threat Prefab", "et")]
	protected ResourceName m_sFallbackFpvPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "AI Defend Waypoint Prefab", "et")]
	protected ResourceName m_sDefendWaypointPrefab;

	protected ref SCR_UkraineModularSettings m_Settings;
	protected ref array<ref UkraineActiveSite> m_aActiveSites = {};
	protected ref array<IEntity> m_aLiveFpvDrones = {};
	protected ref map<int, float> m_mPlayerCooldownUntil = new map<int, float>();
	protected ref map<int, float> m_mPlayerOpenExposureSec = new map<int, float>();

	protected float m_fMaintTimer = 0;
	protected float m_fHarassTimer = 0;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer())
			return;

		m_Settings = SCR_UkraineConfigLoader.LoadSettings();
		ApplyFactionHostilityRules();
		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	SCR_UkraineModularSettings GetSettings()
	{
		return m_Settings;
	}

	//------------------------------------------------------------------------------------------------
	void ApplyUpdatedSettings(SCR_UkraineModularSettings newSettings)
	{
		if (!Replication.IsServer() || !newSettings)
			return;

		m_Settings = newSettings;
		SCR_UkraineConfigLoader.SaveSettings(m_Settings);
		ApplyFactionHostilityRules();
		PurgeDisabledModuleSites();
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyFactionHostilityRules()
	{
		SCR_FactionManager factionMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!factionMgr || !m_Settings)
			return;

		SCR_Faction sepFaction = SCR_Faction.Cast(factionMgr.GetFactionByKey(m_Settings.m_sSeparatistFactionKey));
		if (sepFaction)
			sepFaction.SetIsPlayable(m_Settings.m_bSeparatistPlayable);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!Replication.IsServer() || !m_Settings)
			return;

		m_fMaintTimer += timeSlice;
		if (m_fMaintTimer >= 25.0)
		{
			m_fMaintTimer = 0;
			MaintainGreyZoneSites(25.0);
		}

		m_fHarassTimer += timeSlice;
		if (m_fHarassTimer >= 6.0)
		{
			m_fHarassTimer = 0;
			ProcessFairDroneHarassment(6.0);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int ComputeDynamicAllowedSites()
	{
		if (!m_Settings.m_bEnableDynamicAiScaling)
			return m_Settings.m_iMaxConcurrentSites;

		int playerCount = GetGame().GetPlayerManager().GetPlayerCount();
		if (playerCount >= 100)
			return Math.Max(1, m_Settings.m_iMaxConcurrentSites - 2);
		if (playerCount >= 65)
			return Math.Max(2, m_Settings.m_iMaxConcurrentSites - 1);
		return m_Settings.m_iMaxConcurrentSites;
	}

	//------------------------------------------------------------------------------------------------
	protected void MaintainGreyZoneSites(float dt)
	{
		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			UkraineActiveSite site = m_aActiveSites[i];
			site.m_fExpireTimer -= dt;

			if (IsTargetDestroyed(site.m_TargetEntity) || site.m_fExpireTimer <= 0)
			{
				if (IsTargetDestroyed(site.m_TargetEntity))
					AwardNearestBaseSupplies(site.m_vPosition, site.m_iSupplyReward);

				CleanupSite(site);
				m_aActiveSites.Remove(i);
			}
		}

		int allowedSites = ComputeDynamicAllowedSites();
		while (m_aActiveSites.Count() < allowedSites)
		{
			if (!TrySpawnNextGreyZoneSite())
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void PurgeDisabledModuleSites()
	{
		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			UkraineActiveSite site = m_aActiveSites[i];
			if (!IsArchetypeEnabled(site.m_eType))
			{
				CleanupSite(site);
				m_aActiveSites.Remove(i);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsArchetypeEnabled(EUkraineSiteArchetype type)
	{
		switch (type)
		{
			case EUkraineSiteArchetype.UAV_PILOT_NEST: return m_Settings.m_bEnableDroneBases;
			case EUkraineSiteArchetype.EW_JAMMER_STATION: return m_Settings.m_bEnableEwJamming;
			case EUkraineSiteArchetype.TREELINE_STRONGPOINT: return m_Settings.m_bEnableTreelineStrongpoints;
			case EUkraineSiteArchetype.CASEVAC_EXTRACTION: return m_Settings.m_bEnableCasevacMissions;
			case EUkraineSiteArchetype.DOWNED_ISR_DRONE: return m_Settings.m_bEnableIsrCrashMissions;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool TrySpawnNextGreyZoneSite()
	{
		array<EUkraineSiteArchetype> enabledPool = {};
		if (m_Settings.m_bEnableDroneBases) enabledPool.Insert(EUkraineSiteArchetype.UAV_PILOT_NEST);
		if (m_Settings.m_bEnableEwJamming) enabledPool.Insert(EUkraineSiteArchetype.EW_JAMMER_STATION);
		if (m_Settings.m_bEnableTreelineStrongpoints) enabledPool.Insert(EUkraineSiteArchetype.TREELINE_STRONGPOINT);
		if (m_Settings.m_bEnableCasevacMissions) enabledPool.Insert(EUkraineSiteArchetype.CASEVAC_EXTRACTION);
		if (m_Settings.m_bEnableIsrCrashMissions) enabledPool.Insert(EUkraineSiteArchetype.DOWNED_ISR_DRONE);

		if (enabledPool.IsEmpty())
			return false;

		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign || !campaign.GetBaseManager())
			return false;

		array<SCR_CampaignMilitaryBaseComponent> bases = {};
		campaign.GetBaseManager().GetBases(bases);
		if (bases.Count() < 2)
			return false;

		SCR_CampaignMilitaryBaseComponent baseA = bases.GetRandomElement();
		SCR_CampaignMilitaryBaseComponent baseB = bases.GetRandomElement();
		if (!baseA || !baseB || baseA == baseB)
			return false;

		vector midPoint = vector.Lerp(baseA.GetOwner().GetOrigin(), baseB.GetOwner().GetOrigin(), Math.RandomFloat(0.25, 0.75));
		EUkraineSiteArchetype chosenType = enabledPool.GetRandomElement();
		bool requireCover = (chosenType != EUkraineSiteArchetype.DOWNED_ISR_DRONE);

		vector sitePos;
		if (!FindValidSitePosition(midPoint, 120.0, 600.0, requireCover, sitePos))
			return false;

		ResourceName anchorRes = SCR_UkraineConfigLoader.ResolveSafePrefab(m_Settings.m_sCustomAnchorPrefab, m_sFallbackAnchorPrefab);
		ResourceName targetRes = m_sFallbackTargetPrefab;
		ResourceName squadRes = SCR_UkraineConfigLoader.ResolveSafePrefab(m_Settings.m_sCustomSeparatistSquadPrefab, m_sFallbackSeparatistGroup);

		UkraineActiveSite site = new UkraineActiveSite();
		site.m_eType = chosenType;
		site.m_vPosition = sitePos;
		site.m_iSupplyReward = 750;

		vector yaw = Vector(Math.RandomFloat(0, 360), 0, 0);
		site.m_AnchorEntity = SpawnPrefab(anchorRes, sitePos, yaw);
		if (site.m_AnchorEntity)
			site.m_aSpawnedEntities.Insert(site.m_AnchorEntity);

		site.m_TargetEntity = SpawnPrefab(targetRes, sitePos, yaw);
		if (site.m_TargetEntity)
			site.m_aSpawnedEntities.Insert(site.m_TargetEntity);

		// Spawn 3rd-party Separatist garrison
		SCR_AIGroup group = SCR_AIGroup.Cast(SpawnPrefab(squadRes, sitePos + Vector(4, 0, 4), yaw));
		if (group)
		{
			site.m_aSpawnedEntities.Insert(group);
			AIWaypoint wp = AIWaypoint.Cast(SpawnPrefab(m_sDefendWaypointPrefab, sitePos, Vector.Zero));
			if (wp)
			{
				site.m_aSpawnedEntities.Insert(wp);
				group.AddWaypoint(wp);
			}
		}

		m_aActiveSites.Insert(site);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void ProcessFairDroneHarassment(float dt)
	{
		if (!m_Settings.m_bEnableDroneHarassment)
			return;

		for (int i = m_aLiveFpvDrones.Count() - 1; i >= 0; i--)
		{
			if (!m_aLiveFpvDrones[i])
				m_aLiveFpvDrones.Remove(i);
		}

		if (m_aLiveFpvDrones.Count() >= m_Settings.m_iMaxConcurrentDrones)
			return;

		ResourceName droneRes = SCR_UkraineConfigLoader.ResolveSafePrefab(m_Settings.m_sCustomFpvDronePrefab, m_sFallbackFpvPrefab);
		if (droneRes == "")
			return;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);

		foreach (UkraineActiveSite site : m_aActiveSites)
		{
			if (site.m_eType != EUkraineSiteArchetype.UAV_PILOT_NEST || IsTargetDestroyed(site.m_TargetEntity))
				continue;

			foreach (int playerId : playerIds)
			{
				if (m_aLiveFpvDrones.Count() >= m_Settings.m_iMaxConcurrentDrones)
					return;

				float cdUntil = 0;
				if (m_mPlayerCooldownUntil.Find(playerId, cdUntil) && nowSec < cdUntil)
					continue;

				IEntity playerEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
				SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(playerEnt);
				if (!char || char.GetCharacterController().IsDead())
					continue;

				vector playerPos = playerEnt.GetOrigin();
				if (IsNearFriendlyBase(playerPos, char.GetFactionKey(), m_Settings.m_fBaseSafeZoneRadius))
					continue;

				bool inRange = (vector.Distance(site.m_vPosition, playerPos) <= m_Settings.m_fUavSpotRadius);
				bool exposed = inRange && !HasOverheadConcealment(playerPos);

				float expTime = 0;
				m_mPlayerOpenExposureSec.Find(playerId, expTime);

				if (!exposed)
				{
					m_mPlayerOpenExposureSec.Set(playerId, 0);
					continue;
				}

				expTime += dt;
				m_mPlayerOpenExposureSec.Set(playerId, expTime);

				if (expTime < m_Settings.m_fOpenExposureTriggerSec)
					continue;

				vector launchPos = site.m_vPosition + Vector(0, 3.0, 0);
				IEntity drone = SpawnPrefab(droneRes, launchPos, Vector.Zero);
				if (drone)
				{
					SCR_AutonomousFpvDroneComponent fpv = SCR_AutonomousFpvDroneComponent.Cast(drone.FindComponent(SCR_AutonomousFpvDroneComponent));
					if (fpv)
						fpv.ConfigureAndAssign(playerEnt, m_Settings.m_fDroneCruiseSpeed);

					m_aLiveFpvDrones.Insert(drone);
					m_mPlayerOpenExposureSec.Set(playerId, 0);
					m_mPlayerCooldownUntil.Set(playerId, nowSec + m_Settings.m_fPerPlayerCooldownSec);
					break;
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	bool IsPositionEwJammed(vector pos)
	{
		if (!m_Settings || !m_Settings.m_bEnableEwJamming)
			return false;

		foreach (UkraineActiveSite site : m_aActiveSites)
		{
			if (site.m_eType == EUkraineSiteArchetype.EW_JAMMER_STATION && !IsTargetDestroyed(site.m_TargetEntity))
			{
				if (vector.Distance(site.m_vPosition, pos) <= m_Settings.m_fEwJammerRadius)
					return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsNearFriendlyBase(vector pos, FactionKey factionKey, float safeRadius)
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign || !campaign.GetBaseManager())
			return false;

		array<SCR_CampaignMilitaryBaseComponent> bases = {};
		campaign.GetBaseManager().GetBases(bases);
		foreach (SCR_CampaignMilitaryBaseComponent base : bases)
		{
			if (base && base.GetFaction() && base.GetFaction().GetFactionKey() == factionKey)
			{
				if (vector.Distance(base.GetOwner().GetOrigin(), pos) <= safeRadius)
					return true;
			}
		}
		return false;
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
	protected bool FindValidSitePosition(vector origin, float minDist, float maxDist, bool requireCover, out vector outPos)
	{
		BaseWorld world = GetGame().GetWorld();
		for (int i = 0; i < 60; i++)
		{
			float ang = Math.RandomFloat(0, Math.PI2);
			float dist = Math.RandomFloat(minDist, maxDist);
			float x = origin[0] + Math.Cos(ang) * dist;
			float z = origin[2] + Math.Sin(ang) * dist;
			float y = world.GetSurfaceY(x, z);

			if (y <= world.GetOceanBaseHeight() + 1.5)
				continue;

			vector cand = Vector(x, y, z);
			if (requireCover && !HasOverheadConcealment(cand))
				continue;

			outPos = cand;
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsTargetDestroyed(IEntity ent)
	{
		if (!ent)
			return true;
		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.Cast(ent.FindComponent(SCR_DamageManagerComponent));
		if (!dmg)
			return false;
		return (dmg.GetState() == EDamageState.DESTROYED);
	}

	//------------------------------------------------------------------------------------------------
	protected void AwardNearestBaseSupplies(vector pos, int amount)
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign || !campaign.GetBaseManager())
			return;
		SCR_CampaignMilitaryBaseComponent nearest = campaign.GetBaseManager().FindClosestBase(pos);
		if (nearest && nearest.GetFaction())
			nearest.AddSupplies(amount);
	}

	//------------------------------------------------------------------------------------------------
	protected void CleanupSite(UkraineActiveSite site)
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
