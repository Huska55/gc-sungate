[ComponentEditorProps(category: "GameScripted/Sungate", description: "3D interactable Ring Dialer (DHD) or SGC Dialing Computer linked to a nearby or named Sungate.")]
class GC_SG_DHDComponentClass : ScriptComponentClass
{
}

//! Controls 3D physical keys, dome button illumination, dialing buffer replication, and the non-blocking on-screen address hint HUD.
class GC_SG_DHDComponent : ScriptComponent
{
	[Attribute("", UIWidgets.EditBox, "Optional target Sungate name (entity name or GateName). Leave blank to auto-link nearest gate.")]
	protected string m_sLinkedGateName;

	[Attribute("35", UIWidgets.Slider, "Maximum auto-link distance (metres) when LinkedGateName is empty.", "5 150 1")]
	protected float m_fAutoLinkRadius;

	[Attribute("0", UIWidgets.CheckBox, "True for SGC Dialing Computers (full CW/CCW spin); false for off-world Ring Dialers (direct lock).")]
	protected bool m_bIsComputerConsole;

	[Attribute("0.32", UIWidgets.Slider, "Visual scale applied to attached 3D Key_0..5 button meshes.", "0.1 1.0 0.02")]
	protected float m_fKeyVisualScale;

	[Attribute("1.0", UIWidgets.Slider, "Visual scale applied to attached 3D Dome button mesh.", "0.1 1.5 0.05")]
	protected float m_fDomeVisualScale;

	[RplProp(onRplName: "OnDialerStateChanged")]
	protected int m_iTargetDestIndex;

	[RplProp(onRplName: "OnDialerStateChanged")]
	protected string m_sEnteredSequence;

	[RplProp(onRplName: "OnDialerStateChanged")]
	protected string m_sDialerFeedback;

	protected GC_SG_SungateComponent m_LinkedGate;
	protected ParametricMaterialInstanceComponent m_DomeMaterial;
	protected IEntity m_DomeEntity;
	protected ParametricMaterialInstanceComponent m_IrisIndicatorMaterial;
	protected IEntity m_IrisIndicatorEntity;
	protected ref array<IEntity> m_aKeyEntities = {};
	protected ref array<ParametricMaterialInstanceComponent> m_aKeyMaterials = {};
	protected bool m_bSlotsCached;
	protected bool m_bDefaultTargetPicked;
	protected float m_fHudRefreshTimer;

	protected static ref array<GC_SG_DHDComponent> s_aAllDHDs = {};
	protected static GC_SG_DHDComponent s_ActiveHintDHD;
	protected static float s_fHintExpireTime;
	protected static Widget s_wHintHUD;
	protected static TextWidget s_wHintHeader;
	protected static TextWidget s_wHintTarget;
	protected static TextWidget s_wHintAddress;
	protected static TextWidget s_wHintNext;
	protected static TextWidget s_wHintBuffer;
	protected static TextWidget s_wHintStatus;
	protected static TextWidget s_wHintSecurity;

	// Maps sequence symbol index (0..5) to physical 3D key slot index (0..5) so players read the hint & press around the console.
	protected static const int KEY_LAYOUT_ORDER[6] = { 2, 5, 0, 4, 1, 3 };
	protected static const int DOME_GLOW_ACTIVE = 3;
	protected static const int DOME_GLOW_READY = 2;
	protected static const int DOME_GLOW_ARMING = 1;
	protected static const int DOME_GLOW_IDLE = 0;
	protected static const float HINT_PROXIMITY_SHOW_DIST = 3.5;
	protected static const float HINT_PROXIMITY_HIDE_DIST = 3.9;
	protected static const ResourceName HINT_HUD_LAYOUT = "{6E53473100000303}UI/layouts/Sungate/GC_SG_DialHintHUD.layout";

