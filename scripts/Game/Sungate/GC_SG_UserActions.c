//! Shared helpers for resolving the target Sungate and 3D Ring Dialer / ROC Computer component.
class GC_SG_ActionHelper
{
	//------------------------------------------------------------------------------------------------
	static GC_SG_DHDComponent ResolveDHD(IEntity owner)
	{
		if (!owner)
			return null;

		return GC_SG_DHDComponent.Cast(owner.FindComponent(GC_SG_DHDComponent));
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_SungateComponent ResolveGate(IEntity owner)
	{
		if (!owner)
			return null;

		GC_SG_SungateComponent gate = GC_SG_SungateComponent.Cast(owner.FindComponent(GC_SG_SungateComponent));
		if (gate)
			return gate;

		GC_SG_DHDComponent dhd = ResolveDHD(owner);
		if (dhd)
			return dhd.GetLinkedGate();

		return null;
	}

	//------------------------------------------------------------------------------------------------
	static void NotifyIfLocal(IEntity user, GC_SG_DHDComponent dhd)
	{
		if (!dhd || !user)
			return;

		if (user == SCR_PlayerController.GetLocalControlledEntity())
			dhd.NotifyLocalPlayerInspecting();
	}
}

//! World-space 3D key button action on Ring Dialers (DHD) and ROC Dialing Computers.
class GC_SG_DHDKeyUserAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.Slider, "Physical 3D key slot index (0-5) mapped to the selected destination's 6 glyphs.", "0 5 1")]
	protected int m_iKeySlot;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
			return false;

		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		if (!gate || gate.GetGateState() != GC_SG_EGateState.IDLE)
			return false;

		if (dhd.GetGlyphForKeySlot(m_iKeySlot) < 0)
			return false;

		GC_SG_ActionHelper.NotifyIfLocal(user, dhd);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
			return false;

		int glyph = dhd.GetGlyphForKeySlot(m_iKeySlot);
		if (glyph < 0)
			return false;

		if (dhd.IsGlyphEntered(glyph) || dhd.GetEnteredCount() >= 6)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(pOwnerEntity);
		if (!dhd)
			return;

		dhd.NotifyLocalPlayerInspecting();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestDHDKeyPress(dhd.GetDHDRplId(), m_iKeySlot);
		else if (Replication.IsServer())
			dhd.ServerPressKeySlot(m_iKeySlot, -1);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
		{
			outName = "Press Key";
			return true;
		}

		int glyph = dhd.GetGlyphForKeySlot(m_iKeySlot);
		if (glyph < 0)
		{
			outName = "Key Offline";
			return true;
		}

		string label = GC_SG_GlyphRegistry.FormatGlyphLabel(glyph);
		if (dhd.IsGlyphEntered(glyph))
			outName = string.Format("[ENTERED] %1", label);
		else
			outName = string.Format("Press [%1]", label);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! 3D Center Dome (Ring Dialer) or Red Execute Button (ROC Console) to engage dialing or close an active wormhole.
class GC_SG_DHDEngageUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
			return false;

		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		if (!gate)
			return false;

		GC_SG_ActionHelper.NotifyIfLocal(user, dhd);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
			return false;

		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		if (!gate)
			return false;

		GC_SG_EGateState state = gate.GetGateState();
		if (state == GC_SG_EGateState.DIALING || state == GC_SG_EGateState.OPEN_OUTGOING || state == GC_SG_EGateState.OPEN_INTERWORLD)
			return true;

		return state == GC_SG_EGateState.IDLE && dhd.GetEnteredCount() == 6;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(pOwnerEntity);
		if (!dhd)
			return;

		dhd.NotifyLocalPlayerInspecting();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestDHDEngage(dhd.GetDHDRplId());
		else if (Replication.IsServer())
			dhd.ServerEngageDial(-1);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
		{
			outName = "Engage Sungate";
			return true;
		}

		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		if (!gate)
		{
			outName = "Gate Offline";
			return true;
		}

		GC_SG_EGateState state = gate.GetGateState();
		if (state == GC_SG_EGateState.DIALING)
		{
			outName = "Abort Dial Sequence";
			return true;
		}
		if (state == GC_SG_EGateState.OPEN_OUTGOING || state == GC_SG_EGateState.OPEN_INTERWORLD)
		{
			outName = "Close Wormhole";
			return true;
		}
		if (state == GC_SG_EGateState.OPEN_INCOMING)
		{
			outName = "Incoming Wormhole (Locked)";
			return true;
		}
		if (dhd.GetEnteredCount() == 6)
		{
			if (dhd.IsComputerConsole())
				outName = "Execute Dial Sequence";
			else
				outName = "Engage Sungate (Press Dome)";
			return true;
		}

		outName = string.Format("Enter 6 Symbols First (%1/6)", dhd.GetEnteredCount());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Cycles the on-screen target address hint and remaps the 6 physical keys to the next known destination.
