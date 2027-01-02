enum GC_SG_EGateState
{
	IDLE = 0,
	DIALING = 1,
	KAWOOSH = 2,
	OPEN_OUTGOING = 3,
	OPEN_INCOMING = 4,
	CLOSING = 5,
	OPEN_INTERWORLD = 6
}

enum GC_SG_ETransponderStatus
{
	NONE = 0,
	VALID = 1,
	INVALID = 2,
	DURESS = 3
}

//! Configured external-map destination (triggers whole-server scenario transition when dialed).
[BaseContainerProps()]
class GC_SG_ExternalWorldEntry
{
	[Attribute("R8V-404 (Off-World)", UIWidgets.EditBox, "Display name for this off-world map destination.")]
	string m_sPlanetName;

	[Attribute("04-09-17-22-30-35", UIWidgets.EditBox, "Unique 6-symbol dash-separated gate address (glyph indices 00-38).")]
	string m_sAddress6;

	[Attribute("", UIWidgets.ResourceNamePicker, "Target MissionHeader (.conf) to load on scenario transition.", "conf")]
	ResourceName m_sTargetMissionHeader;

	[Attribute("", UIWidgets.EditBox, "Optional comma-separated addon GUID list for RequestScenarioChangeTransition.")]
	string m_sAddonList;

	[Attribute("1", UIWidgets.CheckBox, "List this off-world map destination inside Known Gates.")]
	bool m_bDiscoverable;
}

[ComponentEditorProps(category: "GameScripted/Sungate", description: "Sungate controller handling dialing, chevrons, eruption vortex, iris shield, audio, transit, and interworld scenario jumps.")]
class GC_SG_SungateComponentClass : ScriptComponentClass
{
}

//! Main Sungate component handling address network state, dialing sequence, visuals, SFX, and transit.
class GC_SG_SungateComponent : ScriptComponent
{
	[Attribute("Gate Alpha", UIWidgets.EditBox, "Display name shown in the dialing directory.")]
	protected string m_sGateName;

	[Attribute("01-05-12-19-27-34", UIWidgets.EditBox, "Unique 6-symbol dash-separated gate address (glyph indices 00-38).")]
	protected string m_sGateAddress;

	[Attribute("0", UIWidgets.Slider, "Point of origin glyph index (0-38) appended as the 7th symbol.", "0 38 1")]
	protected int m_iPointOfOrigin;

	[Attribute("1", UIWidgets.CheckBox, "Show this gate in the Known Gates directory of other gates.")]
	protected bool m_bDiscoverableInDirectory;

	[Attribute("1.1", UIWidgets.Slider, "Seconds per chevron lock step during dialing.", "0.2 4.0 0.1")]
	protected float m_fChevronDialDuration;

	[Attribute("2280", UIWidgets.Slider, "Maximum open wormhole duration in seconds (38 minutes canonical).", "30 2280 10")]
	protected float m_fMaxOpenDuration;

	[Attribute("1", UIWidgets.CheckBox, "Kill entities caught directly inside the unstable eruption vortex.")]
	protected bool m_bLethalKawoosh;

	[Attribute("1", UIWidgets.CheckBox, "Allow vehicles carrying players to transit the wormhole.")]
	protected bool m_bAllowVehicles;

	[Attribute("1", UIWidgets.CheckBox, "Allow small crates and non-static supply objects to transit the wormhole.")]
	protected bool m_bAllowObjects;

	[Attribute("0", UIWidgets.CheckBox, "Enable an animated Titanium Aperture Shield (Iris) on this Sungate.")]
	protected bool m_bHasIris;

	[Attribute("0", UIWidgets.CheckBox, "Eliminate incoming entities that strike the closed Iris (false = block and repel safely).")]
	protected bool m_bLethalIris;

	[Attribute("4819", UIWidgets.EditBox, "Valid 4-digit Return Transponder code accepted through this gate's Aperture Shield.")]
	protected string m_sAuthorizedTransponderCode;

	[Attribute("9110", UIWidgets.EditBox, "Silent duress code indicating a hostile or compromised incoming team.")]
	protected string m_sDuressTransponderCode;

	[Attribute("0", UIWidgets.CheckBox, "Treat this gate as the default arrival gate after an interworld scenario jump.")]
	protected bool m_bIsDefaultArrivalGate;

	[Attribute("12", UIWidgets.Slider, "Seconds to wait after the first player enters an interworld wormhole before triggering map jump.", "2 60 1")]
	protected float m_fInterworldEmbarkDelay;

	[Attribute("", UIWidgets.Object, "External map destinations accessible by dialing their 6-glyph address.")]
	protected ref array<ref GC_SG_ExternalWorldEntry> m_aExternalWorlds;

	[Attribute("2.25", UIWidgets.Slider, "Playable aperture radius in metres.", "1.2 2.4 0.05")]
	protected float m_fApertureRadius;

	[Attribute("2.4", UIWidgets.Slider, "Forward exit offset (metres) in front of the destination gate.", "1.0 4.0 0.1")]
	protected float m_fExitForwardOffset;

	[Attribute("0.15", UIWidgets.Slider, "Height offset (metres) above destination gate origin on exit.", "0.0 1.5 0.05")]
	protected float m_fExitHeightOffset;

	[Attribute("{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp", UIWidgets.ResourceNamePicker, "Sungate audio project.", "acp")]
	protected ResourceName m_sSoundProject;

	[Attribute("{17B0A4FD3711AACF}Particles/Blasts/Blast_medium_water.ptc", UIWidgets.ResourceNamePicker, "Particle burst on vortex eruption and transit.", "ptc")]
	protected ResourceName m_sSplashParticle;

	// Replicated state
	[RplProp(onRplName: "OnGateStateChanged")]
	protected int m_eState;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected int m_iLockedChevrons;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected int m_iPreviewChevrons;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected float m_fTargetRingAngle;

	[RplProp(onRplName: "OnSpinStepChanged")]
	protected float m_fSpinStartAngle;

	[RplProp(onRplName: "OnSpinStepChanged")]
	protected float m_fSpinDeltaDeg;

	[RplProp(onRplName: "OnSpinStepChanged")]
	protected float m_fSpinDuration;

	[RplProp(onRplName: "OnSpinStepChanged")]
	protected int m_iSpinSeqId;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected RplId m_iTargetGateRplId = RplId.Invalid();

	[RplProp(onRplName: "OnGateStateChanged")]
	protected string m_sActiveTargetName;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected string m_sLastStatusMessage;

	[RplProp()]
	protected int m_iTotalTransitCount;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected bool m_bIrisClosed;

	[RplProp()]
	protected int m_iIrisImpactCount;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected int m_eTransponderStatus;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected string m_sTransponderTeam;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected string m_sTransponderCode;

	[RplProp(onRplName: "OnGateStateChanged")]
	protected int m_iTransponderSeqId;

	// Mission-maker ScriptInvokers
	protected ref ScriptInvoker m_OnGateOpened;
	protected ref ScriptInvoker m_OnGateClosed;
	protected ref ScriptInvoker m_OnPlayerTransited;
	protected ref ScriptInvoker m_OnIrisImpact;

	// Cached slot child entities & materials
	protected IEntity m_GlyphRing;
	protected IEntity m_EventHorizon;
	protected IEntity m_EventHorizon2;
	protected IEntity m_KawooshVortex;
	protected IEntity m_KawooshCore;
	protected IEntity m_IrisEntity;
	protected float m_fIrisCloseProgress;
	protected bool m_bPrevIrisClosed;
	protected int m_iExitStaggerIdx;
	protected float m_fLastExitTimeSec;
	protected bool m_bPendingInterworld;
	protected ref GC_SG_ExternalWorldEntry m_ActiveExternalWorld;
	protected ref array<int> m_aEmbarkedPlayers = {};
	protected bool m_bInterworldJumpScheduled;
	protected string m_sLastInterworldDryRunLog;
	protected ParametricMaterialInstanceComponent m_EventHorizonMat;
	protected ParametricMaterialInstanceComponent m_EventHorizon2Mat;
	protected ParametricMaterialInstanceComponent m_KawooshMat;
	protected ParametricMaterialInstanceComponent m_KawooshCoreMat;
	protected ref array<IEntity> m_aChevronEntities = {};
	protected ref array<ParametricMaterialInstanceComponent> m_aChevronMats = {};
	protected bool m_bSlotsCached;

	// Visual/audio runtime state
	protected LightEntity m_GateLight;
	protected LightEntity m_GateLightBack;
	protected LightEntity m_ChevronFlashLight;
	protected LightEntity m_ChevronFlashLight2;
	protected LightEntity m_IrisSparkLight;
	protected bool m_bLightIsKawoosh;
	protected float m_fCurrentRingAngle;
	protected float m_fServerRingAngle;
	protected float m_fLocalSpinElapsed;
	protected int m_iLastAppliedSpinSeqId;
	protected bool m_bRingSpinActive;
	protected float m_fTopChevronClampTimer;
	protected float m_fRingSpeedDegPerSec = 52.0;
	protected float m_fKawooshTimer;
	protected float m_fClosingTimer;
	protected float m_fHorizonPulseTime;
	protected float m_fServerScanTimer;
	protected ref array<float> m_aChevronFlashTimers = {};
	protected AudioHandle m_hSpinSound = AudioHandle.Invalid;
	protected AudioHandle m_hLoopSound = AudioHandle.Invalid;
	protected bool m_bSpinPlaying;
	protected bool m_bLoopPlaying;
	protected bool m_bRingWasMoving;

	// Server dialing state
	protected GC_SG_SungateComponent m_LinkedTargetGate;
	protected ref array<int> m_aDialSequence = {};
	protected int m_iDialStep;
	protected string m_sPendingTargetAddr;
	protected ref map<int, float> m_mPlayerCooldowns = new map<int, float>();
	protected ref map<IEntity, float> m_mEntityCooldowns = new map<IEntity, float>();
	protected ref map<IEntity, vector> m_mPrevEntityLocalPos = new map<IEntity, vector>();

	// Local player crossing state
	protected bool m_bHasPrevLocalPos;
	protected vector m_vPrevLocalPos;
	protected static float s_fLocalTransitCooldownUntil;

	// Physical chevron lock order: chevrons 1, 2, 3, 6, 7, 8, then top 0 locks 7th!
	protected static const int CHEVRON_LOCK_ORDER[7] = { 1, 2, 3, 6, 7, 8, 0 };
	protected static const float GATE_CENTER_Y = 2.58;
	protected static const float CHEVRON_SLOT_RADIUS = 2.74;
	protected static const float KAWOOSH_DURATION = 2.2;
	protected static const float CLOSING_DURATION = 1.0;
	protected static const float TRANSIT_COOLDOWN_SEC = 1.5;
	protected static const float TOP_CHEVRON_CLAMP_DURATION = 0.65;
	protected static const float CHEVRON_HANDOFF_DELAY_MS = 720.0;
	protected static const float FINAL_LOCK_DELAY_MS = 480.0;

	//------------------------------------------------------------------------------------------------
	string GetGateName()
	{
		return m_sGateName;
	}

	//------------------------------------------------------------------------------------------------
	string GetGateAddress()
	{
		return m_sGateAddress;
	}

	//------------------------------------------------------------------------------------------------
	string GetNormalizedAddress()
	{
		string norm = GC_SG_GlyphRegistry.NormalizeAddress(m_sGateAddress);
		if (norm.IsEmpty())
			return m_sGateAddress;

		return norm;
	}

	//------------------------------------------------------------------------------------------------
	int GetPointOfOrigin()
	{
		return m_iPointOfOrigin;
	}

	//------------------------------------------------------------------------------------------------
	bool IsDiscoverable()
	{
		return m_bDiscoverableInDirectory;
	}

	//------------------------------------------------------------------------------------------------
	GC_SG_EGateState GetGateState()
	{
		return m_eState;
	}

	//------------------------------------------------------------------------------------------------
	int GetGateStateInt()
	{
		return m_eState;
	}

