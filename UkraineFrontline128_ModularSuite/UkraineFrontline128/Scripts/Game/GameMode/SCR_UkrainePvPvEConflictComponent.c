//------------------------------------------------------------------------------------------------
// SCR_UkrainePvPvEConflictComponent.c
// Modular, dependency-free PvPvE Conflict manager for 128-player servers.
// Every subsystem (Drone Bases, Harassment, EW, CASEVAC, ISR, Arsenals) toggles cleanly at runtime.
//------------------------------------------------------------------------------------------------

enum EUkraineSiteKind
{
	DRONE_BASE,
	EW_JAMMER_SITE,
	TREELINE_STRONGPOINT,
	CASEVAC_EXTRACTION,
	ISR_DOWNED_DRONE
}

class UkraineActiveObjective
{
	int m_iId;
	EUkraineSiteKind m_eKind;
	string m_sTitle;
	vector m_vOrigin;
	IEntity m_TargetEntity;
	ref array<IEntity> m_aOwnedEntities = {};
	float m_fTimerRemaining = 600.0;
	bool m_bCompleted = false;
}

[ComponentEditorProps(category: "GameMode/UkraineModular", description: "Modular PvPvE Conflict Controller")]
class SCR_UkrainePvPvEConflictComponentClass : SCR_BaseGameModeComponentClass {}

class SCR_UkrainePvPvEConflictComponent : SCR_BaseGameModeComponent
{
	protected ref SCR_UkraineModularConfig m_Config;
	protected ref array<ref UkraineActiveObjective> m_aActiveObjectives = {};
	protected int m_iNextObjId = 1;
	protected float m_fMaintTimer = 0.0;
	protected float m_fHarassTimer = 0.0;

	// Safe Vanilla Fallbacks (No external mod dependencies required)
	protected static const ResourceName VANILLA_SHELL_FALLBACK = "{5B1A9C4D2E8F1023}Prefabs/Weapons/Ammo/Ammo_Shell_82mm_HE.et";
	protected static const ResourceName VANILLA_PROP_FALLBACK = "{7B8E3B9A4C2D1100}Prefabs/Props/Military/Comms/RadioSet_R107M_01.et";
	protected static const ResourceName VANILLA_DEFEND_WP = "{93291E72AC23930F}Prefabs/AI/Waypoints/AIWaypoint_Defend.et";