	//------------------------------------------------------------------------------------------------
	static GC_SG_DHDComponent FindDHDForGate(string gateName)
	{
		if (gateName.IsEmpty())
			return null;

		foreach (GC_SG_DHDComponent dhd : s_aAllDHDs)
		{
			if (!dhd || !dhd.GetOwner())
				continue;

			if (dhd.m_sLinkedGateName == gateName)
				return dhd;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	static GC_SG_DHDComponent FindDHDByRplId(RplId rplId)
	{
		if (!rplId.IsValid())
			return null;

		RplComponent rplComp = RplComponent.Cast(Replication.FindItem(rplId));
		if (!rplComp)
			return null;

		IEntity entity = rplComp.GetEntity();
		if (!entity)
			return null;

		return GC_SG_DHDComponent.Cast(entity.FindComponent(GC_SG_DHDComponent));
	}

	//------------------------------------------------------------------------------------------------
	RplId GetDHDRplId()
	{
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();

		return rpl.Id();
	}

	//------------------------------------------------------------------------------------------------
	bool IsComputerConsole()
	{
		return m_bIsComputerConsole;
	}

	//------------------------------------------------------------------------------------------------
	GC_SG_SungateComponent GetLinkedGate()
	{
		if (m_LinkedGate && m_LinkedGate.GetOwner())
			return m_LinkedGate;

		if (!m_sLinkedGateName.IsEmpty())
			m_LinkedGate = GC_SG_GateNetworkManager.FindGateByName(m_sLinkedGateName);

		if (!m_LinkedGate)
			m_LinkedGate = GC_SG_GateNetworkManager.FindNearestGate(GetOwner().GetOrigin(), m_fAutoLinkRadius);

		return m_LinkedGate;
	}

	//------------------------------------------------------------------------------------------------
	void GetAvailableDestinations(notnull out array<string> outNames, notnull out array<string> outAddresses)
	{
		outNames.Clear();
		outAddresses.Clear();

		GC_SG_SungateComponent gate = GetLinkedGate();
		if (!gate)
			return;

		array<GC_SG_SungateComponent> gates = {};
		GC_SG_GateNetworkManager.GetAllGates(gates, true, gate);
		foreach (GC_SG_SungateComponent other : gates)
		{
			if (!other)
				continue;

			outNames.Insert(other.GetGateName());
			outAddresses.Insert(other.GetNormalizedAddress());
		}

		array<ref GC_SG_ExternalWorldEntry> extWorlds = {};
		gate.GetDiscoverableExternalWorlds(extWorlds);
		foreach (GC_SG_ExternalWorldEntry ext : extWorlds)
		{
			if (!ext)
				continue;

			string norm = GC_SG_GlyphRegistry.NormalizeAddress(ext.m_sAddress6);
			if (norm.IsEmpty())
				continue;

			outNames.Insert(ext.m_sPlanetName);
			outAddresses.Insert(norm);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void EnsureDefaultTargetSelected()
	{
		if (m_bDefaultTargetPicked || !Replication.IsServer())
			return;

		GC_SG_SungateComponent gate = GetLinkedGate();
		if (!gate)
			return;

		array<string> names = {};
		array<string> addrs = {};
		GetAvailableDestinations(names, addrs);
		if (names.IsEmpty())
			return;

		m_bDefaultTargetPicked = true;
		int preferred = 0;
		string homeName = gate.GetGateName();
		for (int i = 0; i < names.Count(); i++)
		{
			if (homeName != "SGC Prime" && names[i] == "SGC Prime")
			{
				preferred = i;
				break;
			}
			if (homeName == "SGC Prime" && names[i].Contains("R3V-880"))
			{
				preferred = i;
				break;
			}
		}

		if (m_iTargetDestIndex != preferred)
		{
			m_iTargetDestIndex = preferred;
			Replication.BumpMe();
		}
	}

	//------------------------------------------------------------------------------------------------
	bool GetCurrentTargetInfo(out string outName, out string outAddress, out array<int> outGlyphs)
	{
		outName = "";
		outAddress = "";
		if (!outGlyphs)
			outGlyphs = {};
		else
			outGlyphs.Clear();

		array<string> names = {};
		array<string> addrs = {};
		GetAvailableDestinations(names, addrs);
		if (names.IsEmpty())
			return false;

		int idx = m_iTargetDestIndex;
		if (idx < 0 || idx >= names.Count())
			idx = 0;

		outName = names[idx];
		outAddress = addrs[idx];
		return GC_SG_GlyphRegistry.ParseAddress(outAddress, outGlyphs);
	}

	//------------------------------------------------------------------------------------------------
	string GetNextTargetName()
	{
		array<string> names = {};
		array<string> addrs = {};
		GetAvailableDestinations(names, addrs);
		if (names.Count() < 2)
			return "";

		int nextIdx = (m_iTargetDestIndex + 1) % names.Count();
		return names[nextIdx];
	}

	//------------------------------------------------------------------------------------------------
	int GetDestinationCount()
	{
		array<string> names = {};
		array<string> addrs = {};
		GetAvailableDestinations(names, addrs);
		return names.Count();
	}

	//------------------------------------------------------------------------------------------------
	void GetEnteredGlyphs(notnull out array<int> outEntered)
	{
		outEntered.Clear();
		if (m_sEnteredSequence.IsEmpty())
			return;

		array<string> parts = {};
		m_sEnteredSequence.Split("-", parts, true);
		foreach (string p : parts)
		{
			p.TrimInPlace();
			if (p.IsEmpty())
				continue;

			int v = p.ToInt();
			if (v == 0 && p != "0" && p != "00")
				continue;

			if (v >= 0 && v < GC_SG_GlyphRegistry.GLYPH_COUNT)
				outEntered.Insert(v);
		}
	}

	//------------------------------------------------------------------------------------------------
	int GetEnteredCount()
	{
		array<int> entered = {};
		GetEnteredGlyphs(entered);
		return entered.Count();
	}

	//------------------------------------------------------------------------------------------------
	bool IsGlyphEntered(int glyphIdx)
	{
		array<int> entered = {};
		GetEnteredGlyphs(entered);
		return entered.Contains(glyphIdx);
	}

	//------------------------------------------------------------------------------------------------
	int GetGlyphForKeySlot(int keySlot)
	{
		if (keySlot < 0 || keySlot >= 6)
			return -1;

		string name;
		string addr;
		array<int> targetGlyphs = {};
		if (!GetCurrentTargetInfo(name, addr, targetGlyphs) || targetGlyphs.Count() != 6)
			return -1;

		for (int seqPos = 0; seqPos < 6; seqPos++)
		{
			if (KEY_LAYOUT_ORDER[seqPos] == keySlot)
				return targetGlyphs[seqPos];
		}

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	int GetKeySlotForSequenceStep(int seqPos)
	{
		if (seqPos < 0 || seqPos >= 6)
			return -1;

		return KEY_LAYOUT_ORDER[seqPos];
	}

	//------------------------------------------------------------------------------------------------
	// Server-authoritative 3D button actions
	//------------------------------------------------------------------------------------------------
	void ServerPressKeySlot(int keySlot, int requesterPlayerId = -1)
	{
		if (!Replication.IsServer())
			return;

		GC_SG_SungateComponent gate = GetLinkedGate();
		if (!gate || gate.GetGateState() != GC_SG_EGateState.IDLE)
			return;

		int glyph = GetGlyphForKeySlot(keySlot);
		if (glyph < 0)
			return;

		array<int> entered = {};
		GetEnteredGlyphs(entered);
		if (entered.Count() >= 6 || entered.Contains(glyph))
			return;

		entered.Insert(glyph);
		m_sEnteredSequence = GC_SG_GlyphRegistry.FormatAddress(entered);
		if (entered.Count() == 6)
			m_sDialerFeedback = "SEQUENCE READY";
		else
			m_sDialerFeedback = "";

		SyncDialerState();
		Rpc(RpcDo_PlayKeyBeep);
		RpcDo_PlayKeyBeep();

		if (!m_bIsComputerConsole)
			gate.ServerSetDHDPreviewChevrons(entered.Count());
	}

	//------------------------------------------------------------------------------------------------
	void ServerEngageDial(int requesterPlayerId = -1)
	{
		if (!Replication.IsServer())
			return;

		GC_SG_SungateComponent gate = GetLinkedGate();
		if (!gate)
			return;

		GC_SG_EGateState state = gate.GetGateState();
		if (state == GC_SG_EGateState.DIALING || state == GC_SG_EGateState.OPEN_OUTGOING || state == GC_SG_EGateState.OPEN_INTERWORLD)
		{
			m_sEnteredSequence = "";
			m_sDialerFeedback = "SHUTTING DOWN";
			SyncDialerState();
			gate.ServerRequestShutdown();
			return;
		}

		if (state != GC_SG_EGateState.IDLE)
			return;

		array<int> entered = {};
		GetEnteredGlyphs(entered);
		if (entered.Count() != 6)
		{
			m_sDialerFeedback = "ENTER ALL 6 SYMBOLS FIRST";
			SyncDialerState();
			return;
		}

		string addr = GC_SG_GlyphRegistry.FormatAddress(entered);
		bool started = false;
		if (m_bIsComputerConsole)
			started = gate.ServerRequestDial(addr, requesterPlayerId);
		else
			started = gate.ServerRequestQuickDHDDial(addr, requesterPlayerId);

		m_sEnteredSequence = "";
		if (started)
		{
			m_sDialerFeedback = "DIALING...";
		}
		else
		{
			if (!m_bIsComputerConsole)
				gate.ServerSetDHDPreviewChevrons(0);
			m_sDialerFeedback = "INVALID SEQUENCE - MATCH HINT ORDER";
		}

		SyncDialerState();
	}

	//------------------------------------------------------------------------------------------------
	void ServerClearSequence()
	{
		if (!Replication.IsServer())
			return;

		m_sEnteredSequence = "";
		m_sDialerFeedback = "SEQUENCE CLEARED";
		SyncDialerState();

		GC_SG_SungateComponent gate = GetLinkedGate();
		if (gate && !m_bIsComputerConsole && gate.GetGateState() == GC_SG_EGateState.IDLE)
			gate.ServerSetDHDPreviewChevrons(0);

		Rpc(RpcDo_PlayKeyBeep);
		RpcDo_PlayKeyBeep();
	}

	//------------------------------------------------------------------------------------------------
	void ServerCycleTarget()
	{
		if (!Replication.IsServer())
			return;

		int count = GetDestinationCount();
		if (count < 2)
			return;

		m_iTargetDestIndex = (m_iTargetDestIndex + 1) % count;
		m_sEnteredSequence = "";
		m_sDialerFeedback = "";
		SyncDialerState();

		GC_SG_SungateComponent gate = GetLinkedGate();
		if (gate && !m_bIsComputerConsole && gate.GetGateState() == GC_SG_EGateState.IDLE)
			gate.ServerSetDHDPreviewChevrons(0);

		Rpc(RpcDo_PlayKeyBeep);
		RpcDo_PlayKeyBeep();
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncDialerState()
	{
		Replication.BumpMe();
		OnDialerStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnDialerStateChanged()
	{
		Update3DVisuals();
		if (s_ActiveHintDHD == this)
			RefreshHintHUD();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayKeyBeep()
	{
		GC_SG_SungateComponent gate = GetLinkedGate();
		if (gate)
			gate.PlayLocalDHDKeySound();
	}

	//------------------------------------------------------------------------------------------------
	// 3D button meshes & emissive feedback
	//------------------------------------------------------------------------------------------------
	protected void CacheSlots()
	{
		if (m_bSlotsCached)
			return;

		SlotManagerComponent slotMgr = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));
		if (!slotMgr)
			return;

		EntitySlotInfo domeSlot = slotMgr.GetSlotByName("Dome");
		if (domeSlot && domeSlot.GetAttachedEntity())
		{
			m_DomeEntity = domeSlot.GetAttachedEntity();
			m_DomeMaterial = ParametricMaterialInstanceComponent.Cast(m_DomeEntity.FindComponent(ParametricMaterialInstanceComponent));
		}

		EntitySlotInfo irisSlot = slotMgr.GetSlotByName("IrisIndicator");
		if (irisSlot && irisSlot.GetAttachedEntity())
		{
			m_IrisIndicatorEntity = irisSlot.GetAttachedEntity();
			m_IrisIndicatorMaterial = ParametricMaterialInstanceComponent.Cast(m_IrisIndicatorEntity.FindComponent(ParametricMaterialInstanceComponent));
		}

		m_aKeyEntities.Clear();
		m_aKeyMaterials.Clear();
		for (int i = 0; i < 6; i++)
		{
			EntitySlotInfo keySlot = slotMgr.GetSlotByName(string.Format("Key_%1", i));
			IEntity keyEnt;
			ParametricMaterialInstanceComponent keyMat;
			if (keySlot && keySlot.GetAttachedEntity())
			{
				keyEnt = keySlot.GetAttachedEntity();
				keyMat = ParametricMaterialInstanceComponent.Cast(keyEnt.FindComponent(ParametricMaterialInstanceComponent));
			}
			m_aKeyEntities.Insert(keyEnt);
			m_aKeyMaterials.Insert(keyMat);
		}

		m_bSlotsCached = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void Update3DVisuals()
	{
		CacheSlots();
		GC_SG_SungateComponent gate = GetLinkedGate();
		GC_SG_EGateState state = GC_SG_EGateState.IDLE;
		if (gate)
			state = gate.GetGateState();

		array<int> entered = {};
		GetEnteredGlyphs(entered);

		for (int i = 0; i < m_aKeyMaterials.Count(); i++)
		{
			ParametricMaterialInstanceComponent keyMat = m_aKeyMaterials[i];
			if (!keyMat)
				continue;

			int glyph = GetGlyphForKeySlot(i);
			if (glyph >= 0 && entered.Contains(glyph))
				keyMat.SetEmissiveMultiplier(DOME_GLOW_ACTIVE);
			else
				keyMat.SetEmissiveMultiplier(DOME_GLOW_IDLE);
		}

		if (m_DomeMaterial)
		{
			if (state != GC_SG_EGateState.IDLE)
				m_DomeMaterial.SetEmissiveMultiplier(DOME_GLOW_ACTIVE);
			else if (entered.Count() == 6)
				m_DomeMaterial.SetEmissiveMultiplier(DOME_GLOW_READY);
			else if (entered.Count() > 0)
				m_DomeMaterial.SetEmissiveMultiplier(DOME_GLOW_ARMING);
			else
				m_DomeMaterial.SetEmissiveMultiplier(DOME_GLOW_IDLE);
		}

		if (m_IrisIndicatorMaterial && gate)
		{
			if (gate.IsIrisClosed())
				m_IrisIndicatorMaterial.SetEmissiveMultiplier(DOME_GLOW_ACTIVE);
			else
				m_IrisIndicatorMaterial.SetEmissiveMultiplier(DOME_GLOW_IDLE);
		}
	}

	//------------------------------------------------------------------------------------------------
	// Non-blocking on-screen address hint HUD
	//------------------------------------------------------------------------------------------------
	void NotifyLocalPlayerInspecting()
	{
		if (System.IsConsoleApp() || !GetGame() || !GetGame().GetWorld())
			return;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		s_ActiveHintDHD = this;
		s_fHintExpireTime = nowSec + 2.2;
		EnsureHintHUDCreated();
		RefreshHintHUD();
	}

	//------------------------------------------------------------------------------------------------
	protected static void EnsureHintHUDCreated()
	{
		if (s_wHintHUD)
			return;

		WorkspaceWidget ws = GetGame().GetWorkspace();
		if (!ws)
			return;

		s_wHintHUD = ws.CreateWidgets(HINT_HUD_LAYOUT);
		if (!s_wHintHUD)
		{
			Print("[GC_SG_DHD] Failed to create GC_SG_DialHintHUD widget!", LogLevel.WARNING);
			return;
		}
		Print("[GC_SG_DHD] HintHUD created successfully");

		s_wHintHeader = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintHeader"));
		s_wHintTarget = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintTarget"));
		s_wHintAddress = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintAddress"));
		s_wHintNext = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintNext"));
		s_wHintBuffer = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintBuffer"));
		s_wHintStatus = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintStatus"));
		s_wHintSecurity = TextWidget.Cast(s_wHintHUD.FindAnyWidget("HintSecurity"));
	}

	//------------------------------------------------------------------------------------------------
	protected static void DestroyHintHUD()
	{
		if (s_wHintHUD)
		{
			s_wHintHUD.RemoveFromHierarchy();
			s_wHintHUD = null;
		}
		s_wHintHeader = null;
		s_wHintTarget = null;
		s_wHintAddress = null;
		s_wHintNext = null;
		s_wHintBuffer = null;
		s_wHintStatus = null;
		s_wHintSecurity = null;
		s_ActiveHintDHD = null;
	}

	//------------------------------------------------------------------------------------------------
	protected static void RefreshHintHUD()
	{
		if (!s_wHintHUD || !s_ActiveHintDHD || !s_ActiveHintDHD.GetOwner())
			return;

		GC_SG_DHDComponent dhd = s_ActiveHintDHD;
		GC_SG_SungateComponent gate = dhd.GetLinkedGate();
		string gateName = "OFFLINE";
		string stateLabel = "OFFLINE";
		GC_SG_EGateState state = GC_SG_EGateState.IDLE;
		if (gate)
		{
			gateName = gate.GetGateName();
			gateName.ToUpper();
			stateLabel = gate.GetStateLabel();
			state = gate.GetGateState();
		}

		if (s_wHintHeader)
		{
			string devType = "RING DIALER";
			if (dhd.m_bIsComputerConsole)
				devType = "SGC DIALING COMPUTER";
			s_wHintHeader.SetText(string.Format("%1 // %2", devType, gateName));
		}

		string targetName;
		string targetAddr;
		array<int> targetGlyphs = {};
		bool hasTarget = dhd.GetCurrentTargetInfo(targetName, targetAddr, targetGlyphs);

		if (s_wHintTarget)
		{
			if (hasTarget)
				s_wHintTarget.SetText(string.Format("TARGET: %1", targetName));
			else
				s_wHintTarget.SetText("TARGET: NO DESTINATIONS FOUND");
		}

		if (s_wHintAddress)
		{
			if (hasTarget && targetGlyphs.Count() == 6)
			{
				string formatted = "";
				for (int i = 0; i < 6; i++)
				{
					if (i > 0)
						formatted += " - ";
					int g = targetGlyphs[i];
					if (g < 10)
						formatted += string.Format("0%1", g);
					else
						formatted += g.ToString();
				}
				s_wHintAddress.SetText(string.Format("ADDRESS: %1", formatted));
			}
			else
			{
				s_wHintAddress.SetText("ADDRESS: -- -- -- -- -- --");
			}
		}

		array<int> entered = {};
		dhd.GetEnteredGlyphs(entered);

		if (s_wHintNext)
		{
			if (state != GC_SG_EGateState.IDLE)
			{
				if (state == GC_SG_EGateState.DIALING)
					s_wHintNext.SetText(string.Format("LOCKING RING... %1", stateLabel));
				else
					s_wHintNext.SetText(string.Format("ACTIVE: %1", stateLabel));
			}
			else if (entered.Count() >= 6)
			{
				if (dhd.m_bIsComputerConsole)
					s_wHintNext.SetText(">>> PRESS RED EXECUTE DIAL BUTTON <<<");
				else
					s_wHintNext.SetText(">>> PRESS GLOWING CENTER DOME <<<");
			}
			else if (hasTarget && entered.Count() < targetGlyphs.Count())
			{
				int nextGlyph = targetGlyphs[entered.Count()];
				int nextSlot = dhd.GetKeySlotForSequenceStep(entered.Count());
				s_wHintNext.SetText(string.Format("NEXT KEY: [%1]  (Key %2 | %3/6)", GC_SG_GlyphRegistry.FormatGlyphLabel(nextGlyph), nextSlot + 1, entered.Count() + 1));
			}
			else
			{
				s_wHintNext.SetText("NEXT KEY: --");
			}
		}

		if (s_wHintBuffer)
		{
			string buf = "ENTERED:";
			for (int j = 0; j < 6; j++)
			{
				if (j < entered.Count())
				{
					int eg = entered[j];
					if (eg < 10)
						buf += string.Format(" [0%1]", eg);
					else
						buf += string.Format(" [%1]", eg);
				}
				else
				{
					buf += " [--]";
				}
			}
			s_wHintBuffer.SetText(buf);
		}

		if (s_wHintStatus)
		{
			string statusText = stateLabel;
			if (!dhd.m_sDialerFeedback.IsEmpty() && state == GC_SG_EGateState.IDLE)
				statusText = dhd.m_sDialerFeedback;

			string nextDest = dhd.GetNextTargetName();
			if (!nextDest.IsEmpty() && state == GC_SG_EGateState.IDLE)
				s_wHintStatus.SetText(string.Format("%1  |  Cycle: %2", statusText, nextDest));
			else
				s_wHintStatus.SetText(string.Format("STATUS: %1", statusText));
		}

		if (s_wHintSecurity)
		{
			if (!gate || !gate.HasIris())
			{
				s_wHintSecurity.SetVisible(false);
			}
			else
			{
				s_wHintSecurity.SetVisible(true);
				string shieldPart = "SHIELD: OPEN";
				if (gate.IsIrisClosed())
					shieldPart = string.Format("SHIELD: CLOSED (IMPACTS: %1)", gate.GetIrisImpactCount());

				int tStatus = gate.GetTransponderStatus();
				string tTeam = gate.GetTransponderTeam();
				string tCode = gate.GetTransponderCode();
				string transPart = "TRANSPONDER STANDBY";
				Color secCol = Color.FromRGBA(168, 192, 214, 240);

				if (tStatus == GC_SG_ETransponderStatus.VALID)
				{
					transPart = string.Format("CODE VALID: %1 [%2]", tTeam, tCode);
					secCol = Color.FromRGBA(64, 242, 115, 255);
				}
				else if (tStatus == GC_SG_ETransponderStatus.DURESS)
				{
					transPart = string.Format("!!! DURESS: %1 [%2] !!!", tTeam, tCode);
					secCol = Color.FromRGBA(255, 56, 56, 255);
				}
				else if (tStatus == GC_SG_ETransponderStatus.INVALID)
				{
					transPart = string.Format("INVALID CODE: %1", tTeam);
					secCol = Color.FromRGBA(255, 115, 46, 255);
				}
				else if (state == GC_SG_EGateState.OPEN_INCOMING || state == GC_SG_EGateState.KAWOOSH)
				{
					transPart = "UNIDENTIFIED INCOMING!";
					secCol = Color.FromRGBA(255, 184, 38, 255);
				}

				s_wHintSecurity.SetColor(secCol);
				s_wHintSecurity.SetText(string.Format("%1  |  %2", shieldPart, transPart));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		m_fHudRefreshTimer += timeSlice;
		if (m_fHudRefreshTimer < 0.15)
			return;
		m_fHudRefreshTimer = 0.0;

		EnsureDefaultTargetSelected();
		if (System.IsConsoleApp() || !GetGame() || !GetGame().GetWorld())
			return;

		Update3DVisuals();

		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (!localPlayer)
		{
			if (s_ActiveHintDHD == this)
				DestroyHintHUD();
			return;
		}

		float dist = vector.Distance(localPlayer.GetOrigin(), owner.GetOrigin());
		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;

		if (dist <= HINT_PROXIMITY_SHOW_DIST)
		{
			if (!s_ActiveHintDHD || s_ActiveHintDHD == this || dist < vector.Distance(localPlayer.GetOrigin(), s_ActiveHintDHD.GetOwner().GetOrigin()))
			{
				s_ActiveHintDHD = this;
				s_fHintExpireTime = nowSec + 1.2;
				EnsureHintHUDCreated();
				RefreshHintHUD();
			}
		}
		else if (s_ActiveHintDHD == this)
		{
			if (dist > HINT_PROXIMITY_HIDE_DIST && nowSec > s_fHintExpireTime)
				DestroyHintHUD();
			else
				RefreshHintHUD();
		}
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
		if (s_aAllDHDs.Find(this) == -1)
			s_aAllDHDs.Insert(this);

		CacheSlots();
		EnsureDefaultTargetSelected();
		Update3DVisuals();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aAllDHDs.RemoveItem(this);
		if (s_ActiveHintDHD == this)
			DestroyHintHUD();

		super.OnDelete(owner);
	}
}
