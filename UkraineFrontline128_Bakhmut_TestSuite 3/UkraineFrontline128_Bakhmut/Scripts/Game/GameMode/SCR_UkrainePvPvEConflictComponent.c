//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Bakhmut Sector 128-Player Hardcore PvPvE Conflict Controller
// Supports both Urban Ruins & Posadka Treeline Belts, 3-Way Hostility, CASEVAC, EW, & Fair FPVs
//------------------------------------------------------------------------------------------------

enum EBakhmutSiteType
{
	UAV_PILOT_NEST,
	EW_JAMMER_STATION,
	TREELINE_OR_RUIN_STRONGPOINT,
	CASEVAC_PINNED_CASUALTY,
	DOWNED_ISR_DRONE
}

class ActiveBakhmutSite
{
	EBakhmutSiteType m_eType;
	vector m_vPosition;
	IEntity m_AnchorEntity;
	IEntity m_TargetEntity;
	ref array<IEntity> m_aSpawnedEntities = {};
	float m_fTimerSec = 0;
	bool m_bActive = true;
}

[ComponentEditorProps(category: "GameMode/UkrainePvPvE", description: "Bakhmut Sector PvPvE Conflict Manager")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Posadka / Rubble Anchor Composition", "et")]
	protected ResourceName m_sDefaultAnchorPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Default Destructible Objective Target (Antenna/Cache)", "et")]
	protected ResourceName m_sDefaultObjectiveTargetPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Default Shoot-Downable FPV Drone Prefab", "et")]
	protected ResourceName m_sDefaultFpvDronePrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Default Separatist Fireteam Group Prefab", "et")]
	protected ResourceName m_sDefaultSeparatistGroupPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "AI Defend Waypoint Prefab", "et")]
	protected ResourceName m_sDefendWaypointPrefab;

	protected ref SCR_UkraineModularConfig m_Config;
	protected ref array<ref ActiveBakhmutSite> m_aActiveSites = {};
	protected ref array<IEntity> m_aLiveFpvDrones = {};
	protected ref map<int, float> m_mPlayerCooldownUntil = new map<int, float>();
	protected ref map<int, float> m_mPlayerOpenExposureSec = new map<int, float>();

	protected float m_fSiteMaintAccum = 0;
	protected float m_fHarassAccum = 0;

	//------------------------------------------------------------------------------------------------
	SCR_UkraineModularConfig GetConfig()
	{
		if (!m_Config)
			m_Config = SCR_UkraineModularConfig.LoadOrCreate();
		return m_Config;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!Replication.IsServer())
			return;

		m_Config = SCR_UkraineModularConfig.LoadOrCreate();
		ApplyFactionHostilityRules();
		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	void ReloadAndApplyAdminSettings(SCR_UkraineModularConfig updatedCfg)
	{
		if (!Replication.IsServer() || !updatedCfg)
			return;

		m_Config = updatedCfg;
		m_Config.SaveToProfile();
		ApplyFactionHostilityRules();
		PurgeDisabledModuleSites();
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyFactionHostilityRules()
	{
		SCR_FactionManager factionMgr = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!factionMgr)
			return;

		SCR_Faction blufor = SCR_Faction.Cast(factionMgr.GetFactionByKey(m_Config.m_sBluforFactionKey));
		SCR_Faction opfor = SCR_Faction.Cast(factionMgr.GetFactionByKey(m_Config.m_sOpforFactionKey));
		SCR_Faction sep = SCR_Faction.Cast(factionMgr.GetFactionByKey(m_Config.m_sSeparatistFactionKey));

		if (sep)
			sep.SetIsPlayable(m_Config.m_bSeparatistPlayable);

		// Enforce strict 3-way hostility so FIA Separatists attack both BLUFOR and OPFOR
		if (blufor && opfor)
			blufor.SetFactionFriendly(opfor, false);
		if (blufor && sep)
		{
			blufor.SetFactionFriendly(sep, false);
			sep.SetFactionFriendly(blufor, false);
		}
		if (opfor && sep)
		{
			opfor.SetFactionFriendly(sep, false);
			sep.SetFactionFriendly(opfor, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!Replication.IsServer())
			return;

		m_fSiteMaintAccum += timeSlice;
		if (m_fSiteMaintAccum >= 25.0)
		{
			m_fSiteMaintAccum = 0;
			MaintainBakhmutGreyZone();
		}

		m_fHarassAccum += timeSlice;
		if (m_fHarassAccum >= m_Config.m_fHarassmentCheckIntervalSec)
		{
			float elapsed = m_fHarassAccum;
			m_fHarassAccum = 0;
			ProcessFairFpvDroneHarassment(elapsed);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Dynamically scales active AI & grey-zone sites across 1..128 players to protect tick FPS
	protected int ComputeScaledSiteLimit()
	{
		if (!m_Config.m_bEnableDynamicAiScaling)
			return m_Config.m_iMaxConcurrentGreyZoneSites;

		int playerCount = GetGame().GetPlayerManager().GetPlayerCount();
		if (playerCount <= 32)
			return m_Config.m_iMaxConcurrentGreyZoneSites;
		if (playerCount <= 80)
			return Math.Max(2, m_Config.m_iMaxConcurrentGreyZoneSites - 1);
		return Math.Max(2, m_Config.m_iMaxConcurrentGreyZoneSites - 2);
	}

	//------------------------------------------------------------------------------------------------
	protected void MaintainBakhmutGreyZone()
	{
		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			ActiveBakhmutSite site = m_aActiveSites[i];
			if (!site.m_bActive || IsEntityDestroyed(site.m_TargetEntity))
			{
				CleanupSiteDelayed(site);
				m_aActiveSites.Remove(i);
			}
		}

		int targetSites = ComputeScaledSiteLimit();
		while (m_aActiveSites.Count() < targetSites)
		{
			if (!TrySpawnBakhmutSectorObjective())
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool TrySpawnBakhmutSectorObjective()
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
		EBakhmutSiteType chosenType = PickEnabledSiteType();

		vector sitePos;
		if (!FindBakhmutTacticalSite(greyZoneCenter, 120.0, 550.0, sitePos))
			return false;

		ActiveBakhmutSite site = new ActiveBakhmutSite();
		site.m_eType = chosenType;
		site.m_vPosition = sitePos;

		vector yaw = Vector(Math.RandomFloat(0, 360), 0, 0);
		if (m_sDefaultAnchorPrefab != "")
		{
			site.m_AnchorEntity = SpawnPrefab(m_sDefaultAnchorPrefab, sitePos, yaw);
			if (site.m_AnchorEntity)
				site.m_aSpawnedEntities.Insert(site.m_AnchorEntity);
		}

		if (m_sDefaultObjectiveTargetPrefab != "")
		{
			site.m_TargetEntity = SpawnPrefab(m_sDefaultObjectiveTargetPrefab, sitePos, yaw);
			if (site.m_TargetEntity)
				site.m_aSpawnedEntities.Insert(site.m_TargetEntity);
		}

		// Spawn Separatist Defenders
		ResourceName sepGroup = SCR_UkraineModularConfig.ResolveSafePrefab(
			m_Config.m_sCustomSeparatistGroupGuid,
			m_sDefaultSeparatistGroupPrefab
		);
		if (sepGroup != "")
		{
			IEntity grpEnt = SpawnPrefab(sepGroup, sitePos + Vector(4, 0, 4), Vector.Zero);
			if (grpEnt)
				site.m_aSpawnedEntities.Insert(grpEnt);
		}

		m_aActiveSites.Insert(site);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected EBakhmutSiteType PickEnabledSiteType()
	{
		array<EBakhmutSiteType> pool = {};
		if (m_Config.m_bEnableDroneBases)
			pool.Insert(EBakhmutSiteType.UAV_PILOT_NEST);
		if (m_Config.m_bEnableEwJamming)
			pool.Insert(EBakhmutSiteType.EW_JAMMER_STATION);
		if (m_Config.m_bEnableCasevacMissions)
			pool.Insert(EBakhmutSiteType.CASEVAC_PINNED_CASUALTY);
		if (m_Config.m_bEnableIsrCrashMissions)
			pool.Insert(EBakhmutSiteType.DOWNED_ISR_DRONE);
		if (m_Config.m_bEnableTreelineAndRuinStrongpoints || pool.IsEmpty())
			pool.Insert(EBakhmutSiteType.TREELINE_OR_RUIN_STRONGPOINT);

		return pool.GetRandomElement();
	}

	//------------------------------------------------------------------------------------------------
	// Searches for concealed positions inside Bakhmut ruined buildings OR adjacent posadka tree belts
	protected bool FindBakhmutTacticalSite(vector origin, float minDist, float maxDist, out vector outPos)
	{
		BaseWorld world = GetGame().GetWorld();
		for (int attempt = 0; attempt < 60; attempt++)
		{
			float angle = Math.RandomFloat(0, Math.PI2);
			float dist = Math.RandomFloat(minDist, maxDist);
			float x = origin[0] + Math.Cos(angle) * dist;
			float z = origin[2] + Math.Sin(angle) * dist;
			float y = world.GetSurfaceY(x, z);

			if (y <= world.GetOceanBaseHeight() + 1.0)
				continue;

			vector candidate = Vector(x, y, z);
			if (HasOverheadConcealment(candidate))
			{
				outPos = candidate;
				return true;
			}
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Launches shoot-downable FPV drones from active UAV Nests with anti-spam fairness guardrails
	protected void ProcessFairFpvDroneHarassment(float deltaSec)
	{
		if (!m_Config.m_bEnableDroneHarassment)
			return;

		ResourceName dronePrefab = SCR_UkraineModularConfig.ResolveSafePrefab(
			m_Config.m_sCustomFpvDroneGuid,
			m_sDefaultFpvDronePrefab
		);
		if (dronePrefab == "")
			return;

		for (int i = m_aLiveFpvDrones.Count() - 1; i >= 0; i--)
		{
			if (!m_aLiveFpvDrones[i])
				m_aLiveFpvDrones.Remove(i);
		}

		if (m_aLiveFpvDrones.Count() >= m_Config.m_iMaxConcurrentDrones)
			return;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		array<int> playerIds = {};
		GetGame().GetPlayerManager().GetPlayers(playerIds);

		foreach (ActiveBakhmutSite site : m_aActiveSites)
		{
			if (site.m_eType != EBakhmutSiteType.UAV_PILOT_NEST || IsEntityDestroyed(site.m_TargetEntity))
				continue;

			foreach (int pid : playerIds)
			{
				if (m_aLiveFpvDrones.Count() >= m_Config.m_iMaxConcurrentDrones)
					return;

				float cdEnd = 0;
				if (m_mPlayerCooldownUntil.Find(pid, cdEnd) && nowSec < cdEnd)
					continue;

				IEntity playerEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
				SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(playerEnt);
				if (!char || char.GetCharacterController().IsDead())
					continue;

				vector pPos = playerEnt.GetOrigin();
				if (IsNearFriendlyBase(pPos, char.GetFactionKey(), m_Config.m_fBaseSafeZoneRadius))
					continue;

				bool exposed = (vector.Distance(site.m_vPosition, pPos) <= m_Config.m_fUavSpotRadius) && !HasOverheadConcealment(pPos);
				float expSec = 0;
				m_mPlayerOpenExposureSec.Find(pid, expSec);

				if (!exposed)
				{
					m_mPlayerOpenExposureSec.Set(pid, 0);
					continue;
				}

				expSec += deltaSec;
				m_mPlayerOpenExposureSec.Set(pid, expSec);

				if (expSec < m_Config.m_fOpenExposureTriggerSec)
					continue;

				vector launchPos = site.m_vPosition + Vector(0, 3.0, 0);
				IEntity drone = SpawnPrefab(dronePrefab, launchPos, Vector.Zero);
				if (drone)
				{
					SCR_AutonomousFpvDroneComponent fpv = SCR_AutonomousFpvDroneComponent.Cast(
						drone.FindComponent(SCR_AutonomousFpvDroneComponent)
					);
					if (fpv)
						fpv.ConfigureLaunch(playerEnt, m_Config.m_fDroneCruiseSpeed);

					m_aLiveFpvDrones.Insert(drone);
					m_mPlayerOpenExposureSec.Set(pid, 0);
					m_mPlayerCooldownUntil.Set(pid, nowSec + m_Config.m_fPerPlayerCooldownSec);
					break;
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsNearFriendlyBase(vector pos, FactionKey factionKey, float radius)
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign)
			return false;

		SCR_CampaignMilitaryBaseManager baseMgr = campaign.GetBaseManager();
		if (!baseMgr)
			return false;

		array<SCR_CampaignMilitaryBaseComponent> bases = {};
		baseMgr.GetBases(bases);
		foreach (SCR_CampaignMilitaryBaseComponent b : bases)
		{
			if (!b || !b.GetFaction())
				continue;
			if (b.GetFaction().GetFactionKey() == factionKey && vector.Distance(pos, b.GetOwner().GetOrigin()) <= radius)
				return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasOverheadConcealment(vector pos)
	{
		TraceParam trace = new TraceParam();
		trace.Start = pos + Vector(0, 1.5, 0);
		trace.End = pos + Vector(0, 22.0, 0);
		trace.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		float hit = GetGame().GetWorld().TraceMove(trace, null);
		return (hit < 1.0 && trace.TraceEnt != null);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsEntityDestroyed(IEntity ent)
	{
		if (!ent)
			return true;
		SCR_DamageManagerComponent dmg = SCR_DamageManagerComponent.Cast(ent.FindComponent(SCR_DamageManagerComponent));
		return (dmg && dmg.GetState() == EDamageState.DESTROYED);
	}

	//------------------------------------------------------------------------------------------------
	protected void PurgeDisabledModuleSites()
	{
		for (int i = m_aActiveSites.Count() - 1; i >= 0; i--)
		{
			ActiveBakhmutSite s = m_aActiveSites[i];
			bool disable = (s.m_eType == EBakhmutSiteType.UAV_PILOT_NEST && !m_Config.m_bEnableDroneBases)
				|| (s.m_eType == EBakhmutSiteType.EW_JAMMER_STATION && !m_Config.m_bEnableEwJamming)
				|| (s.m_eType == EBakhmutSiteType.CASEVAC_PINNED_CASUALTY && !m_Config.m_bEnableCasevacMissions)
				|| (s.m_eType == EBakhmutSiteType.DOWNED_ISR_DRONE && !m_Config.m_bEnableIsrCrashMissions);

			if (disable)
			{
				CleanupSiteNow(s);
				m_aActiveSites.Remove(i);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CleanupSiteDelayed(ActiveBakhmutSite site)
	{
		GetGame().GetCallqueue().CallLater(CleanupSiteNow, 180000, false, site);
	}

	//------------------------------------------------------------------------------------------------
	protected void CleanupSiteNow(ActiveBakhmutSite site)
	{
		if (!site)
			return;
		foreach (IEntity e : site.m_aSpawnedEntities)
		{
			if (e)
				SCR_EntityHelper.DeleteEntityAndChildren(e);
		}
		site.m_aSpawnedEntities.Clear();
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
