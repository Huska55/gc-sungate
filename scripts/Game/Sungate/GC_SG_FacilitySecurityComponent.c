enum GC_SG_EAlertLevel
{
	NORMAL = 0,
	STANDBY_AMBER = 1,
	RED_ALERT = 2
}

[ComponentEditorProps(category: "GameScripted/Sungate", description: "Controls ROC bunker sliding armored blast doors, facility alert level, and two-key self-destruct sequence.")]
class GC_SG_FacilitySecurityComponentClass : ScriptComponentClass
{
}

//! Replicated facility lockdown and emergency control system attached to GC_SG_SGC_Facility.
class GC_SG_FacilitySecurityComponent : ScriptComponent
{
	[Attribute("60", UIWidgets.Slider, "Self-destruct countdown duration in seconds.", "15 300 5")]
	protected int m_iSelfDestructDuration;

	[Attribute("25", UIWidgets.Slider, "Seconds before an unpaired single self-destruct key resets automatically.", "10 60 5")]
	protected int m_iKeyTimeoutSeconds;

	[Attribute("28", UIWidgets.Slider, "Detonation blast radius inside Granite Peak Complex (metres).", "10 50 1")]
	protected float m_fDetonationRadius;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected bool m_bBlastDoorsSealed;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected int m_eAlertLevel;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected bool m_bKeyATurned;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected bool m_bKeyBTurned;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected bool m_bSelfDestructArmed;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected int m_iSelfDestructSecondsLeft;

	[RplProp(onRplName: "OnSecurityStateChanged")]
	protected string m_sSecurityStatus;

	protected int m_iKeyAPlayerId = -1;
	protected int m_iKeyBPlayerId = -1;
	protected float m_fDoorProgress;
	protected bool m_bDoorsInitialized;
	protected IEntity m_DoorCenterL;
	protected IEntity m_DoorCenterR;
	protected IEntity m_DoorEast;
	protected IEntity m_DoorWest;
	protected bool m_bSlotsCached;
	protected LightEntity m_DetonationFlash;

	protected static ref array<GC_SG_FacilitySecurityComponent> s_aAllFacilities = {};
	protected static const float DOOR_TRAVEL_SPEED = 0.56; // ~1.8s full travel