class GC_SG_DHDCycleTargetUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
			return false;

		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		if (!gate || gate.GetGateState() != GC_SG_EGateState.IDLE)
			return false;

		if (dhd.GetDestinationCount() < 2)
			return false;

		GC_SG_ActionHelper.NotifyIfLocal(user, dhd);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(pOwnerEntity);
		if (!dhd)
			return;

		dhd.NotifyLocalPlayerInspecting();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestDHDCycleTarget(dhd.GetDHDRplId());
		else if (Replication.IsServer())
			dhd.ServerCycleTarget();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (dhd)
		{
			string nextName = dhd.GetNextTargetName();
			if (!nextName.IsEmpty())
			{
				outName = string.Format("Cycle Target -> %1", nextName);
				return true;
			}
		}

		outName = "Cycle Target Address";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Clears the currently entered 3D dial buffer sequence and resets preview chevrons.
class GC_SG_DHDClearUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(GetOwner());
		if (!dhd)
			return false;

		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		if (!gate || gate.GetGateState() != GC_SG_EGateState.IDLE)
			return false;

		if (dhd.GetEnteredCount() <= 0)
			return false;

		GC_SG_ActionHelper.NotifyIfLocal(user, dhd);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_DHDComponent dhd = GC_SG_ActionHelper.ResolveDHD(pOwnerEntity);
		if (!dhd)
			return;

		dhd.NotifyLocalPlayerInspecting();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestDHDClear(dhd.GetDHDRplId());
		else if (Replication.IsServer())
			dhd.ServerClearSequence();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Clear Entered Sequence";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Legacy menu action kept only for backward compatibility with test scripts; not wired onto world prefabs.
class GC_SG_DialUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		return gate != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		return gate != null;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
		if (!gate)
			return;

		GC_SG_DialMenu.SetActiveGate(gate);
		MenuManager menuMgr = GetGame().GetMenuManager();
		if (menuMgr)
			menuMgr.OpenMenu(ChimeraMenuPreset.GC_SG_DialMenu);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		if (gate && gate.GetGateState() != GC_SG_EGateState.IDLE)
		{
			outName = "Sungate Status / Controls";
			return true;
		}

		outName = "Dial Sungate";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Toggles the Titanium Aperture Shield (Iris) on an ROC Sungate.
class GC_SG_ToggleIrisUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		if (!gate || !gate.HasIris())
			return false;

		GC_SG_ActionHelper.NotifyIfLocal(user, GC_SG_ActionHelper.ResolveDHD(GetOwner()));
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
		if (!gate)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && !Replication.IsServer())
		{
			pc.GC_SG_RequestToggleIris(gate.GetGateRplId());
			return;
		}

		if (Replication.IsServer())
			gate.ServerToggleIris();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		if (gate && gate.IsIrisClosed())
			outName = "Open Aperture Shield";
		else
			outName = "Close Aperture Shield";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Shuts down an active outgoing wormhole or cancels an in-progress dial sequence (emergency fallback on gate ring).
class GC_SG_ShutdownUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		if (!gate)
			return false;

		GC_SG_EGateState state = gate.GetGateState();
		return state == GC_SG_EGateState.DIALING || state == GC_SG_EGateState.OPEN_OUTGOING || state == GC_SG_EGateState.OPEN_INTERWORLD;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
		if (!gate)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc && !Replication.IsServer())
		{
			pc.GC_SG_RequestShutdown(gate.GetGateRplId());
			return;
		}

		if (Replication.IsServer())
			gate.ServerRequestShutdown();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Close Wormhole";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}

//! Transmits a carried Return Transponder authorization or duress code through an active outgoing wormhole.
class GC_SG_TransmitTransponderUserAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.CheckBox, "True to transmit the silent duress code instead of the standard return code.")]
	protected bool m_bDuressMode;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		if (!gate || gate.GetGateState() != GC_SG_EGateState.OPEN_OUTGOING)
			return false;

		if (!gate.HasLinkedIrisDestination())
			return false;

		return GC_SG_TransponderItemComponent.FindOnCharacter(user) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_SungateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
		GC_SG_TransponderItemComponent trans = GC_SG_TransponderItemComponent.FindOnCharacter(pUserEntity);
		if (!gate || !trans)
			return;

		string code = trans.GetAuthorizedCode();
		if (m_bDuressMode)
			code = trans.GetDuressCode();

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
		{
			pc.GC_SG_RequestTransmitCode(gate.GetGateRplId(), code, trans.GetTeamCallsign());
			return;
		}

		if (Replication.IsServer())
		{
			GC_SG_SungateComponent dest = gate.GetLinkedTargetGate();
			if (dest)
				dest.ServerReceiveTransponder(code, trans.GetTeamCallsign(), -1);
		}
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		IEntity user = SCR_PlayerController.GetLocalControlledEntity();
		GC_SG_TransponderItemComponent trans = GC_SG_TransponderItemComponent.FindOnCharacter(user);
		string code = "4819";
		if (trans)
		{
			if (m_bDuressMode)
				code = trans.GetDuressCode();
			else
				code = trans.GetAuthorizedCode();
		}
		else if (m_bDuressMode)
		{
			code = "9110";
		}

		if (m_bDuressMode)
			outName = string.Format("Transmit DURESS Code [%1]", code);
		else
			outName = string.Format("Transmit Return Code [%1]", code);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Resolves the parent ROC FacilitySecurityComponent for Control Room Security Panel actions.