	//------------------------------------------------------------------------------------------------
	int GetLockedChevrons()
	{
		return m_iLockedChevrons;
	}

	//------------------------------------------------------------------------------------------------
	int GetPreviewChevrons()
	{
		return m_iPreviewChevrons;
	}

	//------------------------------------------------------------------------------------------------
	float GetCurrentRingAngle()
	{
		return m_fCurrentRingAngle;
	}

	//------------------------------------------------------------------------------------------------
	float GetLastSpinDeltaDeg()
	{
		return m_fSpinDeltaDeg;
	}

	//------------------------------------------------------------------------------------------------
	float GetLastSpinDuration()
	{
		return m_fSpinDuration;
	}

	//------------------------------------------------------------------------------------------------
	protected float NormalizeAngleDeg(float angleDeg)
	{
		while (angleDeg < 0.0)
			angleDeg += 360.0;
		while (angleDeg >= 360.0)
			angleDeg -= 360.0;
		return angleDeg;
	}

	//------------------------------------------------------------------------------------------------
	//! Computes alternating CW (-1) / CCW (+1) spin delta matching authentic Sungate inner ring choreography.
	protected float ComputeAlternatingSpinDelta(float fromAngle, float targetAngle, int dialStep)
	{
		// Even steps (0,2,4,6) spin clockwise (-); odd steps (1,3,5) spin counter-clockwise (+).
		float dir = -1.0;
		if ((dialStep % 2) == 1)
			dir = 1.0;

		float delta = targetAngle - fromAngle;
		if (dir > 0.0)
		{
			while (delta <= 0.0)
				delta += 360.0;
			if (delta < 55.0)
				delta += 360.0;
		}
		else
		{
			while (delta >= 0.0)
				delta -= 360.0;
			if (delta > -55.0)
				delta -= 360.0;
		}

		return delta;
	}