	//------------------------------------------------------------------------------------------------
	static SCR_UkrainePvPvEConflictComponent GetInstance()
	{
		BaseGameMode gm = GetGame().GetGameMode();
		if (!gm)
			return null;
		return SCR_UkrainePvPvEConflictComponent.Cast(gm.FindComponent(SCR_UkrainePvPvEConflictComponent));
	}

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
		ApplyFactionRules();
		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	// Called when Admin updates settings via the Parameter Box UI
	void ApplyNewConfigFromAdmin(SCR_UkraineModularConfig updated)
	{
		if (!Replication.IsServer() || !updated)
			return;

		m_Config = updated;
		m_Config.Save();
		ApplyFactionRules();

		// Immediately purge any active objectives whose module was just switched OFF
		for (int i = m_aActiveObjectives.Count() - 1; i >= 0; i--)
		{
			UkraineActiveObjective obj = m_aActiveObjectives[i];
			if (!IsKindEnabled(obj.m_eKind))
			{
				CleanupObjective(obj);
				m_aActiveObjectives.Remove(i);
			}
		}

		Print("[UkraineModular] Admin updated and saved mission parameters.", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsKindEnabled(EUkraineSiteKind kind)
	{
		if (!m_Config)
			return false;

		switch (kind)
		{
			case EUkraineSiteKind.DRONE_BASE: return m_Config.m_bEnableDroneBases;
			case EUkraineSiteKind.EW_JAMMER_SITE: return m_Config.m_bEnableEwJamming;
			case EUkraineSiteKind.TREELINE_STRONGPOINT: return m_Config.m_bEnableTreelineStrongpoints;
			case EUkraineSiteKind.CASEVAC_EXTRACTION: return m_Config.m_bEnableCasevacMissions;
			case EUkraineSiteKind.ISR_DOWNED_DRONE: return m_Config.m_bEnableIsrCrashMissions;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyFactionRules()
	{
		SCR_FactionManager fm = SCR_FactionManager.Cast(GetGame().GetFactionManager());
		if (!fm || !m_Config)
			return;

		SCR_Faction fBlu = SCR_Faction.Cast(fm.GetFactionByKey(m_Config.m_sBluforFactionKey));
		SCR_Faction fOpf = SCR_Faction.Cast(fm.GetFactionByKey(m_Config.m_sOpforFactionKey));
		SCR_Faction f3rd = SCR_Faction.Cast(fm.GetFactionByKey(m_Config.m_sThirdFactionKey));

		if (fBlu) fBlu.SetIsPlayable(true);
		if (fOpf) fOpf.SetIsPlayable(true);
		if (f3rd)
		{
			f3rd.SetIsPlayable(m_Config.m_bThirdFactionPlayable);
			if (m_Config.m_bThirdFactionHostileToAll)
			{
				if (fBlu) { f3rd.SetFactionFriendly(fBlu, false); fBlu.SetFactionFriendly(f3rd, false); }
				if (fOpf) { f3rd.SetFactionFriendly(fOpf, false); fOpf.SetFactionFriendly(f3rd, false); }
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!Replication.IsServer() || !m_Config)
			return;

		m_fMaintTimer += timeSlice;
		if (m_fMaintTimer >= 20.0)
		{
			m_fMaintTimer = 0.0;
			MaintainModularObjectives();
		}

		if (m_Config.m_bEnableDroneHarassment && m_Config.m_bEnableDroneBases)
		{
			m_fHarassTimer += timeSlice;
			if (m_fHarassTimer >= m_Config.m_fHarassmentIntervalSec)
			{
				m_fHarassTimer = 0.0;
				ProcessDroneHarassment();
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int GetScaledSiteLimit()
	{
		if (!m_Config.m_bEnableDynamicAiScaling)
			return m_Config.m_iMaxActiveGreyZoneSites;

		int playerCount = GetGame().GetPlayerManager().GetPlayerCount();
		if (playerCount >= 100)
			return Math.Max(1, m_Config.m_iMaxActiveGreyZoneSites - 2);
		if (playerCount >= 65)
			return Math.Max(2, m_Config.m_iMaxActiveGreyZoneSites - 1);

		return m_Config.m_iMaxActiveGreyZoneSites;
	}

	//------------------------------------------------------------------------------------------------
	protected void MaintainModularObjectives()
	{
		// Clean completed or destroyed objectives
		for (int i = m_aActiveObjectives.Count() - 1; i >= 0; i--)
		{
			UkraineActiveObjective obj = m_aActiveObjectives[i];
			if (obj.m_bCompleted || IsEntityDestroyed(obj.m_TargetEntity))
			{
				CleanupObjective(obj);
				m_aActiveObjectives.Remove(i);
			}
		}

		// Build list of currently enabled module types
		array<EUkraineSiteKind> enabledKinds = {};
		if (m_Config.m_bEnableDroneBases) enabledKinds.Insert(EUkraineSiteKind.DRONE_BASE);
		if (m_Config.m_bEnableEwJamming) enabledKinds.Insert(EUkraineSiteKind.EW_JAMMER_SITE);
		if (m_Config.m_bEnableTreelineStrongpoints) enabledKinds.Insert(EUkraineSiteKind.TREELINE_STRONGPOINT);
		if (m_Config.m_bEnableCasevacMissions) enabledKinds.Insert(EUkraineSiteKind.CASEVAC_EXTRACTION);
		if (m_Config.m_bEnableIsrCrashMissions) enabledKinds.Insert(EUkraineSiteKind.ISR_DOWNED_DRONE);

		if (enabledKinds.IsEmpty())
			return;

		int targetSites = GetScaledSiteLimit();
		while (m_aActiveObjectives.Count() < targetSites)
		{
			EUkraineSiteKind pick = enabledKinds.GetRandomElement();
			if (!TrySpawnModularSite(pick))
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool TrySpawnModularSite(EUkraineSiteKind kind)
	{
		SCR_GameModeCampaign campaign = SCR_GameModeCampaign.Cast(GetGame().GetGameMode());
		if (!campaign || !campaign.GetBaseManager())
			return false;

		array<SCR_CampaignMilitaryBaseComponent> bases = {};
		campaign.GetBaseManager().GetBases(bases);
		if (bases.Count() < 2)
			return false;

		SCR_CampaignMilitaryBaseComponent b1 = bases.GetRandomElement();
		SCR_CampaignMilitaryBaseComponent b2 = bases.GetRandomElement();
		if (!b1 || !b2 || b1 == b2)
			return false;

		vector mid = vector.Lerp(b1.GetOwner().GetOrigin(), b2.GetOwner().GetOrigin(), Math.RandomFloat(0.25, 0.75));
		vector pos;
		if (!FindValidGround(mid, 150.0, 600.0, pos))
			return false;

		UkraineActiveObjective obj = new UkraineActiveObjective();
		obj.m_iId = m_iNextObjId++;
		obj.m_eKind = kind;
		obj.m_vOrigin = pos;

		// Spawn Anchor Composition if valid
		ResourceName anchorRes = SCR_UkraineModularConfig.ResolveSafePrefab(m_Config.m_sAnchorCompositionPrefab, "");
		if (anchorRes != "")
		{
			IEntity anchor = SpawnPrefab(anchorRes, pos, Vector(Math.RandomFloat(0, 360), 0, 0));
			if (anchor)
				obj.m_aOwnedEntities.Insert(anchor);
		}

		// Resolve module-specific target prefab with safe vanilla fallback
		ResourceName targetPrefab = VANILLA_PROP_FALLBACK;
		if (kind == EUkraineSiteKind.DRONE_BASE)
		{
			obj.m_sTitle = "Enemy UAV / FPV Nest";
			targetPrefab = SCR_UkraineModularConfig.ResolveSafePrefab(m_Config.m_sOptionalDroneNestTargetPrefab, VANILLA_PROP_FALLBACK);
		}
		else if (kind == EUkraineSiteKind.EW_JAMMER_SITE)
		{
			obj.m_sTitle = "EW Jammer Station";
			targetPrefab = SCR_UkraineModularConfig.ResolveSafePrefab(m_Config.m_sOptionalEwJammerTargetPrefab, VANILLA_PROP_FALLBACK);
		}
		else if (kind == EUkraineSiteKind.ISR_DOWNED_DRONE)
		{
			obj.m_sTitle = "Downed ISR Recon Drone";
			targetPrefab = SCR_UkraineModularConfig.ResolveSafePrefab(m_Config.m_sOptionalIsrWreckPrefab, VANILLA_PROP_FALLBACK);
		}
		else if (kind == EUkraineSiteKind.CASEVAC_EXTRACTION)
		{
			obj.m_sTitle = "Pinned Wounded Squad (CASEVAC)";
			targetPrefab = SCR_UkraineModularConfig.ResolveSafePrefab(m_Config.m_sOptionalCasualtyCharacterPrefab, VANILLA_PROP_FALLBACK);
		}
		else
		{
			obj.m_sTitle = "Separatist Treeline Strongpoint";
		}

		obj.m_TargetEntity = SpawnPrefab(targetPrefab, pos, Vector.Zero);
		if (obj.m_TargetEntity)
			obj.m_aOwnedEntities.Insert(obj.m_TargetEntity);

		// Spawn 3rd-party defenders if squad prefabs exist & AI budget permits
		SpawnThirdPartyDefenders(pos, obj);

		m_aActiveObjectives.Insert(obj);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnThirdPartyDefenders(vector center, UkraineActiveObjective obj)
	{
		if (!m_Config.m_aThirdFactionSquadPrefabs || m_Config.m_aThirdFactionSquadPrefabs.IsEmpty())
			return;

		AIWorld aiWorld = GetGame().GetAIWorld();
		if (aiWorld && aiWorld.GetCurrentNumOfActiveAIs() >= m_Config.m_iAiHardCap)
			return;

		string squadGuid = m_Config.m_aThirdFactionSquadPrefabs.GetRandomElement();
		ResourceName validSquad = SCR_UkraineModularConfig.ResolveSafePrefab(squadGuid, "");
		if (validSquad == "")
			return;

		IEntity grpEnt = SpawnPrefab(validSquad, center + Vector(4, 0, 4), Vector.Zero);
		if (grpEnt)
		{
			obj.m_aOwnedEntities.Insert(grpEnt);
			AIWaypoint wp = AIWaypoint.Cast(SpawnPrefab(VANILLA_DEFEND_WP, center, Vector.Zero));
			SCR_AIGroup aiGrp = SCR_AIGroup.Cast(grpEnt);
			if (wp && aiGrp)
			{
				obj.m_aOwnedEntities.Insert(wp);
				aiGrp.AddWaypoint(wp);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ProcessDroneHarassment()
	{
		ResourceName threatPrefab = SCR_UkraineModularConfig.ResolveSafePrefab(
			m_Config.m_sOptionalDroneThreatPrefab,
			VANILLA_SHELL_FALLBACK
		);

		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		if (players.IsEmpty())
			return;

		foreach (UkraineActiveObjective obj : m_aActiveObjectives)
		{
			if (obj.m_eKind != EUkraineSiteKind.DRONE_BASE || IsEntityDestroyed(obj.m_TargetEntity))
				continue;

			foreach (int pid : players)
			{
				IEntity pEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(pid);
				if (!pEnt)
					continue;

				vector pPos = pEnt.GetOrigin();
				if (vector.Distance(obj.m_vOrigin, pPos) > m_Config.m_fUavSpotRadiusMeters)
					continue;

				if (HasOverheadCover(pPos))
					continue;

				// Spawn incoming drone/shell above exposed player
				vector dropPos = pPos + Vector(Math.RandomFloat(-20, 20), 55.0, Math.RandomFloat(-20, 20));
				SpawnPrefab(threatPrefab, dropPos, Vector(0, -80, 0));
				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasOverheadCover(vector pos)
	{
		TraceParam tr = new TraceParam();
		tr.Start = pos + Vector(0, 1.5, 0);
		tr.End = pos + Vector(0, 20.0, 0);
		tr.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		return (GetGame().GetWorld().TraceMove(tr, null) < 1.0 && tr.TraceEnt != null);
	}

	//------------------------------------------------------------------------------------------------
	protected bool FindValidGround(vector origin, float minD, float maxD, out vector outPos)
	{
		BaseWorld world = GetGame().GetWorld();
		for (int i = 0; i < 40; i++)
		{
			float a = Math.RandomFloat(0, Math.PI2);
			float d = Math.RandomFloat(minD, maxD);
			float x = origin[0] + Math.Cos(a) * d;
			float z = origin[2] + Math.Sin(a) * d;
			float y = world.GetSurfaceY(x, z);
			if (y > world.GetOceanBaseHeight() + 1.5)
			{
				outPos = Vector(x, y, z);
				return true;
			}
		}
		return false;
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
	protected void CleanupObjective(UkraineActiveObjective obj)
	{
		if (!obj)
			return;
		foreach (IEntity e : obj.m_aOwnedEntities)
		{
			if (e)
				SCR_EntityHelper.DeleteEntityAndChildren(e);
		}
		obj.m_aOwnedEntities.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity SpawnPrefab(ResourceName prefab, vector pos, vector angles)
	{
		if (prefab == "")
			return null;
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
			return null;
		EntitySpawnParams p = new EntitySpawnParams();
		p.TransformMode = TransformMode.WORLD;
		Math3D.AnglesToMatrix(angles, p.Transform);
		p.Transform[3] = pos;
		return GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), p);
	}
}