class GC_SG_SecurityActionHelper
{
	static GC_SG_FacilitySecurityComponent ResolveFacility(IEntity owner)
	{
		if (!owner)
			return null;

		GC_SG_FacilitySecurityComponent fac = GC_SG_FacilitySecurityComponent.Cast(owner.FindComponent(GC_SG_FacilitySecurityComponent));
		if (fac)
			return fac;

		GC_SG_SecurityPanelComponent panel = GC_SG_SecurityPanelComponent.Cast(owner.FindComponent(GC_SG_SecurityPanelComponent));
		if (panel)
			return panel.GetLinkedFacility();

		return GC_SG_FacilitySecurityComponent.FindNearest(owner.GetOrigin(), 40.0);
	}
}

//! Toggles sliding armored blast doors sealing the ROC Embarkation Room and corridors.
class GC_SG_ToggleBlastDoorsAction : ScriptedUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		return GC_SG_SecurityActionHelper.ResolveFacility(GetOwner()) != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(pOwnerEntity);
		if (!fac)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestToggleBlastDoors(fac.GetFacilityRplId());
		else if (Replication.IsServer())
			fac.ServerToggleBlastDoors();
	}

	override bool GetActionNameScript(out string outName)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(GetOwner());
		if (fac && fac.AreBlastDoorsSealed())
			outName = "Open Armored Blast Doors";
		else
			outName = "Seal Armored Blast Doors";
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Cycles Granite Peak Complex alert status (Normal / Standby Amber / Red Alert).
class GC_SG_CycleAlertLevelAction : ScriptedUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		return GC_SG_SecurityActionHelper.ResolveFacility(GetOwner()) != null;
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(pOwnerEntity);
		if (!fac)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestCycleAlertLevel(fac.GetFacilityRplId());
		else if (Replication.IsServer())
			fac.ServerCycleAlertLevel();
	}

	override bool GetActionNameScript(out string outName)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(GetOwner());
		if (fac)
			outName = string.Format("Cycle Alert Level (%1)", fac.GetAlertLevelLabel());
		else
			outName = "Cycle Alert Level";
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Turns one of the two Self-Destruct authorization keys (A or B).
class GC_SG_TurnDestructKeyAction : ScriptedUserAction
{
	[Attribute("0", UIWidgets.Slider, "Key index: 0 = Key A, 1 = Key B.", "0 1 1")]
	protected int m_iKeyIndex;

	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(GetOwner());
		if (!fac)
			return false;

		return !fac.IsSelfDestructArmed() && !fac.IsKeyTurned(m_iKeyIndex);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(pOwnerEntity);
		if (!fac)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestTurnDestructKey(fac.GetFacilityRplId(), m_iKeyIndex);
		else if (Replication.IsServer())
			fac.ServerTurnDestructKey(m_iKeyIndex, -1);
	}

	override bool GetActionNameScript(out string outName)
	{
		string label = "A";
		if (m_iKeyIndex == 1)
			label = "B";
		outName = string.Format("Turn Self-Destruct Key %1", label);
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Aborts an active or partially keyed Self-Destruct sequence.
class GC_SG_AbortDestructAction : ScriptedUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(GetOwner());
		if (!fac)
			return false;

		return fac.IsSelfDestructArmed() || fac.IsKeyTurned(0) || fac.IsKeyTurned(1);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(pOwnerEntity);
		if (!fac)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GC_SG_RequestAbortDestruct(fac.GetFacilityRplId());
		else if (Replication.IsServer())
			fac.ServerAbortSelfDestruct();
	}

	override bool GetActionNameScript(out string outName)
	{
		GC_SG_FacilitySecurityComponent fac = GC_SG_SecurityActionHelper.ResolveFacility(GetOwner());
		if (fac && fac.IsSelfDestructArmed())
			outName = string.Format("ABORT SELF-DESTRUCT (T-%1s)", fac.GetSelfDestructSecondsLeft());
		else
			outName = "Reset Destruct Keys";
		return true;
	}

	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}