	//------------------------------------------------------------------------------------------------
	//! Lights chevrons 1..6 live as players press keys on an off-world 3D Ring Dialer (DHD).
	void ServerSetDHDPreviewChevrons(int count)
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.IDLE)
			return;

		int clamped = Math.Clamp(count, 0, 6);
		if (clamped == m_iPreviewChevrons)
			return;

		int prev = m_iPreviewChevrons;
		m_iPreviewChevrons = clamped;
		SyncState();

		if (clamped > prev)
		{
			int physicalChevron = CHEVRON_LOCK_ORDER[clamped - 1];
			Rpc(RpcDo_PlayChevronLock, physicalChevron, false);
			RpcDo_PlayChevronLock(physicalChevron, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Direct off-world Ring Dialer (DHD) activation: locks 7th chevron immediately without slow SGC spin.
	bool ServerRequestQuickDHDDial(string address6, int requesterPlayerId = -1)
	{
		if (!Replication.IsServer())
			return false;

		if (m_eState != GC_SG_EGateState.IDLE)
		{
			SetStatusAndNotifyFail("GATE BUSY");
			return false;
		}

		array<int> parsed = {};
		if (!GC_SG_GlyphRegistry.ParseAddress(address6, parsed))
		{
			m_iPreviewChevrons = 0;
			SetStatusAndNotifyFail("INVALID ADDRESS");
			return false;
		}

		string normalized = GC_SG_GlyphRegistry.FormatAddress(parsed);
		if (normalized == GetNormalizedAddress())
		{
			m_iPreviewChevrons = 0;
			SetStatusAndNotifyFail("CANNOT DIAL SELF");
			return false;
		}

		GC_SG_SungateComponent dest = GC_SG_GateNetworkManager.FindGateByAddress(normalized);
		GC_SG_ExternalWorldEntry extWorld = null;
		if (!dest)
		{
			extWorld = FindExternalWorldByAddress(normalized);
			if (!extWorld)
			{
				m_iPreviewChevrons = 0;
				SetStatusAndNotifyFail("NO LOCK / UNKNOWN");
				return false;
			}
		}

		if (dest && dest.GetGateState() != GC_SG_EGateState.IDLE)
		{
			m_iPreviewChevrons = 0;
			SetStatusAndNotifyFail("TARGET BUSY");
			return false;
		}

		m_sPendingTargetAddr = normalized;
		m_bPendingInterworld = (extWorld != null);
		m_ActiveExternalWorld = extWorld;
		m_aEmbarkedPlayers.Clear();
		m_bInterworldJumpScheduled = false;
		m_aDialSequence.Clear();
		foreach (int g : parsed)
			m_aDialSequence.Insert(g);
		m_aDialSequence.Insert(m_iPointOfOrigin);

		m_iDialStep = 6;
		m_iPreviewChevrons = 0;
		m_iLockedChevrons = 7;
		m_eState = GC_SG_EGateState.DIALING;
		if (extWorld)
			m_sActiveTargetName = extWorld.m_sPlanetName;
		else
			m_sActiveTargetName = dest.GetGateName();
		m_sLastStatusMessage = "CHEVRON 7 LOCKED";

		m_bRingSpinActive = false;
		m_fSpinDuration = 0.0;
		m_fSpinDeltaDeg = 0.0;
		SyncState();
		Rpc(RpcDo_PlayChevronLock, 0, true);
		RpcDo_PlayChevronLock(0, true);

		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
		GetGame().GetCallqueue().CallLater(ServerTryEstablishWormhole, 450, false);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	int GetTotalTransitCount()
	{
		return m_iTotalTransitCount;
	}

	//------------------------------------------------------------------------------------------------
	bool HasIris()
	{
		return m_bHasIris;
	}

	//------------------------------------------------------------------------------------------------
	bool IsIrisClosed()
	{
		return m_bIrisClosed;
	}

	//------------------------------------------------------------------------------------------------
	int GetIrisImpactCount()
	{
		return m_iIrisImpactCount;
	}

	//------------------------------------------------------------------------------------------------
	int GetTransponderStatus()
	{
		return m_eTransponderStatus;
	}

	//------------------------------------------------------------------------------------------------
	string GetTransponderTeam()
	{
		return m_sTransponderTeam;
	}

	//------------------------------------------------------------------------------------------------
	string GetTransponderCode()
	{
		return m_sTransponderCode;
	}

	//------------------------------------------------------------------------------------------------
	bool HasLinkedIrisDestination()
	{
		GC_SG_SungateComponent dest = ResolveTargetGate();
		return dest && dest.HasIris();
	}

	//------------------------------------------------------------------------------------------------
	GC_SG_SungateComponent GetLinkedTargetGate()
	{
		return ResolveTargetGate();
	}

	//------------------------------------------------------------------------------------------------
	void ServerReceiveTransponder(string code, string teamCallsign, int senderPlayerId = -1)
	{
		if (!Replication.IsServer())
			return;

		if (m_eState != GC_SG_EGateState.OPEN_INCOMING && m_eState != GC_SG_EGateState.KAWOOSH)
			return;

		string cleanCode = code;
		cleanCode.TrimInPlace();
		string cleanTeam = teamCallsign;
		cleanTeam.TrimInPlace();
		if (cleanTeam.IsEmpty())
			cleanTeam = "UNKNOWN";

		if (!m_sAuthorizedTransponderCode.IsEmpty() && cleanCode == m_sAuthorizedTransponderCode)
		{
			m_eTransponderStatus = GC_SG_ETransponderStatus.VALID;
			m_sLastStatusMessage = string.Format("CODE VALID: %1 [%2]", cleanTeam, cleanCode);
		}
		else if (!m_sDuressTransponderCode.IsEmpty() && cleanCode == m_sDuressTransponderCode)
		{
			m_eTransponderStatus = GC_SG_ETransponderStatus.DURESS;
			m_sLastStatusMessage = string.Format("!!! DURESS: %1 [%2] !!!", cleanTeam, cleanCode);
		}
		else
		{
			m_eTransponderStatus = GC_SG_ETransponderStatus.INVALID;
			m_sLastStatusMessage = string.Format("INVALID CODE: %1", cleanTeam);
		}

		m_sTransponderTeam = cleanTeam;
		m_sTransponderCode = cleanCode;
		m_iTransponderSeqId++;
		SyncState();
		Rpc(RpcDo_PlayTransponderAlert, m_eTransponderStatus);
		RpcDo_PlayTransponderAlert(m_eTransponderStatus);
	}

	//------------------------------------------------------------------------------------------------
	int GetEmbarkedPlayerCount()
	{
		return m_aEmbarkedPlayers.Count();
	}

	//------------------------------------------------------------------------------------------------
	string GetLastInterworldDryRunLog()
	{
		return m_sLastInterworldDryRunLog;
	}

	//------------------------------------------------------------------------------------------------
	ScriptInvoker GetOnGateOpened()
	{
		if (!m_OnGateOpened)
			m_OnGateOpened = new ScriptInvoker();
		return m_OnGateOpened;
	}

	//------------------------------------------------------------------------------------------------
	ScriptInvoker GetOnGateClosed()
	{
		if (!m_OnGateClosed)
			m_OnGateClosed = new ScriptInvoker();
		return m_OnGateClosed;
	}

	//------------------------------------------------------------------------------------------------
	ScriptInvoker GetOnPlayerTransited()
	{
		if (!m_OnPlayerTransited)
			m_OnPlayerTransited = new ScriptInvoker();
		return m_OnPlayerTransited;
	}

	//------------------------------------------------------------------------------------------------
	ScriptInvoker GetOnIrisImpact()
	{
		if (!m_OnIrisImpact)
			m_OnIrisImpact = new ScriptInvoker();
		return m_OnIrisImpact;
	}

	//------------------------------------------------------------------------------------------------
	void ServerSetDiscoverable(bool discoverable)
	{
		if (Replication.IsServer())
			m_bDiscoverableInDirectory = discoverable;
	}

	//------------------------------------------------------------------------------------------------
	bool ServerDialByAddress(string address6)
	{
		return ServerRequestDial(address6, -1);
	}

	//------------------------------------------------------------------------------------------------
	void ServerToggleIris()
	{
		ServerSetIrisClosed(!m_bIrisClosed);
	}

	//------------------------------------------------------------------------------------------------
	void ServerSetIrisClosed(bool closed)
	{
		if (!Replication.IsServer() || !m_bHasIris)
			return;

		if (m_bIrisClosed == closed)
			return;

		m_bIrisClosed = closed;
		if (closed)
			m_sLastStatusMessage = "SHIELD CLOSED";
		else
			m_sLastStatusMessage = "SHIELD OPEN";

		SyncState();
		Rpc(RpcDo_PlayIrisMove);
		RpcDo_PlayIrisMove();
	}

	//------------------------------------------------------------------------------------------------
	void GetDiscoverableExternalWorlds(notnull out array<ref GC_SG_ExternalWorldEntry> outWorlds)
	{
		outWorlds.Clear();
		if (!m_aExternalWorlds)
			return;

		foreach (GC_SG_ExternalWorldEntry entry : m_aExternalWorlds)
		{
			if (entry && entry.m_bDiscoverable)
				outWorlds.Insert(entry);
		}
	}

	//------------------------------------------------------------------------------------------------
	void RegisterExternalWorld(string planetName, string address6, ResourceName targetMissionHeader, string addonList = "", bool discoverable = true)
	{
		if (!m_aExternalWorlds)
			m_aExternalWorlds = {};

		GC_SG_ExternalWorldEntry entry = new GC_SG_ExternalWorldEntry();
		entry.m_sPlanetName = planetName;
		entry.m_sAddress6 = address6;
		entry.m_sTargetMissionHeader = targetMissionHeader;
		entry.m_sAddonList = addonList;
		entry.m_bDiscoverable = discoverable;
		m_aExternalWorlds.Insert(entry);
	}

	//------------------------------------------------------------------------------------------------
	protected GC_SG_ExternalWorldEntry FindExternalWorldByAddress(string normalizedAddr)
	{
		if (!m_aExternalWorlds)
			return null;

		foreach (GC_SG_ExternalWorldEntry entry : m_aExternalWorlds)
		{
			if (entry && GC_SG_GlyphRegistry.NormalizeAddress(entry.m_sAddress6) == normalizedAddr)
				return entry;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	string GetLastStatusMessage()
	{
		return m_sLastStatusMessage;
	}

	//------------------------------------------------------------------------------------------------
	string GetActiveTargetName()
	{
		return m_sActiveTargetName;
	}

	//------------------------------------------------------------------------------------------------
	RplId GetGateRplId()
	{
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();

		return rpl.Id();
	}

	//------------------------------------------------------------------------------------------------
	string GetStateLabel()
	{
		switch (m_eState)
		{
			case GC_SG_EGateState.IDLE:
				return "READY";
			case GC_SG_EGateState.DIALING:
				return string.Format("DIALING %1/7", m_iLockedChevrons);
			case GC_SG_EGateState.KAWOOSH:
				return "ESTABLISHING";
			case GC_SG_EGateState.OPEN_OUTGOING:
				return string.Format("OUT -> %1", m_sActiveTargetName);
			case GC_SG_EGateState.OPEN_INCOMING:
				return string.Format("IN <- %1", m_sActiveTargetName);
			case GC_SG_EGateState.CLOSING:
				return "CLOSING";
			case GC_SG_EGateState.OPEN_INTERWORLD:
				return string.Format("JUMP -> %1", m_sActiveTargetName);
		}

		return "UNKNOWN";
	}

	//------------------------------------------------------------------------------------------------
	vector GetApertureCenterWorld()
	{
		vector mat[4];
		GetOwner().GetWorldTransform(mat);
		return mat[3] + mat[1] * GATE_CENTER_Y;
	}

	//------------------------------------------------------------------------------------------------
	static void NotifyLocalTransitCompleted()
	{
		s_fLocalTransitCooldownUntil = (GetGame().GetWorld().GetWorldTime() * 0.001) + TRANSIT_COOLDOWN_SEC;
	}

	//------------------------------------------------------------------------------------------------
	// Runtime debug / Workbench test helpers
	//------------------------------------------------------------------------------------------------
	bool DebugDialAddress(string address6)
	{
		return ServerRequestDial(address6, -1);
	}

	//------------------------------------------------------------------------------------------------
	void DebugShutdown()
	{
		ServerRequestShutdown();
	}

	//------------------------------------------------------------------------------------------------
	void DebugOpenDialMenu()
	{
		GC_SG_DialMenu.SetActiveGate(this);
		MenuManager menuMgr = GetGame().GetMenuManager();
		if (menuMgr)
			menuMgr.OpenMenu(ChimeraMenuPreset.GC_SG_DialMenu);
	}

	//------------------------------------------------------------------------------------------------
	IEntity GetEventHorizonEntity()
	{
		CacheSlots();
		return m_EventHorizon;
	}

	//------------------------------------------------------------------------------------------------
	IEntity GetKawooshEntity()
	{
		CacheSlots();
		return m_KawooshVortex;
	}

	//------------------------------------------------------------------------------------------------
	protected GC_SG_SungateComponent ResolveTargetGate()
	{
		if (m_LinkedTargetGate && m_LinkedTargetGate.GetOwner())
			return m_LinkedTargetGate;

		return GC_SG_GateNetworkManager.FindGateByRplId(m_iTargetGateRplId);
	}

	//------------------------------------------------------------------------------------------------
	void DebugMovePlayerToObliqueView(float rightOffset, float forwardOffset, float heightOffset)
	{
		IEntity localEnt = SCR_PlayerController.GetLocalControlledEntity();
		if (!localEnt)
			return;

		vector gateMat[4];
		GetOwner().GetWorldTransform(gateMat);
		vector pos = gateMat[3] + gateMat[0] * rightOffset + gateMat[2] * forwardOffset + gateMat[1] * heightOffset;
		vector lookDir = GetApertureCenterWorld() - (pos + Vector(0, 1.55, 0));
		lookDir[1] = 0.0;
		float yawDeg = lookDir.ToYaw();

		vector entMat[4];
		Math3D.AnglesToMatrix(Vector(yawDeg, 0.0, 0.0), entMat);
		entMat[3] = pos;

		BaseGameEntity gameEnt = BaseGameEntity.Cast(localEnt);
		if (gameEnt)
			gameEnt.Teleport(entMat);
		else
			localEnt.SetWorldTransform(entMat);

		localEnt.SetYawPitchRoll(Vector(yawDeg, 0.0, 0.0));
		CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(localEnt.FindComponent(CharacterControllerComponent));
		if (charCtrl)
		{
			float yawRad = yawDeg * Math.DEG2RAD;
			charCtrl.SetHeadingAngle(yawRad, true);
			CharacterInputContext inputCtx = charCtrl.GetInputContext();
			if (inputCtx)
			{
				inputCtx.SetHeadingAngle(yawRad);
				inputCtx.SetAimingAngles(Vector(yawRad, 0.0, 0.0));
				inputCtx.SetLookAtAngles(Vector(yawRad, 0.0, 0.0));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void DebugStepLocalPlayerIntoGate()
	{
		IEntity localEnt = SCR_PlayerController.GetLocalControlledEntity();
		if (!localEnt)
			return;

		vector gateMat[4];
		GetOwner().GetWorldTransform(gateMat);
		vector targetPos = gateMat[3] + gateMat[1] * (Math.Max(0.15, m_fExitHeightOffset) + 0.05) + gateMat[2] * 0.05;

		vector entMat[4];
		localEnt.GetWorldTransform(entMat);
		entMat[3] = targetPos;

		BaseGameEntity gameEnt = BaseGameEntity.Cast(localEnt);
		if (gameEnt)
			gameEnt.Teleport(entMat);
		else
			localEnt.SetWorldTransform(entMat);
	}

	//------------------------------------------------------------------------------------------------
	// Server-authoritative dialing & lifecycle
	//------------------------------------------------------------------------------------------------
	bool ServerRequestDial(string address6, int requesterPlayerId = -1)
	{
		if (!Replication.IsServer())
			return false;

		if (m_eState != GC_SG_EGateState.IDLE)
		{
			SetStatusAndNotifyFail("GATE BUSY");
			return false;
		}

		array<int> parsed = {};
		if (!GC_SG_GlyphRegistry.ParseAddress(address6, parsed))
		{
			SetStatusAndNotifyFail("INVALID ADDRESS");
			return false;
		}

		string normalized = GC_SG_GlyphRegistry.FormatAddress(parsed);
		if (normalized == GetNormalizedAddress())
		{
			SetStatusAndNotifyFail("CANNOT DIAL SELF");
			return false;
		}

		GC_SG_SungateComponent dest = GC_SG_GateNetworkManager.FindGateByAddress(normalized);
		GC_SG_ExternalWorldEntry extWorld = null;
		if (!dest)
		{
			extWorld = FindExternalWorldByAddress(normalized);
			if (!extWorld)
			{
				SetStatusAndNotifyFail("NO LOCK / UNKNOWN");
				return false;
			}
		}

		if (dest && dest.GetGateState() != GC_SG_EGateState.IDLE)
		{
			SetStatusAndNotifyFail("TARGET BUSY");
			return false;
		}

		m_sPendingTargetAddr = normalized;
		m_bPendingInterworld = (extWorld != null);
		m_ActiveExternalWorld = extWorld;
		m_aEmbarkedPlayers.Clear();
		m_bInterworldJumpScheduled = false;
		m_aDialSequence.Clear();
		foreach (int g : parsed)
			m_aDialSequence.Insert(g);
		m_aDialSequence.Insert(m_iPointOfOrigin);

		m_iDialStep = 0;
		m_iPreviewChevrons = 0;
		m_iLockedChevrons = 0;
		m_eState = GC_SG_EGateState.DIALING;
		if (extWorld)
			m_sActiveTargetName = extWorld.m_sPlanetName;
		else
			m_sActiveTargetName = dest.GetGateName();
		m_sLastStatusMessage = "DIALING...";
		m_fServerRingAngle = NormalizeAngleDeg(m_fCurrentRingAngle);
		SyncState();

		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
		ServerStartNextSpinStep();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void SetStatusAndNotifyFail(string reason)
	{
		m_sLastStatusMessage = reason;
		Replication.BumpMe();
		OnGateStateChanged();
		Rpc(RpcDo_PlayDialFail);
		RpcDo_PlayDialFail();
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerStartNextSpinStep()
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.DIALING)
			return;

		if (m_iDialStep >= 7 || m_iDialStep >= m_aDialSequence.Count())
			return;

		float targetAngle = GC_SG_GlyphRegistry.GetRingAngleForGlyph(m_aDialSequence[m_iDialStep]);
		float fromAngle = NormalizeAngleDeg(m_fServerRingAngle);
		float delta = ComputeAlternatingSpinDelta(fromAngle, targetAngle, m_iDialStep);
		float arc = Math.AbsFloat(delta);
		float spinSec = Math.Clamp(0.65 + arc / 135.0, 1.05, 2.25);

		m_fSpinStartAngle = fromAngle;
		m_fSpinDeltaDeg = delta;
		m_fSpinDuration = spinSec;
		m_fTargetRingAngle = targetAngle;
		m_iSpinSeqId++;
		m_fServerRingAngle = NormalizeAngleDeg(targetAngle);
		m_sLastStatusMessage = string.Format("SPINNING -> CHEVRON %1", m_iDialStep + 1);

		SyncState();
		OnSpinStepChanged();

		int waitMs = (int)(spinSec * 1000.0) + 80;
		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().CallLater(ServerLockCurrentChevron, waitMs, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerLockCurrentChevron()
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.DIALING)
			return;

		if (m_iDialStep >= 7 || m_iDialStep >= m_aDialSequence.Count())
			return;

		bool isFinal = (m_iDialStep == 6);
		m_iLockedChevrons = m_iDialStep + 1;
		int physicalChevron = CHEVRON_LOCK_ORDER[m_iDialStep];
		if (isFinal)
			m_sLastStatusMessage = "CHEVRON 7 LOCKED";
		else
			m_sLastStatusMessage = string.Format("CHEVRON %1 ENCODED", m_iLockedChevrons);

		SyncState();
		Rpc(RpcDo_PlayChevronLock, physicalChevron, isFinal);
		RpcDo_PlayChevronLock(physicalChevron, isFinal);

		if (isFinal)
		{
			GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
			GetGame().GetCallqueue().CallLater(ServerTryEstablishWormhole, (int)FINAL_LOCK_DELAY_MS, false);
			return;
		}

		m_iDialStep++;
		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().CallLater(ServerStartNextSpinStep, (int)CHEVRON_HANDOFF_DELAY_MS, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerTryEstablishWormhole()
	{
		if (m_bPendingInterworld && m_ActiveExternalWorld)
		{
			m_LinkedTargetGate = null;
			m_iTargetGateRplId = RplId.Invalid();
			m_sActiveTargetName = m_ActiveExternalWorld.m_sPlanetName;
			m_eState = GC_SG_EGateState.KAWOOSH;
			m_sLastStatusMessage = "INTERWORLD LOCK";
			SyncState();
			Rpc(RpcDo_PlayKawoosh);
			RpcDo_PlayKawoosh();
			if (m_bLethalKawoosh)
				GetGame().GetCallqueue().CallLater(ServerExecuteKawooshSweep, 450, false);
			GetGame().GetCallqueue().CallLater(ServerFinishKawooshOutgoing, (int)(KAWOOSH_DURATION * 1000.0), false);
			return;
		}

		GC_SG_SungateComponent dest = GC_SG_GateNetworkManager.FindGateByAddress(m_sPendingTargetAddr);
		if (!dest || dest == this || dest.GetGateState() != GC_SG_EGateState.IDLE)
		{
			ServerAbortDial("TARGET LOST");
			return;
		}

		m_LinkedTargetGate = dest;
		m_iTargetGateRplId = dest.GetGateRplId();
		m_sActiveTargetName = dest.GetGateName();
		m_eState = GC_SG_EGateState.KAWOOSH;
		m_sLastStatusMessage = "WORMHOLE ESTABLISHING";
		SyncState();
		Rpc(RpcDo_PlayKawoosh);
		RpcDo_PlayKawoosh();

		dest.ServerBeginIncoming(GetGateRplId(), m_sGateName);

		// Lethal kawoosh sweep mid-surge
		if (m_bLethalKawoosh)
			GetGame().GetCallqueue().CallLater(ServerExecuteKawooshSweep, 450, false);

		GetGame().GetCallqueue().CallLater(ServerFinishKawooshOutgoing, (int)(KAWOOSH_DURATION * 1000.0), false);
	}

	//------------------------------------------------------------------------------------------------
	void ServerBeginIncoming(RplId sourceGateRplId, string sourceName)
	{
		if (!Replication.IsServer())
			return;

		m_LinkedTargetGate = GC_SG_GateNetworkManager.FindGateByRplId(sourceGateRplId);
		m_iTargetGateRplId = sourceGateRplId;
		m_sActiveTargetName = sourceName;
		m_iLockedChevrons = 7;
		m_eTransponderStatus = GC_SG_ETransponderStatus.NONE;
		m_sTransponderTeam = "";
		m_sTransponderCode = "";
		m_iIrisImpactCount = 0;
		m_eState = GC_SG_EGateState.KAWOOSH;
		if (m_bHasIris)
			m_sLastStatusMessage = "UNIDENTIFIED INCOMING - CLOSE SHIELD";
		else
			m_sLastStatusMessage = string.Format("INCOMING <- %1", sourceName);
		SyncState();
		Rpc(RpcDo_PlayKawoosh);
		RpcDo_PlayKawoosh();

		if (m_bLethalKawoosh)
			GetGame().GetCallqueue().CallLater(ServerExecuteKawooshSweep, 450, false);

		GetGame().GetCallqueue().CallLater(ServerFinishKawooshIncoming, (int)(KAWOOSH_DURATION * 1000.0), false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerFinishKawooshOutgoing()
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.KAWOOSH)
			return;

		if (m_bPendingInterworld && m_ActiveExternalWorld)
			m_eState = GC_SG_EGateState.OPEN_INTERWORLD;
		else
			m_eState = GC_SG_EGateState.OPEN_OUTGOING;

		m_sLastStatusMessage = string.Format("CONNECTED: %1", m_sActiveTargetName);
		m_mPrevEntityLocalPos.Clear();
		SyncState();

		if (m_OnGateOpened)
			m_OnGateOpened.Invoke(this, m_sActiveTargetName);

		GetGame().GetCallqueue().Remove(ServerRequestShutdown);
		GetGame().GetCallqueue().CallLater(ServerRequestShutdown, (int)(m_fMaxOpenDuration * 1000.0), false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerFinishKawooshIncoming()
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.KAWOOSH)
			return;

		m_eState = GC_SG_EGateState.OPEN_INCOMING;
		m_sLastStatusMessage = string.Format("INCOMING: %1", m_sActiveTargetName);
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerAbortDial(string reason)
	{
		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
		m_eState = GC_SG_EGateState.IDLE;
		m_iLockedChevrons = 0;
		m_iPreviewChevrons = 0;
		m_fSpinDuration = 0.0;
		m_fSpinDeltaDeg = 0.0;
		m_bRingSpinActive = false;
		m_LinkedTargetGate = null;
		m_iTargetGateRplId = RplId.Invalid();
		m_sActiveTargetName = "";
		m_sPendingTargetAddr = "";
		m_sLastStatusMessage = reason;
		SyncState();
		Rpc(RpcDo_PlayDialFail);
		RpcDo_PlayDialFail();
	}

	//------------------------------------------------------------------------------------------------
	void ServerRequestShutdown()
	{
		if (!Replication.IsServer())
			return;

		if (m_eState == GC_SG_EGateState.IDLE || m_eState == GC_SG_EGateState.CLOSING)
			return;

		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
		GetGame().GetCallqueue().Remove(ServerFinishKawooshOutgoing);
		GetGame().GetCallqueue().Remove(ServerFinishKawooshIncoming);
		GetGame().GetCallqueue().Remove(ServerExecuteKawooshSweep);
		GetGame().GetCallqueue().Remove(ServerExecuteInterworldJump);
		GetGame().GetCallqueue().Remove(ServerRequestShutdown);
		m_bInterworldJumpScheduled = false;

		GC_SG_SungateComponent linked = ResolveTargetGate();
		if (m_eState == GC_SG_EGateState.DIALING)
		{
			ServerAbortDial("DIAL CANCELLED");
			return;
		}

		ServerBeginClosing();
		if (linked && linked != this && linked.GetGateState() != GC_SG_EGateState.IDLE)
			linked.ServerBeginClosing();
	}

	//------------------------------------------------------------------------------------------------
	void ServerBeginClosing()
	{
		if (!Replication.IsServer() || m_eState == GC_SG_EGateState.IDLE || m_eState == GC_SG_EGateState.CLOSING)
			return;

		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
		GetGame().GetCallqueue().Remove(ServerFinishKawooshOutgoing);
		GetGame().GetCallqueue().Remove(ServerFinishKawooshIncoming);
		GetGame().GetCallqueue().Remove(ServerExecuteKawooshSweep);
		GetGame().GetCallqueue().Remove(ServerExecuteInterworldJump);
		GetGame().GetCallqueue().Remove(ServerRequestShutdown);
		m_bInterworldJumpScheduled = false;

		m_eState = GC_SG_EGateState.CLOSING;
		m_sLastStatusMessage = "CLOSING";
		SyncState();
		Rpc(RpcDo_PlayClose);
		RpcDo_PlayClose();

		GetGame().GetCallqueue().CallLater(ServerFinishClosing, (int)(CLOSING_DURATION * 1000.0), false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerFinishClosing()
	{
		if (!Replication.IsServer())
			return;

		m_eState = GC_SG_EGateState.IDLE;
		m_iLockedChevrons = 0;
		m_iPreviewChevrons = 0;
		m_fSpinDuration = 0.0;
		m_fSpinDeltaDeg = 0.0;
		m_bRingSpinActive = false;
		m_LinkedTargetGate = null;
		m_iTargetGateRplId = RplId.Invalid();
		m_sActiveTargetName = "";
		m_sPendingTargetAddr = "";
		m_bPendingInterworld = false;
		m_ActiveExternalWorld = null;
		m_aEmbarkedPlayers.Clear();
		m_bInterworldJumpScheduled = false;
		m_eTransponderStatus = GC_SG_ETransponderStatus.NONE;
		m_sTransponderTeam = "";
		m_sTransponderCode = "";
		m_iIrisImpactCount = 0;
		m_sLastStatusMessage = "READY";
		m_mPrevEntityLocalPos.Clear();
		SyncState();

		if (m_OnGateClosed)
			m_OnGateClosed.Invoke(this);
	}

	//------------------------------------------------------------------------------------------------
	protected void SyncState()
	{
		Replication.BumpMe();
		OnGateStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	// Kawoosh vaporize check (front +Z cylinder in gate local space)
	//------------------------------------------------------------------------------------------------
	protected void ServerExecuteKawooshSweep()
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.KAWOOSH || m_bIrisClosed)
			return;

		vector gateCenter = GetApertureCenterWorld();
		array<IEntity> victims = {};
		m_aTempHitList = victims;
		GetGame().GetWorld().QueryEntitiesBySphere(gateCenter, 6.8, CollectKawooshVictim, null, EQueryEntitiesFlags.DYNAMIC);

		foreach (IEntity ent : victims)
		{
			if (!ent || ent == GetOwner())
				continue;

			vector localPos = GetOwner().CoordToLocal(ent.GetOrigin() + Vector(0, 1.0, 0));
			float radDist = Math.Sqrt(localPos[0] * localPos[0] + (localPos[1] - GATE_CENTER_Y) * (localPos[1] - GATE_CENTER_Y));
			if (localPos[2] < 0.05 || localPos[2] > 5.4 || radDist > 2.10)
				continue;

			DamageManagerComponent dmg = DamageManagerComponent.Cast(ent.FindComponent(DamageManagerComponent));
			if (dmg && dmg.GetState() != EDamageState.DESTROYED)
			{
				dmg.SetHealthScaled(0.0);
			}
		}

		m_aTempHitList = null;
	}

	protected ref array<IEntity> m_aTempHitList;

	//------------------------------------------------------------------------------------------------
	protected bool CollectKawooshVictim(IEntity ent)
	{
		if (!ent || !m_aTempHitList)
			return true;

		// Never detach/teleport child entities (equipped weapons, vests, backpacks, optics, magazines) from characters or vehicles!
		if (ent.GetParent() != null || ent.GetRootParent() != ent)
			return true;

		if (ChimeraCharacter.Cast(ent) || Vehicle.Cast(ent))
			m_aTempHitList.Insert(ent);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Transit validation & teleportation
	//------------------------------------------------------------------------------------------------
	void ServerHandlePlayerTransit(int playerId)
	{
		if (!Replication.IsServer())
			return;

		if (m_eState == GC_SG_EGateState.OPEN_INTERWORLD)
		{
			ServerHandleInterworldEmbark(playerId);
			return;
		}

		if (m_eState != GC_SG_EGateState.OPEN_OUTGOING)
			return;

		GC_SG_SungateComponent dest = ResolveTargetGate();
		if (!dest || dest == this)
			return;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		float cooldownUntil;
		if (m_mPlayerCooldowns.Find(playerId, cooldownUntil) && nowSec < cooldownUntil)
			return;

		IEntity playerEnt = GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId);
		if (!playerEnt)
			return;

		// Skip dead player bodies so ragdolls never get teleported through active gates.
		DamageManagerComponent dmg = DamageManagerComponent.Cast(playerEnt.FindComponent(DamageManagerComponent));
		if (dmg && dmg.GetState() == EDamageState.DESTROYED)
			return;

		// Validate player is actually near this gate's aperture (anti-exploit / sanity check)
		vector gateCenter = GetApertureCenterWorld();
		if (vector.Distance(playerEnt.GetOrigin() + Vector(0, 1.0, 0), gateCenter) > 5.5)
			return;

		// Iris collision check at destination gate!
		if (dest.HasIris() && dest.IsIrisClosed())
		{
			m_mPlayerCooldowns.Set(playerId, nowSec + TRANSIT_COOLDOWN_SEC);
			dest.ServerRecordIrisImpact(playerEnt);
			return;
		}

		vector localPos = GetOwner().CoordToLocal(playerEnt.GetOrigin() + Vector(0, 1.0, 0));
		float lateralOffset = dest.ComputeStaggeredLateralOffset(Math.Clamp(localPos[0], -1.0, 1.0));

		// Compute safe exit position facing outward (+Z) from destination gate
		vector exitPos, exitAngles, exitFwd;
		dest.ComputeExitPose(lateralOffset, exitPos, exitAngles, exitFwd);

		m_mPlayerCooldowns.Set(playerId, nowSec + TRANSIT_COOLDOWN_SEC);
		dest.m_mPlayerCooldowns.Set(playerId, nowSec + TRANSIT_COOLDOWN_SEC);

		// Check if riding inside a vehicle
		IEntity vehicleEnt;
		SCR_CompartmentAccessComponent compAccess = SCR_CompartmentAccessComponent.Cast(playerEnt.FindComponent(SCR_CompartmentAccessComponent));
		if (compAccess)
			vehicleEnt = compAccess.GetVehicle();

		if (vehicleEnt)
		{
			if (!m_bAllowVehicles)
				return;

			vector prevVehOrigin = vehicleEnt.GetOrigin();
			TeleportEntityDirect(vehicleEnt, exitPos, exitAngles, exitFwd, 6.0);
			RplComponent vehRpl = RplComponent.Cast(vehicleEnt.FindComponent(RplComponent));
			if (vehRpl)
				vehRpl.ForceNodeMovement(prevVehOrigin);
			m_iTotalTransitCount++;
			Replication.BumpMe();
			BroadcastTransitFX(dest);
			if (m_OnPlayerTransited)
				m_OnPlayerTransited.Invoke(this, dest, playerId);
			return;
		}

		vector prevPlayerOrigin = playerEnt.GetOrigin();
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (pc)
		{
			pc.GC_SG_SendTeleportToOwner(exitPos, exitAngles, exitFwd * 2.8, dest.GetGateName());
		}
		else
		{
			TeleportEntityDirect(playerEnt, exitPos, exitAngles, exitFwd, 2.8);
		}

		// Force replication node movement across the jump so child entities (equipped weapons/gear) snap immediately.
		RplComponent playerRpl = RplComponent.Cast(playerEnt.FindComponent(RplComponent));
		if (playerRpl)
			playerRpl.ForceNodeMovement(prevPlayerOrigin);

		m_iTotalTransitCount++;
		Replication.BumpMe();
		BroadcastTransitFX(dest);
		if (m_OnPlayerTransited)
			m_OnPlayerTransited.Invoke(this, dest, playerId);
	}

	//------------------------------------------------------------------------------------------------
	void ServerRecordIrisImpact(IEntity victimEnt)
	{
		if (!Replication.IsServer())
			return;

		m_iIrisImpactCount++;
		m_sLastStatusMessage = "SHIELD IMPACT DETECTED";
		SyncState();
		Rpc(RpcDo_PlayIrisImpact);
		RpcDo_PlayIrisImpact();

		if (m_OnIrisImpact)
			m_OnIrisImpact.Invoke(this, victimEnt);

		if (m_bLethalIris && victimEnt)
		{
			DamageManagerComponent dmg = DamageManagerComponent.Cast(victimEnt.FindComponent(DamageManagerComponent));
			if (dmg && dmg.GetState() != EDamageState.DESTROYED)
				dmg.SetHealthScaled(0.0);
		}
	}

	//------------------------------------------------------------------------------------------------
	float ComputeStaggeredLateralOffset(float baseOffset)
	{
		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (m_fLastExitTimeSec > nowSec + 5.0 || (nowSec - m_fLastExitTimeSec) > 2.5)
			m_iExitStaggerIdx = 0;

		m_fLastExitTimeSec = nowSec;
		int slot = m_iExitStaggerIdx % 5;
		m_iExitStaggerIdx++;

		float offsets[5] = { 0.0, -0.75, 0.75, -0.4, 0.4 };
		return Math.Clamp(baseOffset * 0.25 + offsets[slot], -1.25, 1.25);
	}

	//------------------------------------------------------------------------------------------------
	void ServerHandleInterworldEmbark(int playerId)
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.OPEN_INTERWORLD || !m_ActiveExternalWorld)
			return;

		if (!m_aEmbarkedPlayers.Contains(playerId))
		{
			m_aEmbarkedPlayers.Insert(playerId);
			m_iTotalTransitCount++;
			Replication.BumpMe();
		}

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (pc)
			pc.GC_SG_SendTransitOverlayToOwner(string.Format("TRANSITING TO %1...", m_ActiveExternalWorld.m_sPlanetName), 4.20);

		Rpc(RpcDo_PlayTransitFX);
		RpcDo_PlayTransitFX();

		if (!m_bInterworldJumpScheduled)
		{
			m_bInterworldJumpScheduled = true;
			m_sLastStatusMessage = string.Format("JUMPING -> %1", m_ActiveExternalWorld.m_sPlanetName);
			SyncState();
			int delayMs = Math.Max(1500, (int)(m_fInterworldEmbarkDelay * 1000.0));
			GetGame().GetCallqueue().CallLater(ServerExecuteInterworldJump, delayMs, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	void ServerExecuteInterworldJump()
	{
		if (!Replication.IsServer() || !m_ActiveExternalWorld)
			return;

		string planetName = m_ActiveExternalWorld.m_sPlanetName;
		ResourceName missionHeader = m_ActiveExternalWorld.m_sTargetMissionHeader;
		string addonList = m_ActiveExternalWorld.m_sAddonList;

		// Safe dry-run guard inside Workbench editor Play so we never close the user's editor session!
		#ifdef WORKBENCH
		m_sLastInterworldDryRunLog = string.Format("[GC_SG][INTERWORLD] Dry-run verified: %1 -> %2 (addons=%3)", planetName, missionHeader, addonList);
		Print(m_sLastInterworldDryRunLog);
		ServerRequestShutdown();
		return;
		#endif

		if (missionHeader.IsEmpty())
		{
			Print(string.Format("[GC_SG][INTERWORLD] Missing target MissionHeader for %1", planetName), LogLevel.WARNING);
			ServerRequestShutdown();
			return;
		}

		GameSessionStorage.s_Data["GC_SG_ARRIVAL_FROM"] = m_sGateName;
		if (!GameStateTransitions.RequestScenarioChangeTransition(missionHeader, string.Empty, addonList))
		{
			Print(string.Format("[GC_SG][INTERWORLD] Transition request rejected for %1", missionHeader), LogLevel.ERROR);
			ServerRequestShutdown();
		}
	}

	//------------------------------------------------------------------------------------------------
	void ComputeExitPose(float lateralOffset, out vector outPos, out vector outAngles, out vector outForward)
	{
		vector destMat[4];
		GetOwner().GetWorldTransform(destMat);
		vector destRight = destMat[0];
		outForward = destMat[2];
		outForward[1] = 0.0;
		outForward.Normalize();

		outPos = destMat[3] + (outForward * m_fExitForwardOffset) + (destRight * lateralOffset);
		float terrainY = GetGame().GetWorld().GetSurfaceY(outPos[0], outPos[2]);
		outPos[1] = Math.Max(destMat[3][1] + m_fExitHeightOffset, terrainY + 0.12);

		// Use GetYawPitchRoll()[0] (Yaw in degrees) — NOT GetAngles()[0] which is Pitch!
		float exitYawDeg = GetOwner().GetYawPitchRoll()[0];
		outAngles = Vector(exitYawDeg, 0.0, 0.0);
	}

	//------------------------------------------------------------------------------------------------
	protected void TeleportEntityDirect(IEntity ent, vector exitPos, vector exitAngles, vector exitFwd, float minSpeed)
	{
		if (!ent)
			return;

		vector prevOrigin = ent.GetOrigin();
		vector transform[4];
		if (ChimeraCharacter.Cast(ent))
		{
			ent.GetWorldTransform(transform);
			transform[3] = exitPos;
		}
		else
		{
			Math3D.AnglesToMatrix(exitAngles, transform);
			transform[3] = exitPos;
		}

		float speed = minSpeed;
		Physics phys = ent.GetPhysics();
		if (phys)
		{
			speed = Math.Max(minSpeed, phys.GetVelocity().Length());
			phys.SetVelocity(vector.Zero);
			phys.SetAngularVelocity(vector.Zero);
		}

		BaseGameEntity gameEnt = BaseGameEntity.Cast(ent);
		if (gameEnt)
			gameEnt.Teleport(transform);
		else
			ent.SetWorldTransform(transform);

		if (phys)
		{
			if (ChimeraCharacter.Cast(ent))
				phys.SetVelocity(vector.Zero);
			else
				phys.SetVelocity(exitFwd * speed);
			phys.SetAngularVelocity(vector.Zero);
		}

		if (ChimeraCharacter.Cast(ent))
		{
			CharacterControllerComponent charCtrl = CharacterControllerComponent.Cast(ent.FindComponent(CharacterControllerComponent));
			if (charCtrl)
				charCtrl.SetHeadingAngle(exitAngles[0] * Math.DEG2RAD, true);
		}

		if (Replication.IsServer())
		{
			RplComponent rplComp = RplComponent.Cast(ent.FindComponent(RplComponent));
			if (rplComp)
				rplComp.ForceNodeMovement(prevOrigin);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BroadcastTransitFX(GC_SG_SungateComponent dest)
	{
		Rpc(RpcDo_PlayTransitFX);
		RpcDo_PlayTransitFX();
		if (dest)
		{
			dest.Rpc(dest.RpcDo_PlayTransitFX);
			dest.RpcDo_PlayTransitFX();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ServerScanNonPlayerTransit()
	{
		if (!Replication.IsServer() || m_eState != GC_SG_EGateState.OPEN_OUTGOING)
			return;

		GC_SG_SungateComponent dest = GC_SG_GateNetworkManager.FindGateByRplId(m_iTargetGateRplId);
		if (!dest || dest == this)
			return;

		vector center = GetApertureCenterWorld();
		array<IEntity> found = {};
		m_aTempHitList = found;
		GetGame().GetWorld().QueryEntitiesBySphere(center, m_fApertureRadius + 1.2, CollectTransitCandidate, null, EQueryEntitiesFlags.DYNAMIC);
		m_aTempHitList = null;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		foreach (IEntity ent : found)
		{
			if (!ent || ent == GetOwner())
				continue;

			// Never detach/teleport child entities (equipped weapons, vests, backpacks, optics, magazines) from characters or vehicles!
			if (ent.GetParent() != null || ent.GetRootParent() != ent)
				continue;

			// Skip player-controlled characters (handled via client/owner path)
			if (GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(ent) > 0)
				continue;

			if (!m_bAllowVehicles && Vehicle.Cast(ent))
				continue;

			float cd;
			if (m_mEntityCooldowns.Find(ent, cd) && nowSec < cd)
				continue;

			vector localPos = GetOwner().CoordToLocal(ent.GetOrigin() + Vector(0, 1.0, 0));
			float radDist = Math.Sqrt(localPos[0] * localPos[0] + (localPos[1] - GATE_CENTER_Y) * (localPos[1] - GATE_CENTER_Y));
			vector prevLocal;
			bool hasPrev = m_mPrevEntityLocalPos.Find(ent, prevLocal);
			m_mPrevEntityLocalPos.Set(ent, localPos);

			bool crossed = (Math.AbsFloat(localPos[2]) < 0.40) || (hasPrev && prevLocal[2] * localPos[2] <= 0.0);
			if (crossed && radDist < m_fApertureRadius)
			{
				// Respect closed Iris for non-player objects/drones/vehicles too!
				if (dest.HasIris() && dest.IsIrisClosed())
				{
					m_mEntityCooldowns.Set(ent, nowSec + TRANSIT_COOLDOWN_SEC);
					dest.ServerRecordIrisImpact(ent);
					continue;
				}

				vector exitPos, exitAngles, exitFwd;
				dest.ComputeExitPose(Math.Clamp(localPos[0], -1.2, 1.2), exitPos, exitAngles, exitFwd);
				m_mEntityCooldowns.Set(ent, nowSec + TRANSIT_COOLDOWN_SEC);
				dest.m_mEntityCooldowns.Set(ent, nowSec + TRANSIT_COOLDOWN_SEC);
				TeleportEntityDirect(ent, exitPos, exitAngles, exitFwd, 2.5);
				m_iTotalTransitCount++;
				Replication.BumpMe();
				BroadcastTransitFX(dest);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool CollectTransitCandidate(IEntity ent)
	{
		if (!ent || !m_aTempHitList)
			return true;

		// Never detach/teleport child entities (equipped weapons, vests, backpacks, optics, magazines) from characters or vehicles!
		if (ent.GetParent() != null || ent.GetRootParent() != ent)
			return true;

		if (ChimeraCharacter.Cast(ent) || Vehicle.Cast(ent))
		{
			m_aTempHitList.Insert(ent);
			return true;
		}

		if (m_bAllowObjects && ent.GetPhysics() && ent.GetPhysics().IsDynamic())
		{
			if (ent.FindComponent(BaseInventoryStorageComponent))
			{
				m_aTempHitList.Insert(ent);
			}
			else if (ent.GetRootParent() == ent && ent.FindComponent(InventoryItemComponent) && ent.FindComponent(SignalsManagerComponent))
			{
				// Allows autonomous recon drones (e.g. RCD quadcopters) to fly through open Sungates without a hard mod dependency.
				m_aTempHitList.Insert(ent);
			}
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Client-side local player crossing detection (zero-latency & one-way enforcement)
	//------------------------------------------------------------------------------------------------
	protected void UpdateLocalPlayerCrossing()
	{
		if (m_eState != GC_SG_EGateState.OPEN_OUTGOING && m_eState != GC_SG_EGateState.OPEN_INCOMING && m_eState != GC_SG_EGateState.OPEN_INTERWORLD)
		{
			m_bHasPrevLocalPos = false;
			return;
		}

		IEntity localEnt = SCR_PlayerController.GetLocalControlledEntity();
		if (!localEnt)
		{
			m_bHasPrevLocalPos = false;
			return;
		}

		vector center = GetApertureCenterWorld();
		vector torsoWorld = localEnt.GetOrigin() + Vector(0, 1.0, 0);
		if (vector.DistanceSq(torsoWorld, center) > 25.0)
		{
			m_bHasPrevLocalPos = false;
			return;
		}

		vector localPos = GetOwner().CoordToLocal(torsoWorld);
		float radDist = Math.Sqrt(localPos[0] * localPos[0] + (localPos[1] - GATE_CENTER_Y) * (localPos[1] - GATE_CENTER_Y));
		bool crossed = (Math.AbsFloat(localPos[2]) < 0.35) || (m_bHasPrevLocalPos && m_vPrevLocalPos[2] * localPos[2] <= 0.0);
		m_vPrevLocalPos = localPos;
		m_bHasPrevLocalPos = true;

		if (!crossed || radDist >= m_fApertureRadius)
			return;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (s_fLocalTransitCooldownUntil > nowSec + TRANSIT_COOLDOWN_SEC + 5.0)
			s_fLocalTransitCooldownUntil = 0.0;
		if (nowSec < s_fLocalTransitCooldownUntil)
			return;

		if (m_eState == GC_SG_EGateState.OPEN_OUTGOING || m_eState == GC_SG_EGateState.OPEN_INTERWORLD)
		{
			s_fLocalTransitCooldownUntil = nowSec + TRANSIT_COOLDOWN_SEC;
			if (Replication.IsServer())
			{
				ServerHandlePlayerTransit(SCR_PlayerController.GetLocalPlayerId());
			}
			else
			{
				SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
				if (pc)
					pc.GC_SG_RequestTransit(GetGateRplId());
			}
		}
		else if (m_eState == GC_SG_EGateState.OPEN_INCOMING)
		{
			// One-way wormhole enforcement: gently push player back out the front
			vector mat[4];
			GetOwner().GetWorldTransform(mat);
			vector fwd = mat[2];
			fwd[1] = 0.0;
			fwd.Normalize();
			Physics phys = localEnt.GetPhysics();
			if (phys)
				phys.SetVelocity(fwd * 4.5);
		}
	}

	//------------------------------------------------------------------------------------------------
	// RPC audio & VFX cues
	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayChevronLock(int physicalChevronIdx, bool isFinalSeventh)
	{
		m_fTopChevronClampTimer = TOP_CHEVRON_CLAMP_DURATION;
		if (!isFinalSeventh && physicalChevronIdx >= 0 && physicalChevronIdx < m_aChevronFlashTimers.Count())
			m_aChevronFlashTimers[physicalChevronIdx] = 0.45;

		SpawnChevronFlashLight(0, physicalChevronIdx, isFinalSeventh);
		PlayOneShotSound("SOUND_SG_CHEVRON_LOCK");
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnChevronFlashLight(int primaryIdx, int secondaryIdx = -1, bool isFinal = false)
	{
		if (System.IsConsoleApp() || primaryIdx < 0 || primaryIdx >= 9)
			return;

		ClearChevronFlashLight();
		float rad0 = primaryIdx * 40.0 * Math.DEG2RAD;
		vector localPos0 = Vector(CHEVRON_SLOT_RADIUS * Math.Sin(rad0), GATE_CENTER_Y + CHEVRON_SLOT_RADIUS * Math.Cos(rad0), 0.55);
		vector worldPos0 = GetOwner().CoordToParent(localPos0);
		m_ChevronFlashLight = LightEntity.CreateLight(LightType.POINT, 0, 7.2, Color.FromRGBA(255, 118, 28, 255), 3.6, worldPos0, vector.Zero);
		if (m_ChevronFlashLight)
			GetOwner().AddChild(m_ChevronFlashLight, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);

		if (!isFinal && secondaryIdx >= 0 && secondaryIdx < 9 && secondaryIdx != primaryIdx)
		{
			float rad1 = secondaryIdx * 40.0 * Math.DEG2RAD;
			vector localPos1 = Vector(CHEVRON_SLOT_RADIUS * Math.Sin(rad1), GATE_CENTER_Y + CHEVRON_SLOT_RADIUS * Math.Cos(rad1), 0.55);
			vector worldPos1 = GetOwner().CoordToParent(localPos1);
			m_ChevronFlashLight2 = LightEntity.CreateLight(LightType.POINT, 0, 6.2, Color.FromRGBA(255, 128, 36, 255), 2.8, worldPos1, vector.Zero);
			if (m_ChevronFlashLight2)
				GetOwner().AddChild(m_ChevronFlashLight2, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
		}

		GetGame().GetCallqueue().Remove(ClearChevronFlashLight);
		GetGame().GetCallqueue().CallLater(ClearChevronFlashLight, 450, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearChevronFlashLight()
	{
		if (m_ChevronFlashLight)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_ChevronFlashLight);
			m_ChevronFlashLight = null;
		}
		if (m_ChevronFlashLight2)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_ChevronFlashLight2);
			m_ChevronFlashLight2 = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayKawoosh()
	{
		m_fKawooshTimer = 0.0;
		PlayOneShotSound("SOUND_SG_KAWOOSH");
		SpawnSplashParticle(0.35);
		GetGame().GetCallqueue().Remove(SpawnKawooshBurstMid);
		GetGame().GetCallqueue().Remove(SpawnKawooshBurstFar);
		GetGame().GetCallqueue().CallLater(SpawnKawooshBurstMid, 240, false);
		GetGame().GetCallqueue().CallLater(SpawnKawooshBurstFar, 500, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnKawooshBurstMid()
	{
		if (m_eState == GC_SG_EGateState.KAWOOSH)
			SpawnSplashParticle(1.85);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnKawooshBurstFar()
	{
		if (m_eState == GC_SG_EGateState.KAWOOSH)
			SpawnSplashParticle(3.25);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayTransitFX()
	{
		PlayOneShotSound("SOUND_SG_TRANSIT");
		SpawnSplashParticle(0.35);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayClose()
	{
		m_fClosingTimer = 0.0;
		PlayOneShotSound("SOUND_SG_CLOSE");
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayDialFail()
	{
		PlayOneShotSound("SOUND_SG_DIAL_FAIL");
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayIrisMove()
	{
		PlayOneShotSound("SOUND_SG_IRIS_MOVE");
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayIrisImpact()
	{
		PlayOneShotSound("SOUND_SG_IRIS_IMPACT");
		SpawnSplashParticle(0.25);
		SpawnIrisSparkLight();
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnIrisSparkLight()
	{
		if (System.IsConsoleApp() || !GetOwner())
			return;

		ClearIrisSparkLight();
		vector worldPos = GetOwner().CoordToParent(Vector(0.0, GATE_CENTER_Y, 0.30));
		m_IrisSparkLight = LightEntity.CreateLight(LightType.POINT, 0, 11.0, Color.FromRGBA(255, 165, 55, 255), 5.2, worldPos, vector.Zero);
		if (m_IrisSparkLight)
			GetOwner().AddChild(m_IrisSparkLight, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);

		GetGame().GetCallqueue().Remove(ClearIrisSparkLight);
		GetGame().GetCallqueue().CallLater(ClearIrisSparkLight, 250, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearIrisSparkLight()
	{
		if (m_IrisSparkLight)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_IrisSparkLight);
			m_IrisSparkLight = null;
		}
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayTransponderAlert(int status)
	{
		if (status == GC_SG_ETransponderStatus.VALID)
		{
			PlayOneShotSound("SOUND_SG_DHD_KEY");
			GetGame().GetCallqueue().CallLater(PlayLocalDHDKeySound, 180, false);
		}
		else
		{
			PlayOneShotSound("SOUND_SG_DIAL_FAIL");
		}
	}

	//------------------------------------------------------------------------------------------------
	void PlayLocalDHDKeySound()
	{
		PlayOneShotSound("SOUND_SG_DHD_KEY");
	}

	//------------------------------------------------------------------------------------------------
	protected void PlayOneShotSound(string eventName)
	{
		if (System.IsConsoleApp() || m_sSoundProject.IsEmpty())
			return;

		vector mat[4];
		GetOwner().GetWorldTransform(mat);
		mat[3] = mat[3] + mat[1] * GATE_CENTER_Y;
		AudioSystem.PlayEvent(m_sSoundProject, eventName, mat);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnSplashParticle(float forwardOffset = 0.4)
	{
		if (System.IsConsoleApp() || m_sSplashParticle.IsEmpty())
			return;

		// Orient particle +Y axis along gate forward (+Z) so water splash blasts horizontally outward
		vector ownerMat[4];
		GetOwner().GetWorldTransform(ownerMat);
		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.Transform[0] = ownerMat[0];
		params.Transform[1] = ownerMat[2];
		params.Transform[2] = -ownerMat[1];
		params.Transform[3] = ownerMat[3] + ownerMat[1] * GATE_CENTER_Y + ownerMat[2] * forwardOffset;
		ParticleEffectEntity.SpawnParticleEffect(m_sSplashParticle, params);
	}

	//------------------------------------------------------------------------------------------------
	// Visual & slot management (guaranteed orthonormal coplanar alignment)
	//------------------------------------------------------------------------------------------------
	protected void SetGateChildTransform(IEntity child, float rollDeg, float localZ, float uniformScale)
	{
		if (!child || !GetOwner())
			return;

		float rad = rollDeg * Math.DEG2RAD;
		float c = Math.Cos(rad);
		float s = Math.Sin(rad);
		vector localMat[4];
		localMat[0] = Vector(c, s, 0.0);
		localMat[1] = Vector(-s, c, 0.0);
		localMat[2] = Vector(0.0, 0.0, 1.0);
		localMat[3] = Vector(0.0, GATE_CENTER_Y, localZ);

		vector ownerMat[4];
		vector worldMat[4];
		GetOwner().GetWorldTransform(ownerMat);
		Math3D.MatrixMultiply4(ownerMat, localMat, worldMat);
		child.SetWorldTransform(worldMat);
		child.SetScale(uniformScale);
		child.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void SetChevronWorldTransform(IEntity chevronEnt, int chevronIdx, float radiusOffset)
	{
		if (!chevronEnt || !GetOwner())
			return;

		float degCw = chevronIdx * 40.0;
		float posRad = degCw * Math.DEG2RAD;
		float rotRad = -posRad;
		float c = Math.Cos(rotRad);
		float s = Math.Sin(rotRad);
		float r = CHEVRON_SLOT_RADIUS + radiusOffset;

		vector localMat[4];
		localMat[0] = Vector(c, s, 0.0);
		localMat[1] = Vector(-s, c, 0.0);
		localMat[2] = Vector(0.0, 0.0, 1.0);
		localMat[3] = Vector(r * Math.Sin(posRad), GATE_CENTER_Y + r * Math.Cos(posRad), 0.0);

		vector ownerMat[4];
		vector worldMat[4];
		GetOwner().GetWorldTransform(ownerMat);
		Math3D.MatrixMultiply4(ownerMat, localMat, worldMat);
		chevronEnt.SetWorldTransform(worldMat);
		chevronEnt.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void AlignAllChevrons()
	{
		for (int i = 0; i < m_aChevronEntities.Count(); i++)
		{
			if (!m_aChevronEntities[i])
				continue;

			if (i < m_aChevronFlashTimers.Count() && m_aChevronFlashTimers[i] > 0.0)
				continue;

			SetChevronWorldTransform(m_aChevronEntities[i], i, 0.0);
		}
	}

	//------------------------------------------------------------------------------------------------
	void RefreshAllSlotTransforms()
	{
		CacheSlots();
		if (m_GlyphRing)
			SetGateChildTransform(m_GlyphRing, m_fCurrentRingAngle, 0.0, 1.0);

		AlignAllChevrons();
		UpdateHorizonAndKawoosh(0.0);
	}

	//------------------------------------------------------------------------------------------------
	protected void CacheSlots()
	{
		if (m_bSlotsCached)
			return;

		SlotManagerComponent slotMgr = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));
		if (!slotMgr)
			return;

		m_aChevronEntities.Clear();
		m_aChevronMats.Clear();
		m_aChevronFlashTimers.Clear();
		for (int i = 0; i < 9; i++)
		{
			EntitySlotInfo chevSlot = slotMgr.GetSlotByName(string.Format("Chevron_%1", i));
			IEntity chevEnt;
			ParametricMaterialInstanceComponent chevMat;
			if (chevSlot && chevSlot.GetAttachedEntity())
			{
				chevEnt = chevSlot.GetAttachedEntity();
				chevMat = ParametricMaterialInstanceComponent.Cast(chevEnt.FindComponent(ParametricMaterialInstanceComponent));
			}

			m_aChevronEntities.Insert(chevEnt);
			m_aChevronMats.Insert(chevMat);
			m_aChevronFlashTimers.Insert(0.0);
		}

		EntitySlotInfo ringSlot = slotMgr.GetSlotByName("GlyphRing");
		if (ringSlot)
			m_GlyphRing = ringSlot.GetAttachedEntity();

		EntitySlotInfo horizonSlot = slotMgr.GetSlotByName("EventHorizon");
		if (horizonSlot)
		{
			m_EventHorizon = horizonSlot.GetAttachedEntity();
			if (m_EventHorizon)
				m_EventHorizonMat = ParametricMaterialInstanceComponent.Cast(m_EventHorizon.FindComponent(ParametricMaterialInstanceComponent));
		}

		EntitySlotInfo horizon2Slot = slotMgr.GetSlotByName("EventHorizon2");
		if (horizon2Slot)
		{
			m_EventHorizon2 = horizon2Slot.GetAttachedEntity();
			if (m_EventHorizon2)
				m_EventHorizon2Mat = ParametricMaterialInstanceComponent.Cast(m_EventHorizon2.FindComponent(ParametricMaterialInstanceComponent));
		}

		EntitySlotInfo kawooshSlot = slotMgr.GetSlotByName("KawooshVortex");
		if (kawooshSlot)
		{
			m_KawooshVortex = kawooshSlot.GetAttachedEntity();
			if (m_KawooshVortex)
				m_KawooshMat = ParametricMaterialInstanceComponent.Cast(m_KawooshVortex.FindComponent(ParametricMaterialInstanceComponent));
		}

		EntitySlotInfo kawooshCoreSlot = slotMgr.GetSlotByName("KawooshCore");
		if (kawooshCoreSlot)
		{
			m_KawooshCore = kawooshCoreSlot.GetAttachedEntity();
			if (m_KawooshCore)
				m_KawooshCoreMat = ParametricMaterialInstanceComponent.Cast(m_KawooshCore.FindComponent(ParametricMaterialInstanceComponent));
		}

		EntitySlotInfo irisSlot = slotMgr.GetSlotByName("Iris");
		if (irisSlot)
			m_IrisEntity = irisSlot.GetAttachedEntity();

		if (m_GlyphRing && m_EventHorizon && m_KawooshVortex)
		{
			m_bSlotsCached = true;
			AlignAllChevrons();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSpinStepChanged()
	{
		if (m_iSpinSeqId == m_iLastAppliedSpinSeqId)
			return;

		m_iLastAppliedSpinSeqId = m_iSpinSeqId;
		m_fLocalSpinElapsed = 0.0;
		m_bRingSpinActive = (m_fSpinDuration > 0.01 && Math.AbsFloat(m_fSpinDeltaDeg) > 0.2);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnGateStateChanged()
	{
		CacheSlots();
		AlignAllChevrons();
		if (m_eState == GC_SG_EGateState.KAWOOSH)
			m_fKawooshTimer = 0.0;
		else if (m_eState == GC_SG_EGateState.CLOSING)
			m_fClosingTimer = 0.0;

		UpdateLoopAudio();
		UpdateGateLight();
		UpdateChevrons(0.0);
		UpdateHorizonAndKawoosh(0.0);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLoopAudio()
	{
		if (System.IsConsoleApp() || m_sSoundProject.IsEmpty())
			return;

		bool shouldLoop = (m_eState == GC_SG_EGateState.OPEN_OUTGOING || m_eState == GC_SG_EGateState.OPEN_INCOMING || m_eState == GC_SG_EGateState.OPEN_INTERWORLD);
		if (shouldLoop && !m_bLoopPlaying)
		{
			vector mat[4];
			GetOwner().GetWorldTransform(mat);
			mat[3] = mat[3] + mat[1] * GATE_CENTER_Y;
			m_hLoopSound = AudioSystem.PlayEvent(m_sSoundProject, "SOUND_SG_WORMHOLE_LOOP", mat);
			m_bLoopPlaying = true;
		}
		else if (!shouldLoop && m_bLoopPlaying)
		{
			AudioSystem.TerminateSound(m_hLoopSound);
			m_hLoopSound = AudioHandle.Invalid;
			m_bLoopPlaying = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateGateLight()
	{
		if (System.IsConsoleApp())
			return;

		bool wantLight = (m_eState == GC_SG_EGateState.KAWOOSH || m_eState == GC_SG_EGateState.OPEN_OUTGOING || m_eState == GC_SG_EGateState.OPEN_INCOMING || m_eState == GC_SG_EGateState.OPEN_INTERWORLD);
		if (!wantLight)
		{
			if (m_GateLight)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(m_GateLight);
				m_GateLight = null;
			}
			if (m_GateLightBack)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(m_GateLightBack);
				m_GateLightBack = null;
			}
			m_bLightIsKawoosh = false;
			return;
		}

		bool wantKawoosh = (m_eState == GC_SG_EGateState.KAWOOSH);
		if (m_GateLight && m_bLightIsKawoosh != wantKawoosh)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_GateLight);
			m_GateLight = null;
			if (m_GateLightBack)
			{
				SCR_EntityHelper.DeleteEntityAndChildren(m_GateLightBack);
				m_GateLightBack = null;
			}
		}

		if (!m_GateLight)
		{
			vector fwd = GetOwner().GetTransformAxis(2);
			vector center = GetApertureCenterWorld();
			Color color;
			float radius;
			float ev;
			if (wantKawoosh)
			{
				color = Color.FromRGBA(135, 226, 255, 255);
				radius = 28.0;
				ev = 6.5;
			}
			else
			{
				color = Color.FromRGBA(42, 168, 255, 255);
				radius = 22.5;
				ev = 4.2;
			}

			m_GateLight = LightEntity.CreateLight(LightType.POINT, 0, radius, color, ev, center + fwd * 1.1, vector.Zero);
			m_GateLightBack = LightEntity.CreateLight(LightType.POINT, 0, radius * 0.8, color, ev * 0.72, center - fwd * 1.1, vector.Zero);
			m_bLightIsKawoosh = wantKawoosh;
			if (m_GateLight)
				GetOwner().AddChild(m_GateLight, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
			if (m_GateLightBack)
				GetOwner().AddChild(m_GateLightBack, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateGateLightShimmer()
	{
		if (System.IsConsoleApp() || !m_GateLight || m_bLightIsKawoosh)
			return;

		float driftX = 0.24 * Math.Sin(m_fHorizonPulseTime * 1.9) + 0.08 * Math.Cos(m_fHorizonPulseTime * 4.3);
		float driftY = 0.16 * Math.Cos(m_fHorizonPulseTime * 2.3) + 0.06 * Math.Sin(m_fHorizonPulseTime * 5.1);
		float driftZ = 0.14 * Math.Sin(m_fHorizonPulseTime * 2.9);
		m_GateLight.SetOrigin(GetOwner().CoordToParent(Vector(driftX, GATE_CENTER_Y + driftY, 1.15 + driftZ)));
		if (m_GateLightBack)
			m_GateLightBack.SetOrigin(GetOwner().CoordToParent(Vector(-driftX * 0.7, GATE_CENTER_Y - driftY * 0.7, -1.15)));
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateRingRotation(float timeSlice)
	{
		if (!m_GlyphRing)
			return;

		if (m_iSpinSeqId != m_iLastAppliedSpinSeqId)
			OnSpinStepChanged();

		bool audioMoving = false;
		if (m_bRingSpinActive)
		{
			m_fLocalSpinElapsed += timeSlice;
			float dur = Math.Max(0.05, m_fSpinDuration);
			float u = Math.Clamp(m_fLocalSpinElapsed / dur, 0.0, 1.0);
			// Quintic smoothstep S-curve: heavy mechanical accel -> steady cruise -> hydraulic brake to dead stop
			float eased = u * u * u * (u * (u * 6.0 - 15.0) + 10.0);
			m_fCurrentRingAngle = m_fSpinStartAngle + m_fSpinDeltaDeg * eased;
			SetGateChildTransform(m_GlyphRing, m_fCurrentRingAngle, 0.0, 1.0);
			m_bRingWasMoving = true;
			audioMoving = (u < 0.96);

			if (u >= 1.0)
			{
				m_fCurrentRingAngle = NormalizeAngleDeg(m_fSpinStartAngle + m_fSpinDeltaDeg);
				SetGateChildTransform(m_GlyphRing, m_fCurrentRingAngle, 0.0, 1.0);
				m_bRingSpinActive = false;
				audioMoving = false;
			}
		}
		else if (m_bRingWasMoving)
		{
			SetGateChildTransform(m_GlyphRing, m_fCurrentRingAngle, 0.0, 1.0);
			m_bRingWasMoving = false;
		}

		if (!System.IsConsoleApp() && !m_sSoundProject.IsEmpty())
		{
			if (audioMoving && !m_bSpinPlaying)
			{
				vector mat[4];
				GetOwner().GetWorldTransform(mat);
				mat[3] = mat[3] + mat[1] * GATE_CENTER_Y;
				m_hSpinSound = AudioSystem.PlayEvent(m_sSoundProject, "SOUND_SG_RING_SPIN", mat);
				m_bSpinPlaying = true;
			}
			else if (!audioMoving && m_bSpinPlaying)
			{
				AudioSystem.TerminateSound(m_hSpinSound);
				m_hSpinSound = AudioHandle.Invalid;
				m_bSpinPlaying = false;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateChevrons(float timeSlice)
	{
		int activeCount = Math.Max(m_iLockedChevrons, m_iPreviewChevrons);
		bool topClamping = (m_fTopChevronClampTimer > 0.0);
		float topClampT = 0.0;
		if (topClamping)
		{
			topClampT = 1.0 - (m_fTopChevronClampTimer / TOP_CHEVRON_CLAMP_DURATION);
			m_fTopChevronClampTimer = Math.Max(0.0, m_fTopChevronClampTimer - timeSlice);
		}

		for (int i = 0; i < m_aChevronMats.Count(); i++)
		{
			bool locked = false;
			for (int k = 0; k < activeCount && k < 7; k++)
			{
				if (CHEVRON_LOCK_ORDER[k] == i)
				{
					locked = true;
					break;
				}
			}

			float flashTimer = 0.0;
			bool wasFlashing = false;
			if (i < m_aChevronFlashTimers.Count() && m_aChevronFlashTimers[i] > 0.0)
			{
				wasFlashing = true;
				m_aChevronFlashTimers[i] = Math.Max(0.0, m_aChevronFlashTimers[i] - timeSlice);
				flashTimer = m_aChevronFlashTimers[i];
			}

			float flash = flashTimer * 3.0;
			ParametricMaterialInstanceComponent mat = m_aChevronMats[i];
			if (mat)
			{
				// SetEmissiveMultiplier takes an integer in Enfusion
				if (i == 0 && topClamping)
				{
					mat.SetEmissiveMultiplier(3);
				}
				else if (locked)
				{
					if (flash > 0.25)
						mat.SetEmissiveMultiplier(3);
					else
						mat.SetEmissiveMultiplier(2);
				}
				else if (flash > 0.25)
				{
					mat.SetEmissiveMultiplier(1);
				}
				else
				{
					mat.SetEmissiveMultiplier(0);
				}
			}

			if (i >= m_aChevronEntities.Count() || !m_aChevronEntities[i])
				continue;

			if (i == 0)
			{
				// Top encoding chevron: pronounced mechanical clamp-in -> hold -> retract cycle
				float clampOffset = 0.0;
				if (topClamping)
				{
					float travel = 0.0;
					if (topClampT < 0.22)
						travel = topClampT / 0.22;
					else if (topClampT < 0.68)
						travel = 1.0;
					else
						travel = 1.0 - ((topClampT - 0.68) / 0.32);

					float seated = 0.0;
					if (m_iLockedChevrons >= 7)
						seated = 0.32;
					clampOffset = -0.11 * Math.Max(travel, seated);
				}
				else if (m_iLockedChevrons >= 7)
				{
					clampOffset = -0.035;
				}
				SetChevronWorldTransform(m_aChevronEntities[0], 0, clampOffset);
			}
			else if (wasFlashing)
			{
				// Peripheral hand-off chevron subtle inward recoil
				float kick = -0.055 * Math.Sin((flashTimer / 0.45) * Math.PI);
				SetChevronWorldTransform(m_aChevronEntities[i], i, kick);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateHorizonAndKawoosh(float timeSlice)
	{
		m_fHorizonPulseTime += timeSlice;

		if (m_KawooshVortex)
		{
			bool suppressKawoosh = (m_bHasIris && m_bIrisClosed);
			if (m_eState == GC_SG_EGateState.KAWOOSH && !suppressKawoosh)
			{
				m_fKawooshTimer += timeSlice;
				float t = Math.Clamp(m_fKawooshTimer / KAWOOSH_DURATION, 0.0, 1.0);
				// Asymmetric Kawoosh surge: 0->0.32 explosive burst, 0.32->0.58 billowing crest flare, 0.58->1.0 elastic recoil
				float surge = 0.0;
				if (t < 0.32)
				{
					float b = Math.Clamp(1.0 - (t / 0.32), 0.0001, 1.0);
					surge = 1.0 - Math.Pow(b, 2.6);
				}
				else if (t < 0.58)
				{
					float s = Math.Clamp((t - 0.32) / 0.26, 0.0, 1.0);
					surge = 1.0 + 0.08 * Math.Sin(s * Math.PI);
				}
				else
				{
					float r = Math.Clamp(1.0 - ((t - 0.58) / 0.42), 0.0, 1.0);
					if (r > 0.0001)
						surge = Math.Pow(r, 1.65);
					else
						surge = 0.0;
				}

				float zOffset = -4.2 + 4.45 * surge;
				float uScale = 0.72 + 0.24 * Math.Min(1.06, surge);

				m_KawooshVortex.SetFlags(EntityFlags.VISIBLE, true);
				SetGateChildTransform(m_KawooshVortex, m_fHorizonPulseTime * 58.0, zOffset, uScale);
				if (m_KawooshMat)
					m_KawooshMat.SetEmissiveMultiplier(1);

				if (m_KawooshCore)
				{
					m_KawooshCore.SetFlags(EntityFlags.VISIBLE, true);
					SetGateChildTransform(m_KawooshCore, -m_fHorizonPulseTime * 102.0, zOffset + 0.20, uScale * 0.90);
					if (m_KawooshCoreMat)
						m_KawooshCoreMat.SetEmissiveMultiplier(1);
				}
			}
			else
			{
				if (m_eState == GC_SG_EGateState.KAWOOSH && suppressKawoosh)
					m_fKawooshTimer += timeSlice;
				m_KawooshVortex.ClearFlags(EntityFlags.VISIBLE, true);
				if (m_KawooshCore)
					m_KawooshCore.ClearFlags(EntityFlags.VISIBLE, true);
			}
		}

		bool showHorizon = (m_eState == GC_SG_EGateState.OPEN_OUTGOING || m_eState == GC_SG_EGateState.OPEN_INCOMING || m_eState == GC_SG_EGateState.OPEN_INTERWORLD || (m_eState == GC_SG_EGateState.KAWOOSH && m_fKawooshTimer >= 0.38) || m_eState == GC_SG_EGateState.CLOSING);
		if (showHorizon)
		{
			float scale = 1.0;
			float collapseSpin = 0.0;
			if (m_eState == GC_SG_EGateState.KAWOOSH)
			{
				// Radial Event Horizon emergence from throat behind the erupting Kawoosh (0.38 -> 0.90s)
				float et = Math.Clamp((m_fKawooshTimer - 0.38) / 0.52, 0.0, 1.0);
				float er = Math.Clamp(1.0 - et, 0.0, 1.0);
				if (er > 0.0001)
					scale = 0.15 + 0.85 * (1.0 - Math.Pow(er, 2.2));
				else
					scale = 1.0;
			}
			else if (m_eState == GC_SG_EGateState.CLOSING)
			{
				m_fClosingTimer += timeSlice;
				float ct = Math.Clamp(m_fClosingTimer / CLOSING_DURATION, 0.0, 1.0);
				float rem = Math.Clamp(1.0 - ct, 0.0, 1.0);
				scale = Math.Max(0.03, rem * rem);
				collapseSpin = ct * 220.0;
			}

			// SetEmissiveMultiplier is integer-typed; keep both layers steady at 1 (no <1 truncation to 0 flicker)
			// and keep Z separated beyond the +/-0.04 m mesh ripple amplitude so layers never swap sort order.
			float breathe = 1.0 + 0.012 * Math.Sin(m_fHorizonPulseTime * 1.9) + 0.006 * Math.Cos(m_fHorizonPulseTime * 4.3);
			if (m_EventHorizon)
			{
				m_EventHorizon.SetFlags(EntityFlags.VISIBLE, true);
				float zWave1 = 0.055 + 0.012 * Math.Sin(m_fHorizonPulseTime * 2.4) + 0.005 * Math.Cos(m_fHorizonPulseTime * 4.9);
				SetGateChildTransform(m_EventHorizon, m_fHorizonPulseTime * 9.5 + collapseSpin, zWave1, scale * breathe);
				if (m_EventHorizonMat)
					m_EventHorizonMat.SetEmissiveMultiplier(1);
			}

			if (m_EventHorizon2)
			{
				m_EventHorizon2.SetFlags(EntityFlags.VISIBLE, true);
				float zWave2 = -0.055 - 0.012 * Math.Sin(m_fHorizonPulseTime * 2.1) - 0.005 * Math.Sin(m_fHorizonPulseTime * 3.7);
				SetGateChildTransform(m_EventHorizon2, -m_fHorizonPulseTime * 7.2 - collapseSpin * 1.35, zWave2, scale * (2.0 - breathe));
				if (m_EventHorizon2Mat)
					m_EventHorizon2Mat.SetEmissiveMultiplier(1);
			}
		}
		else
		{
			if (m_EventHorizon)
				m_EventHorizon.ClearFlags(EntityFlags.VISIBLE, true);
			if (m_EventHorizon2)
				m_EventHorizon2.ClearFlags(EntityFlags.VISIBLE, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateIrisVisual(float timeSlice)
	{
		if (!m_IrisEntity)
			return;

		float target = 0.0;
		if (m_bHasIris && m_bIrisClosed)
			target = 1.0;

		float step = timeSlice * 2.2;
		if (m_fIrisCloseProgress < target)
			m_fIrisCloseProgress = Math.Min(target, m_fIrisCloseProgress + step);
		else if (m_fIrisCloseProgress > target)
			m_fIrisCloseProgress = Math.Max(target, m_fIrisCloseProgress - step);

		if (m_fIrisCloseProgress <= 0.02)
		{
			m_IrisEntity.ClearFlags(EntityFlags.VISIBLE, true);
			return;
		}

		m_IrisEntity.SetFlags(EntityFlags.VISIBLE, true);
		float s = 0.10 + 0.90 * m_fIrisCloseProgress;
		float spin = (1.0 - m_fIrisCloseProgress) * 95.0;
		SetGateChildTransform(m_IrisEntity, spin, 0.16, s);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		CacheSlots();
		UpdateRingRotation(timeSlice);
		UpdateChevrons(timeSlice);
		UpdateIrisVisual(timeSlice);

		// Avoid redundant world-matrix updates on hidden horizon/kawoosh when idle
		if (m_eState != GC_SG_EGateState.IDLE)
		{
			UpdateHorizonAndKawoosh(timeSlice);
			UpdateGateLightShimmer();
		}

		UpdateLocalPlayerCrossing();

		if (Replication.IsServer() && m_eState == GC_SG_EGateState.OPEN_OUTGOING)
		{
			m_fServerScanTimer += timeSlice;
			if (m_fServerScanTimer >= 0.06)
			{
				m_fServerScanTimer = 0.0;
				ServerScanNonPlayerTransit();
			}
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
		GC_SG_GateNetworkManager.RegisterGate(this);
		s_fLocalTransitCooldownUntil = 0.0;
		if (m_sLastStatusMessage.IsEmpty())
			m_sLastStatusMessage = "READY";

		CacheSlots();
		UpdateChevrons(0.0);
		UpdateIrisVisual(0.0);
		UpdateHorizonAndKawoosh(0.0);

		// Check if we arrived from an interworld scenario transition
		if (m_bIsDefaultArrivalGate && GameSessionStorage.s_Data.Contains("GC_SG_ARRIVAL_FROM"))
		{
			string fromGate = GameSessionStorage.s_Data["GC_SG_ARRIVAL_FROM"];
			GameSessionStorage.s_Data.Remove("GC_SG_ARRIVAL_FROM");
			Print(string.Format("[GC_SG][INTERWORLD] Arrived at %1 from %2", m_sGateName, fromGate));
			if (!System.IsConsoleApp())
				PlayOneShotSound("SOUND_SG_TRANSIT");
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GC_SG_GateNetworkManager.UnregisterGate(this);
		GetGame().GetCallqueue().Remove(ServerStartNextSpinStep);
		GetGame().GetCallqueue().Remove(ServerLockCurrentChevron);
		GetGame().GetCallqueue().Remove(ServerTryEstablishWormhole);
		GetGame().GetCallqueue().Remove(ServerExecuteKawooshSweep);
		GetGame().GetCallqueue().Remove(ServerFinishKawooshOutgoing);
		GetGame().GetCallqueue().Remove(ServerFinishKawooshIncoming);
		GetGame().GetCallqueue().Remove(ServerRequestShutdown);
		GetGame().GetCallqueue().Remove(ServerFinishClosing);
		GetGame().GetCallqueue().Remove(ServerExecuteInterworldJump);
		GetGame().GetCallqueue().Remove(SpawnKawooshBurstMid);
		GetGame().GetCallqueue().Remove(SpawnKawooshBurstFar);
		GetGame().GetCallqueue().Remove(ClearChevronFlashLight);
		GetGame().GetCallqueue().Remove(ClearIrisSparkLight);
		GetGame().GetCallqueue().Remove(PlayLocalDHDKeySound);

		if (m_bSpinPlaying)
		{
			AudioSystem.TerminateSound(m_hSpinSound);
			m_bSpinPlaying = false;
		}
		if (m_bLoopPlaying)
		{
			AudioSystem.TerminateSound(m_hLoopSound);
			m_bLoopPlaying = false;
		}
		if (m_GateLight)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_GateLight);
			m_GateLight = null;
		}
		if (m_GateLightBack)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_GateLightBack);
			m_GateLightBack = null;
		}
		ClearChevronFlashLight();
		ClearIrisSparkLight();

		super.OnDelete(owner);
	}
}