	//------------------------------------------------------------------------------------------------
	static GC_SG_FacilitySecurityComponent FindNearest(vector worldPos, float maxDist = 45.0)
	{
		GC_SG_FacilitySecurityComponent best;
		float bestSq = maxDist * maxDist;
		foreach (GC_SG_FacilitySecurityComponent fac : s_aAllFacilities)
		{
			if (!fac || !fac.GetOwner())
				continue;

			float dSq = vector.DistanceSq(worldPos, fac.GetOwner().GetOrigin());
			if (dSq <= bestSq)
			{
				bestSq = dSq;
				best = fac;
			}
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_FacilitySecurityComponent FindByRplId(RplId rplId)
	{
		if (!rplId.IsValid())
			return null;

		RplComponent rplComp = RplComponent.Cast(Replication.FindItem(rplId));
		if (!rplComp || !rplComp.GetEntity())
			return null;

		return GC_SG_FacilitySecurityComponent.Cast(rplComp.GetEntity().FindComponent(GC_SG_FacilitySecurityComponent));
	}

	//------------------------------------------------------------------------------------------------
	RplId GetFacilityRplId()
	{
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();

		return rpl.Id();
	}

	//------------------------------------------------------------------------------------------------
	bool AreBlastDoorsSealed()
	{
		return m_bBlastDoorsSealed;
	}

	//------------------------------------------------------------------------------------------------
	int GetAlertLevel()
	{
		return m_eAlertLevel;
	}

	//------------------------------------------------------------------------------------------------
	string GetAlertLevelLabel()
	{
		switch (m_eAlertLevel)
		{
			case GC_SG_EAlertLevel.STANDBY_AMBER:
				return "STANDBY AMBER";
			case GC_SG_EAlertLevel.RED_ALERT:
				return "RED ALERT";
		}
		return "NORMAL";
	}

	//------------------------------------------------------------------------------------------------
	bool IsKeyTurned(int keyIndex)
	{
		if (keyIndex == 0)
			return m_bKeyATurned;
		return m_bKeyBTurned;
	}

	//------------------------------------------------------------------------------------------------
	bool IsSelfDestructArmed()
	{
		return m_bSelfDestructArmed;
	}

	//------------------------------------------------------------------------------------------------
	int GetSelfDestructSecondsLeft()
	{
		return m_iSelfDestructSecondsLeft;
	}

	//------------------------------------------------------------------------------------------------
	string GetSecurityStatus()
	{
		return m_sSecurityStatus;
	}

	//------------------------------------------------------------------------------------------------
	// Server-authoritative actions
	//------------------------------------------------------------------------------------------------
	void ServerToggleBlastDoors()
	{
		if (!Replication.IsServer())
			return;

		m_bBlastDoorsSealed = !m_bBlastDoorsSealed;
		if (m_bBlastDoorsSealed)
			m_sSecurityStatus = "BLAST DOORS SEALED";
		else
			m_sSecurityStatus = "BLAST DOORS OPEN";

		SyncState();
		Rpc(RpcDo_PlayDoorMoveSound);
		RpcDo_PlayDoorMoveSound();
	}

	//------------------------------------------------------------------------------------------------
	void ServerSetBlastDoorsSealed(bool isSealed)
	{
		if (!Replication.IsServer() || m_bBlastDoorsSealed == isSealed)
			return;

		ServerToggleBlastDoors();
	}

	//------------------------------------------------------------------------------------------------
	void ServerCycleAlertLevel()
	{
		if (!Replication.IsServer())
			return;

		m_eAlertLevel = (m_eAlertLevel + 1) % 3;
		m_sSecurityStatus = string.Format("ALERT: %1", GetAlertLevelLabel());
		SyncState();
		Rpc(RpcDo_PlayAlertTone, m_eAlertLevel);
		RpcDo_PlayAlertTone(m_eAlertLevel);
	}

	//------------------------------------------------------------------------------------------------
	void ServerSetAlertLevel(int level)
	{
		if (!Replication.IsServer())
			return;

		m_eAlertLevel = Math.Clamp(level, 0, 2);
		m_sSecurityStatus = string.Format("ALERT: %1", GetAlertLevelLabel());
		SyncState();
		Rpc(RpcDo_PlayAlertTone, m_eAlertLevel);
		RpcDo_PlayAlertTone(m_eAlertLevel);
	}

	//------------------------------------------------------------------------------------------------
	void ServerTurnDestructKey(int keyIndex, int playerId = -1)
	{
		if (!Replication.IsServer() || m_bSelfDestructArmed)
			return;

		if (keyIndex == 0)
		{
			m_bKeyATurned = true;
			m_iKeyAPlayerId = playerId;
		}
		else
		{
			m_bKeyBTurned = true;
			m_iKeyBPlayerId = playerId;
		}

		GetGame().GetCallqueue().Remove(ServerResetUnpairedKeys);
		if (m_bKeyATurned && m_bKeyBTurned)
		{
			m_bSelfDestructArmed = true;
			m_iSelfDestructSecondsLeft = Math.Max(15, m_iSelfDestructDuration);
			m_eAlertLevel = GC_SG_EAlertLevel.RED_ALERT;
			m_sSecurityStatus = string.Format("SELF-DESTRUCT ARMED: T-%1s", m_iSelfDestructSecondsLeft);
			SyncState();
			Rpc(RpcDo_PlayAlertTone, GC_SG_EAlertLevel.RED_ALERT);
			RpcDo_PlayAlertTone(GC_SG_EAlertLevel.RED_ALERT);
			GetGame().GetCallqueue().Remove(ServerTickSelfDestruct);
			GetGame().GetCallqueue().CallLater(ServerTickSelfDestruct, 1000, true);
		}
		else
		{
			string keyName = "A";
			if (keyIndex == 1)
				keyName = "B";
			m_sSecurityStatus = string.Format("DESTRUCT KEY %1 ARMED - TURN SECOND KEY", keyName);
			SyncState();
			Rpc(RpcDo_PlayAlertTone, GC_SG_EAlertLevel.STANDBY_AMBER);
			RpcDo_PlayAlertTone(GC_SG_EAlertLevel.STANDBY_AMBER);
			GetGame().GetCallqueue().CallLater(ServerResetUnpairedKeys, Math.Max(10, m_iKeyTimeoutSeconds) * 1000, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerResetUnpairedKeys()
	{
		if (!Replication.IsServer() || m_bSelfDestructArmed)
			return;

		m_bKeyATurned = false;
		m_bKeyBTurned = false;
		m_iKeyAPlayerId = -1;
		m_iKeyBPlayerId = -1;
		m_sSecurityStatus = "DESTRUCT KEYS TIMED OUT";
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	void ServerAbortSelfDestruct()
	{
		if (!Replication.IsServer())
			return;

		GetGame().GetCallqueue().Remove(ServerTickSelfDestruct);
		GetGame().GetCallqueue().Remove(ServerResetUnpairedKeys);
		m_bSelfDestructArmed = false;
		m_iSelfDestructSecondsLeft = 0;
		m_bKeyATurned = false;
		m_bKeyBTurned = false;
		m_iKeyAPlayerId = -1;
		m_iKeyBPlayerId = -1;
		if (m_eAlertLevel == GC_SG_EAlertLevel.RED_ALERT)
			m_eAlertLevel = GC_SG_EAlertLevel.STANDBY_AMBER;
		m_sSecurityStatus = "SELF-DESTRUCT ABORTED";
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerTickSelfDestruct()
	{
		if (!Replication.IsServer() || !m_bSelfDestructArmed)
		{
			GetGame().GetCallqueue().Remove(ServerTickSelfDestruct);
			return;
		}

		m_iSelfDestructSecondsLeft--;
		if (m_iSelfDestructSecondsLeft <= 0)
		{
			GetGame().GetCallqueue().Remove(ServerTickSelfDestruct);
			ServerExecuteDetonation();
			return;
		}

		m_sSecurityStatus = string.Format("SELF-DESTRUCT ARMED: T-%1s", m_iSelfDestructSecondsLeft);
		SyncState();
		if (m_iSelfDestructSecondsLeft <= 10 || (m_iSelfDestructSecondsLeft % 5) == 0)
		{
			Rpc(RpcDo_PlayAlertTone, GC_SG_EAlertLevel.RED_ALERT);
			RpcDo_PlayAlertTone(GC_SG_EAlertLevel.RED_ALERT);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerExecuteDetonation()
	{
		m_bSelfDestructArmed = false;
		m_iSelfDestructSecondsLeft = 0;
		m_bKeyATurned = false;
		m_bKeyBTurned = false;
		m_sSecurityStatus = "DETONATION COMPLETE";
		SyncState();
		Rpc(RpcDo_PlayDetonationFX);
		RpcDo_PlayDetonationFX();

		vector blastCenter = GetOwner().CoordToParent(Vector(0.0, 2.5, 0.0));
		array<IEntity> victims = {};
		m_aTempVictims = victims;
		GetGame().GetWorld().QueryEntitiesBySphere(blastCenter, m_fDetonationRadius, CollectDetonationVictim, null, EQueryEntitiesFlags.DYNAMIC);
		m_aTempVictims = null;

		foreach (IEntity ent : victims)
		{
			if (!ent)
				continue;

			DamageManagerComponent dmg = DamageManagerComponent.Cast(ent.FindComponent(DamageManagerComponent));
			if (dmg && dmg.GetState() != EDamageState.DESTROYED)
				dmg.SetHealthScaled(0.0);
		}
	}

	protected ref array<IEntity> m_aTempVictims;

	//------------------------------------------------------------------------------------------------
	protected bool CollectDetonationVictim(IEntity ent)
	{
		if (ent && m_aTempVictims && ChimeraCharacter.Cast(ent))
			m_aTempVictims.Insert(ent);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncState()
	{
		Replication.BumpMe();
		OnSecurityStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSecurityStateChanged()
	{
		if (!System.IsConsoleApp() && m_bSelfDestructArmed && m_iSelfDestructSecondsLeft > 0)
		{
			if (m_iSelfDestructSecondsLeft == m_iSelfDestructDuration || m_iSelfDestructSecondsLeft <= 10 || (m_iSelfDestructSecondsLeft % 10) == 0)
			{
				SCR_HintManagerComponent.ShowCustomHint(
					string.Format("WARNING: FACILITY SELF-DESTRUCT IN %1 SECONDS. ABORT AT CONTROL ROOM SECURITY PANEL.", m_iSelfDestructSecondsLeft),
					"GRANITE PEAK LOCKDOWN",
					3.5,
					false,
					EFieldManualEntryId.NONE,
					false
				);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	// Audio & VFX RPCs
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayDoorMoveSound()
	{
		if (System.IsConsoleApp() || !GetOwner())
			return;

		vector mat[4];
		GetOwner().GetWorldTransform(mat);
		mat[3] = GetOwner().CoordToParent(Vector(0.0, 2.2, 8.68));
		AudioSystem.PlayEvent("{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp", "SOUND_SG_IRIS_MOVE", mat);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayAlertTone(int level)
	{
		if (System.IsConsoleApp() || !GetOwner())
			return;

		vector mat[4];
		GetOwner().GetWorldTransform(mat);
		mat[3] = GetOwner().CoordToParent(Vector(0.0, 5.2, 10.5));
		string evt = "SOUND_SG_DHD_KEY";
		if (level >= GC_SG_EAlertLevel.RED_ALERT)
			evt = "SOUND_SG_DIAL_FAIL";
		AudioSystem.PlayEvent("{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp", evt, mat);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayDetonationFX()
	{
		if (System.IsConsoleApp() || !GetOwner())
			return;

		vector mat[4];
		GetOwner().GetWorldTransform(mat);
		mat[3] = GetOwner().CoordToParent(Vector(0.0, 2.5, -2.0));
		AudioSystem.PlayEvent("{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp", "SOUND_SG_KAWOOSH", mat);

		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.Transform[0] = mat[0];
		params.Transform[1] = mat[1];
		params.Transform[2] = mat[2];
		params.Transform[3] = mat[3];
		ParticleEffectEntity.SpawnParticleEffect("{17B0A4FD3711AACF}Particles/Blasts/Blast_medium_water.ptc", params);

		ClearDetonationFlash();
		m_DetonationFlash = LightEntity.CreateLight(LightType.POINT, 0, 35.0, Color.FromRGBA(255, 190, 90, 255), 8.5, mat[3], vector.Zero);
		if (m_DetonationFlash)
			GetOwner().AddChild(m_DetonationFlash, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
		GetGame().GetCallqueue().CallLater(ClearDetonationFlash, 900, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearDetonationFlash()
	{
		if (m_DetonationFlash)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_DetonationFlash);
			m_DetonationFlash = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	// Sliding armored blast door transforms
	//------------------------------------------------------------------------------------------------
	protected void CacheDoors()
	{
		if (m_bSlotsCached)
			return;

		SlotManagerComponent slotMgr = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));
		if (!slotMgr)
			return;

		EntitySlotInfo sCL = slotMgr.GetSlotByName("BlastDoor_CenterL");
		EntitySlotInfo sCR = slotMgr.GetSlotByName("BlastDoor_CenterR");
		EntitySlotInfo sE = slotMgr.GetSlotByName("BlastDoor_East");
		EntitySlotInfo sW = slotMgr.GetSlotByName("BlastDoor_West");
		if (sCL) m_DoorCenterL = sCL.GetAttachedEntity();
		if (sCR) m_DoorCenterR = sCR.GetAttachedEntity();
		if (sE) m_DoorEast = sE.GetAttachedEntity();
		if (sW) m_DoorWest = sW.GetAttachedEntity();

		if (m_DoorCenterL || m_DoorCenterR || m_DoorEast || m_DoorWest)
			m_bSlotsCached = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void PlaceDoorLocal(IEntity doorEnt, vector localPos, float yawDeg)
	{
		if (!doorEnt || !GetOwner())
			return;

		vector localMat[4];
		Math3D.AnglesToMatrix(Vector(yawDeg, 0.0, 0.0), localMat);
		localMat[3] = localPos;

		vector ownerMat[4];
		vector worldMat[4];
		GetOwner().GetWorldTransform(ownerMat);
		Math3D.MatrixMultiply4(ownerMat, localMat, worldMat);
		doorEnt.SetWorldTransform(worldMat);
		doorEnt.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyDoorPositions()
	{
		float t = m_fDoorProgress;
		// Smooth ease-in-out
		float eased = t * t * (3.0 - 2.0 * t);

		// Center Blast Passage (X=-3.4..+3.4, Y=0..3.3, Z=8.68): horizontal double-leaf sliding doors
		if (m_DoorCenterL)
			PlaceDoorLocal(m_DoorCenterL, Vector(Math.Lerp(-5.12, -1.72, eased), 0.0, 8.68), 0.0);
		if (m_DoorCenterR)
			PlaceDoorLocal(m_DoorCenterR, Vector(Math.Lerp(5.12, 1.72, eased), 0.0, 8.68), 0.0);

		// East Corridor (X=10.2..14.5, Y=0..3.3, Z=8.68): overhead drop bulkhead
		if (m_DoorEast)
			PlaceDoorLocal(m_DoorEast, Vector(12.35, Math.Lerp(3.26, 0.0, eased), 8.68), 0.0);

		// West Corridor arch (X=-9.90, Y=0..2.8, Z=11.2..14.4): overhead drop bulkhead rotated 90 deg
		if (m_DoorWest)
			PlaceDoorLocal(m_DoorWest, Vector(-9.90, Math.Lerp(2.76, 0.0, eased), 12.80), 90.0);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		CacheDoors();
		float target = 0.0;
		if (m_bBlastDoorsSealed)
			target = 1.0;

		if (!m_bDoorsInitialized)
		{
			m_fDoorProgress = target;
			ApplyDoorPositions();
			m_bDoorsInitialized = true;
			return;
		}

		if (Math.AbsFloat(m_fDoorProgress - target) < 0.001)
			return;

		float step = timeSlice * DOOR_TRAVEL_SPEED;
		if (m_fDoorProgress < target)
			m_fDoorProgress = Math.Min(target, m_fDoorProgress + step);
		else
			m_fDoorProgress = Math.Max(target, m_fDoorProgress - step);

		ApplyDoorPositions();
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT | EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (s_aAllFacilities.Find(this) == -1)
			s_aAllFacilities.Insert(this);

		if (m_sSecurityStatus.IsEmpty())
			m_sSecurityStatus = "NORMAL";

		CacheDoors();
		ApplyDoorPositions();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aAllFacilities.RemoveItem(this);
		GetGame().GetCallqueue().Remove(ServerTickSelfDestruct);
		GetGame().GetCallqueue().Remove(ServerResetUnpairedKeys);
		GetGame().GetCallqueue().Remove(ClearDetonationFlash);
		ClearDetonationFlash();
		super.OnDelete(owner);
	}
}
