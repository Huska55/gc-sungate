modded class SCR_PlayerController
{
	protected Widget m_wGC_SG_TransitOverlay;
	protected ImageWidget m_wGC_SG_TunnelImage;
	protected ImageWidget m_wGC_SG_TunnelImage2;
	protected Widget m_wGC_SG_TunnelGlow;
	protected Widget m_wGC_SG_FlashOverlay;
	protected TextWidget m_wGC_SG_TransitLabel;
	protected float m_fGC_SG_TransitTimer;
	protected float m_fGC_SG_TransitDuration = 4.20;
	protected float m_fGC_SG_LastRpcTimeSec;
	protected WeaponSlotComponent m_pGC_SG_SavedWeaponSlot;
	protected bool m_bGC_SG_SavedWeaponRaised;

	protected static const float GC_SG_TRANSIT_DURATION = 4.20;
	protected static const ResourceName GC_SG_TRANSIT_LAYOUT = "{6E53473100000302}UI/layouts/Sungate/GC_SG_TransitEffect.layout";

	//------------------------------------------------------------------------------------------------
	//! Server-side anti-exploit check: living player, within reach, and simple rate limit.
	protected bool GC_SG_ValidateInteract(IEntity targetEnt, float maxDist = 7.5, float minCooldownSec = 0.12)
	{
		if (!targetEnt || !GetGame() || !GetGame().GetWorld())
			return false;

		IEntity playerEnt = GetControlledEntity();
		if (!playerEnt)
			return false;

		DamageManagerComponent dmg = DamageManagerComponent.Cast(playerEnt.FindComponent(DamageManagerComponent));
		if (dmg && dmg.GetState() == EDamageState.DESTROYED)
			return false;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (m_fGC_SG_LastRpcTimeSec > nowSec + 5.0)
			m_fGC_SG_LastRpcTimeSec = 0.0;
		if (nowSec - m_fGC_SG_LastRpcTimeSec < minCooldownSec)
			return false;

		if (vector.Distance(playerEnt.GetOrigin(), targetEnt.GetOrigin()) > maxDist)
			return false;

		m_fGC_SG_LastRpcTimeSec = nowSec;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool GC_SG_IsTransitOverlayActive()
	{
		return m_wGC_SG_TransitOverlay != null;
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestDial(RplId gateRplId, string address6)
	{
		if (!gateRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
			if (gate)
				gate.ServerRequestDial(address6, GetPlayerId());
			return;
		}

		Rpc(RpcAsk_GC_SG_Dial, gateRplId, address6);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_Dial(RplId gateRplId, string address6)
	{
		GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
		if (!gate || !GC_SG_ValidateInteract(gate.GetOwner(), 12.0, 0.25))
			return;

		gate.ServerRequestDial(address6, GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestShutdown(RplId gateRplId)
	{
		if (!gateRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
			if (gate)
				gate.ServerRequestShutdown();
			return;
		}

		Rpc(RpcAsk_GC_SG_Shutdown, gateRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_Shutdown(RplId gateRplId)
	{
		GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
		if (!gate || !GC_SG_ValidateInteract(gate.GetOwner(), 12.0, 0.25))
			return;

		gate.ServerRequestShutdown();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestTransit(RplId gateRplId)
	{
		if (!gateRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
			if (gate)
				gate.ServerHandlePlayerTransit(GetPlayerId());
			return;
		}

		Rpc(RpcAsk_GC_SG_Transit, gateRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_Transit(RplId gateRplId)
	{
		GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
		if (!gate)
			return;

		gate.ServerHandlePlayerTransit(GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestToggleIris(RplId gateRplId)
	{
		if (!gateRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
			if (gate)
				gate.ServerToggleIris();
			return;
		}

		Rpc(RpcAsk_GC_SG_ToggleIris, gateRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_ToggleIris(RplId gateRplId)
	{
		GC_SG_SungateComponent gate = GC_SG_GateNetworkManager.FindGateByRplId(gateRplId);
		if (!gate || !GC_SG_ValidateInteract(gate.GetOwner(), 22.0, 0.25))
			return;

		gate.ServerToggleIris();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestTransmitCode(RplId sourceGateRplId, string code, string teamCallsign)
	{
		if (!sourceGateRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_SungateComponent src = GC_SG_GateNetworkManager.FindGateByRplId(sourceGateRplId);
			if (src && src.GetGateState() == GC_SG_EGateState.OPEN_OUTGOING)
			{
				GC_SG_SungateComponent dest = src.GetLinkedTargetGate();
				if (dest)
					dest.ServerReceiveTransponder(code, teamCallsign, GetPlayerId());
			}
			return;
		}

		Rpc(RpcAsk_GC_SG_TransmitCode, sourceGateRplId, code, teamCallsign);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_TransmitCode(RplId sourceGateRplId, string code, string teamCallsign)
	{
		GC_SG_SungateComponent src = GC_SG_GateNetworkManager.FindGateByRplId(sourceGateRplId);
		if (!src || !GC_SG_ValidateInteract(src.GetOwner(), 18.0, 0.50))
			return;

		if (src.GetGateState() != GC_SG_EGateState.OPEN_OUTGOING)
			return;

		GC_SG_SungateComponent dest = src.GetLinkedTargetGate();
		if (dest)
			dest.ServerReceiveTransponder(code, teamCallsign, GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestToggleBlastDoors(RplId facilityRplId)
	{
		if (!facilityRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
			if (fac)
				fac.ServerToggleBlastDoors();
			return;
		}

		Rpc(RpcAsk_GC_SG_ToggleBlastDoors, facilityRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_ToggleBlastDoors(RplId facilityRplId)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
		if (!fac || !GC_SG_ValidateInteract(fac.GetOwner(), 28.0, 0.40))
			return;

		fac.ServerToggleBlastDoors();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestCycleAlertLevel(RplId facilityRplId)
	{
		if (!facilityRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
			if (fac)
				fac.ServerCycleAlertLevel();
			return;
		}

		Rpc(RpcAsk_GC_SG_CycleAlertLevel, facilityRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_CycleAlertLevel(RplId facilityRplId)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
		if (!fac || !GC_SG_ValidateInteract(fac.GetOwner(), 28.0, 0.40))
			return;

		fac.ServerCycleAlertLevel();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestTurnDestructKey(RplId facilityRplId, int keyIndex)
	{
		if (!facilityRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
			if (fac)
				fac.ServerTurnDestructKey(keyIndex, GetPlayerId());
			return;
		}

		Rpc(RpcAsk_GC_SG_TurnDestructKey, facilityRplId, keyIndex);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_TurnDestructKey(RplId facilityRplId, int keyIndex)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
		if (!fac || !GC_SG_ValidateInteract(fac.GetOwner(), 28.0, 0.40))
			return;

		fac.ServerTurnDestructKey(keyIndex, GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestAbortDestruct(RplId facilityRplId)
	{
		if (!facilityRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
			if (fac)
				fac.ServerAbortSelfDestruct();
			return;
		}

		Rpc(RpcAsk_GC_SG_AbortDestruct, facilityRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_AbortDestruct(RplId facilityRplId)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.FindByRplId(facilityRplId);
		if (!fac || !GC_SG_ValidateInteract(fac.GetOwner(), 28.0, 0.40))
			return;

		fac.ServerAbortSelfDestruct();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestDHDKeyPress(RplId dhdRplId, int keySlot)
	{
		if (!dhdRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
			if (dhd)
				dhd.ServerPressKeySlot(keySlot, GetPlayerId());
			return;
		}

		Rpc(RpcAsk_GC_SG_DHDKeyPress, dhdRplId, keySlot);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_DHDKeyPress(RplId dhdRplId, int keySlot)
	{
		GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
		if (dhd && GC_SG_ValidateInteract(dhd.GetOwner(), 6.5, 0.12))
			dhd.ServerPressKeySlot(keySlot, GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestDHDEngage(RplId dhdRplId)
	{
		if (!dhdRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
			if (dhd)
				dhd.ServerEngageDial(GetPlayerId());
			return;
		}

		Rpc(RpcAsk_GC_SG_DHDEngage, dhdRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_DHDEngage(RplId dhdRplId)
	{
		GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
		if (dhd && GC_SG_ValidateInteract(dhd.GetOwner(), 6.5, 0.25))
			dhd.ServerEngageDial(GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestDHDClear(RplId dhdRplId)
	{
		if (!dhdRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
			if (dhd)
				dhd.ServerClearSequence();
			return;
		}

		Rpc(RpcAsk_GC_SG_DHDClear, dhdRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_DHDClear(RplId dhdRplId)
	{
		GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
		if (dhd && GC_SG_ValidateInteract(dhd.GetOwner(), 6.5, 0.20))
			dhd.ServerClearSequence();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_RequestDHDCycleTarget(RplId dhdRplId)
	{
		if (!dhdRplId.IsValid())
			return;

		if (Replication.IsServer())
		{
			GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
			if (dhd)
				dhd.ServerCycleTarget();
			return;
		}

		Rpc(RpcAsk_GC_SG_DHDCycleTarget, dhdRplId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GC_SG_DHDCycleTarget(RplId dhdRplId)
	{
		GC_SG_DHDComponent dhd = GC_SG_DHDComponent.FindDHDByRplId(dhdRplId);
		if (dhd && GC_SG_ValidateInteract(dhd.GetOwner(), 6.5, 0.20))
			dhd.ServerCycleTarget();
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_ShowTransitOverlayPublic(string labelText = "WORMHOLE TRANSIT", float durationSec = 4.20)
	{
		m_fGC_SG_TransitDuration = Math.Max(1.0, durationSec);
		GC_SG_PlayTransitOverlay(labelText);
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_SendTransitOverlayToOwner(string labelText, float durationSec)
	{
		if (GetPlayerId() == SCR_PlayerController.GetLocalPlayerId())
		{
			GC_SG_ShowTransitOverlayPublic(labelText, durationSec);
			return;
		}

		Rpc(RpcDo_GC_SG_TransitOverlayOwner, labelText, durationSec);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GC_SG_TransitOverlayOwner(string labelText, float durationSec)
	{
		GC_SG_ShowTransitOverlayPublic(labelText, durationSec);
	}

	//------------------------------------------------------------------------------------------------
	void GC_SG_SendTeleportToOwner(vector exitPos, vector exitAngles, vector exitVelocity, string destGateName = "")
	{
		if (GetPlayerId() == SCR_PlayerController.GetLocalPlayerId())
		{
			GC_SG_ExecuteLocalTeleport(exitPos, exitAngles, exitVelocity, destGateName);
			return;
		}

		Rpc(RpcDo_GC_SG_TeleportOwner, exitPos, exitAngles, exitVelocity, destGateName);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_GC_SG_TeleportOwner(vector exitPos, vector exitAngles, vector exitVelocity, string destGateName)
	{
		GC_SG_ExecuteLocalTeleport(exitPos, exitAngles, exitVelocity, destGateName);
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_ExecuteLocalTeleport(vector exitPos, vector exitAngles, vector exitVelocity, string destGateName = "")
	{
		IEntity entity = GetControlledEntity();
		if (!entity)
			return;

		// Snapshot active weapon slot & raised state before teleporting so post-transit verification can restore if needed.
		m_pGC_SG_SavedWeaponSlot = null;
		m_bGC_SG_SavedWeaponRaised = false;
		BaseWeaponManagerComponent wpnMgr = BaseWeaponManagerComponent.Cast(entity.FindComponent(BaseWeaponManagerComponent));
		if (wpnMgr)
			m_pGC_SG_SavedWeaponSlot = wpnMgr.GetCurrentSlot();
		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(entity.FindComponent(CharacterControllerComponent));
		if (charCtrl)
			m_bGC_SG_SavedWeaponRaised = charCtrl.IsWeaponRaised();

		float exitYawDeg = exitAngles[0];
		while (exitYawDeg < 0.0)
			exitYawDeg += 360.0;
		while (exitYawDeg >= 360.0)
			exitYawDeg -= 360.0;

		// Preserve character's current world transform orientation (mirrors SCR_Global.TeleportPlayer & GC_BoundaryMovement)
		// to avoid desyncing upper-body/weapon attachment transforms via a freshly synthesized AnglesToMatrix.
		vector transform[4];
		entity.GetWorldTransform(transform);
		transform[3] = exitPos;

		// Zero linear and angular velocity cleanly BOTH before and after Teleport to prevent controller/camera/weapon desync.
		Physics phys = entity.GetPhysics();
		if (phys)
		{
			phys.SetVelocity(vector.Zero);
			phys.SetAngularVelocity(vector.Zero);
		}

		BaseGameEntity gameEnt = BaseGameEntity.Cast(entity);
		if (gameEnt)
			gameEnt.Teleport(transform);
		else
			entity.SetWorldTransform(transform);

		if (phys)
		{
			phys.SetVelocity(vector.Zero);
			phys.SetAngularVelocity(vector.Zero);
		}

		// Align character heading without overwriting local aiming/look-at angles or calling SetYawPitchRoll post-Teleport.
		GC_SG_ApplyExitFacing(entity, exitYawDeg);

		// Post-transit safety check to guarantee the equipped weapon stays selected, visible, and attached to the player.
		GetGame().GetCallqueue().Remove(GC_SG_VerifyPostTransitWeapon);
		GetGame().GetCallqueue().CallLater(GC_SG_VerifyPostTransitWeapon, 120, false);

		// Play full-screen multi-stage Sungate wormhole tunnel overlay effect (4.2s)
		m_fGC_SG_TransitDuration = GC_SG_TRANSIT_DURATION;
		string transitLabel = "WORMHOLE TRANSIT";
		if (!destGateName.IsEmpty())
		{
			string upperDest = destGateName;
			upperDest.ToUpper();
			transitLabel = "TRANSITING TO " + upperDest;
		}
		GC_SG_PlayTransitOverlay(transitLabel);

		GC_SG_SungateComponent.NotifyLocalTransitCompleted();
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_VerifyPostTransitWeapon()
	{
		IEntity entity = GetControlledEntity();
		if (!entity)
			return;

		BaseWeaponManagerComponent wpnMgr = BaseWeaponManagerComponent.Cast(entity.FindComponent(BaseWeaponManagerComponent));
		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(entity.FindComponent(CharacterControllerComponent));
		if (!wpnMgr || !charCtrl)
			return;

		BaseWeaponComponent cur = wpnMgr.GetCurrentWeapon();
		if (!cur && m_pGC_SG_SavedWeaponSlot && m_pGC_SG_SavedWeaponSlot.GetWeaponEntity())
		{
			charCtrl.SelectWeapon(m_pGC_SG_SavedWeaponSlot);
			cur = wpnMgr.GetCurrentWeapon();
		}

		if (cur)
		{
			IEntity wEnt = cur.GetOwner();
			if (wEnt && (wEnt.GetFlags() & EntityFlags.VISIBLE) == 0)
				wEnt.SetFlags(EntityFlags.VISIBLE, true);
		}
		else if (m_pGC_SG_SavedWeaponSlot)
		{
			IEntity savedEnt = m_pGC_SG_SavedWeaponSlot.GetWeaponEntity();
			if (savedEnt && (savedEnt.GetFlags() & EntityFlags.VISIBLE) == 0)
				savedEnt.SetFlags(EntityFlags.VISIBLE, true);
		}

		if (m_bGC_SG_SavedWeaponRaised && !charCtrl.IsWeaponRaised())
			charCtrl.SetWeaponRaised(true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_ApplyExitFacing(IEntity entity, float exitYawDeg)
	{
		if (!entity)
			return;

		float yawRad = exitYawDeg * Math.DEG2RAD;
		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(entity.FindComponent(CharacterControllerComponent));
		if (charCtrl)
			charCtrl.SetHeadingAngle(yawRad, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_PlayTransitOverlay(string labelText = "WORMHOLE TRANSIT")
	{
		if (System.IsConsoleApp())
			return;

		GC_SG_DestroyTransitOverlay();

		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;

		m_wGC_SG_TransitOverlay = ws.CreateWidgets(GC_SG_TRANSIT_LAYOUT);
		if (!m_wGC_SG_TransitOverlay)
			return;

		m_wGC_SG_TunnelImage = ImageWidget.Cast(m_wGC_SG_TransitOverlay.FindAnyWidget("TunnelImage"));
		m_wGC_SG_TunnelImage2 = ImageWidget.Cast(m_wGC_SG_TransitOverlay.FindAnyWidget("TunnelImage2"));
		m_wGC_SG_TunnelGlow = m_wGC_SG_TransitOverlay.FindAnyWidget("TunnelGlow");
		m_wGC_SG_FlashOverlay = m_wGC_SG_TransitOverlay.FindAnyWidget("FlashOverlay");
		m_wGC_SG_TransitLabel = TextWidget.Cast(m_wGC_SG_TransitOverlay.FindAnyWidget("TransitLabel"));
		if (m_wGC_SG_TransitLabel)
			m_wGC_SG_TransitLabel.SetText(labelText);

		m_fGC_SG_TransitTimer = 0.0;
		GC_SG_UpdateTransitOverlayVisuals(0.0);
		GetGame().GetCallqueue().CallLater(GC_SG_TickTransitOverlay, 25, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_TickTransitOverlay()
	{
		m_fGC_SG_TransitTimer += 0.025;
		float dur = Math.Max(0.5, m_fGC_SG_TransitDuration);
		if (!m_wGC_SG_TransitOverlay || m_fGC_SG_TransitTimer >= dur)
		{
			GC_SG_DestroyTransitOverlay();
			return;
		}

		GC_SG_UpdateTransitOverlayVisuals(m_fGC_SG_TransitTimer / dur);
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_UpdateTransitOverlayVisuals(float t)
	{
		t = Math.Clamp(t, 0.0, 1.0);
		float flashAlpha = 0.0;
		float tunnelAlpha = 1.0;
		float glowAlpha = 0.24;
		float labelAlpha = 0.0;

		if (t < 0.14)
		{
			// Stage 1: Event Horizon immersion flash into deep sapphire vortex
			float p = Math.Clamp(t / 0.14, 0.0, 1.0);
			tunnelAlpha = 1.0;
			flashAlpha = 0.86 * Math.Pow(Math.Clamp(1.0 - p, 0.0001, 1.0), 1.55);
			glowAlpha = 0.28 - 0.10 * p;
			labelAlpha = Math.Clamp(0.45 + p * 0.55, 0.0, 1.0);
		}
		else if (t < 0.84)
		{
			// Stage 2: Exponential hyper-velocity wormhole cruise
			float p = Math.Clamp((t - 0.14) / 0.70, 0.0, 1.0);
			tunnelAlpha = 1.0;
			flashAlpha = 0.05 + 0.05 * Math.Sin(p * Math.PI * 5.0);
			glowAlpha = 0.16 + 0.12 * Math.Sin(p * Math.PI * 4.0);
			labelAlpha = 0.98;
		}
		else
		{
			// Stage 3: Reintegration & crisp cyan-white emergence flare
			float p = Math.Clamp((t - 0.84) / 0.16, 0.0, 1.0);
			tunnelAlpha = 1.0 - p;
			flashAlpha = Math.Sin(p * Math.PI) * 0.86;
			glowAlpha = 0.30 * (1.0 - p);
			labelAlpha = 0.98 * (1.0 - p);
		}

		if (m_wGC_SG_TransitOverlay)
			m_wGC_SG_TransitOverlay.SetOpacity(Math.Clamp(tunnelAlpha + flashAlpha * 0.65, 0.0, 1.0));

		// Smooth exponential hyper-zoom curve (min >= 3100px so rotated quad NEVER crops 2560x1440 corners!)
		float zoomBase = Math.Clamp(t, 0.0001, 1.0);
		float expZoom = Math.Pow(zoomBase, 1.65);

		if (m_wGC_SG_TunnelImage)
		{
			m_wGC_SG_TunnelImage.SetOpacity(tunnelAlpha);
			m_wGC_SG_TunnelImage.SetRotation(t * 360.0 + expZoom * 110.0);
			float size = 3100.0 + 1700.0 * (0.35 * t + 0.65 * expZoom);
			FrameSlot.SetSize(m_wGC_SG_TunnelImage, size, size);
		}

		if (m_wGC_SG_TunnelImage2)
		{
			m_wGC_SG_TunnelImage2.SetOpacity(tunnelAlpha * 0.86);
			m_wGC_SG_TunnelImage2.SetRotation(-t * 560.0 - expZoom * 180.0);
			float size2 = 3300.0 + 2100.0 * (0.28 * t + 0.72 * expZoom);
			FrameSlot.SetSize(m_wGC_SG_TunnelImage2, size2, size2);
		}

		if (m_wGC_SG_TunnelGlow)
			m_wGC_SG_TunnelGlow.SetOpacity(glowAlpha);

		if (m_wGC_SG_FlashOverlay)
			m_wGC_SG_FlashOverlay.SetOpacity(flashAlpha);

		if (m_wGC_SG_TransitLabel)
			m_wGC_SG_TransitLabel.SetOpacity(labelAlpha);
	}

	//------------------------------------------------------------------------------------------------
	void ~SCR_PlayerController()
	{
		GC_SG_DestroyTransitOverlay();
	}

	//------------------------------------------------------------------------------------------------
	protected void GC_SG_DestroyTransitOverlay()
	{
		if (GetGame())
			GetGame().GetCallqueue().Remove(GC_SG_TickTransitOverlay);
		if (m_wGC_SG_TransitOverlay)
		{
			m_wGC_SG_TransitOverlay.RemoveFromHierarchy();
			m_wGC_SG_TransitOverlay = null;
		}
		m_wGC_SG_TunnelImage = null;
		m_wGC_SG_TunnelImage2 = null;
		m_wGC_SG_TunnelGlow = null;
		m_wGC_SG_FlashOverlay = null;
		m_wGC_SG_TransitLabel = null;
	}
}
