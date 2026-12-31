//! Shared helpers for resolving the target Riftgate and 3D Ring Dialer / ROC Computer component.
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
	static GC_SG_StargateComponent ResolveGate(IEntity owner)
	{
		if (!owner)
			return null;

		GC_SG_StargateComponent gate = GC_SG_StargateComponent.Cast(owner.FindComponent(GC_SG_StargateComponent));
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

		GC_SG_StargateComponent gate = dhd.GetLinkedGate();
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

		GC_SG_StargateComponent gate = dhd.GetLinkedGate();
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

		GC_SG_StargateComponent gate = dhd.GetLinkedGate();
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
			outName = "Engage Riftgate";
			return true;
		}

		GC_SG_StargateComponent gate = dhd.GetLinkedGate();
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
				outName = "Engage Riftgate (Press Dome)";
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

		GC_SG_StargateComponent gate = dhd.GetLinkedGate();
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

		GC_SG_StargateComponent gate = dhd.GetLinkedGate();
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
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		return gate != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		return gate != null;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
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
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
		if (gate && gate.GetGateState() != GC_SG_EGateState.IDLE)
		{
			outName = "Riftgate Status / Controls";
			return true;
		}

		outName = "Dial Riftgate";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}

//! Toggles the Titanium Aperture Shield (Iris) on an ROC Riftgate.
class GC_SG_ToggleIrisUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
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
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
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
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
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
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(GetOwner());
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
		GC_SG_StargateComponent gate = GC_SG_ActionHelper.ResolveGate(pOwnerEntity);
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
