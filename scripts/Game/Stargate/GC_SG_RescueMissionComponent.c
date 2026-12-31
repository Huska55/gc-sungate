enum GC_SG_ERescuePhase
{
	DEPLOY = 0,
	RECON_INTEL = 1,
	LOCATE_AND_SECURE = 2,
	EXTRACT = 3,
	COMPLETE = 4
}

[ComponentEditorProps(category: "GameScripted/Stargate", description: "Mission-scoped controller for Riftgate COOP rescue scenarios (zero modded classes).")]
class GC_SG_RescueMissionComponentClass : ScriptComponentClass
{
}

//! Mission-scoped scenario controller supporting 4-phase or 5-phase (optional Recon Intel) rescue operations.
class GC_SG_RescueMissionComponent : ScriptComponent
{
	[Attribute("RIFTGATE OP: GRANITE RECOVERY", UIWidgets.EditBox, "Title displayed on mission objective hints.")]
	protected string m_sMissionTitle;

	[Attribute("ROC Prime", UIWidgets.EditBox, "Name of the home base Riftgate.")]
	protected string m_sHomeGateName;

	[Attribute("R3V-880 Valley Clearing", UIWidgets.EditBox, "Name of the primary off-world insertion Riftgate.")]
	protected string m_sPrimaryOffworldGate;

	[Attribute("R4M-630 Coastal Ridge", UIWidgets.EditBox, "Name of the secondary off-world flanking Riftgate.")]
	protected string m_sSecondaryOffworldGate;

	[Attribute("RG-5", UIWidgets.EditBox, "Callsign of the captured recon team.")]
	protected string m_sCapturedTeamLabel;

	[Attribute("0", UIWidgets.CheckBox, "Require recovering RG-5 telemetry intel before the main holding pen breach phase.")]
	protected bool m_bRequireIntel;

	[Attribute("temple ruins (~250 m from R3V-880)", UIWidgets.EditBox, "Briefing description for the intel site location.")]
	protected string m_sIntelLocationHint;

	[Attribute("hostile outpost (~490 m SSW of R3V-880)", UIWidgets.EditBox, "Briefing description for the captive holding pen location.")]
	protected string m_sCaptiveLocationHint;

	[Attribute("RG5_Captive_1", UIWidgets.EditBox, "Entity name of captive operator 1.")]
	protected string m_sCaptive1;

	[Attribute("RG5_Captive_2", UIWidgets.EditBox, "Entity name of captive operator 2.")]
	protected string m_sCaptive2;

	[Attribute("RG5_Captive_3", UIWidgets.EditBox, "Entity name of captive operator 3.")]
	protected string m_sCaptive3;

	[Attribute("RG5_Captive_4", UIWidgets.EditBox, "Entity name of captive operator 4.")]
	protected string m_sCaptive4;

	[Attribute("1", UIWidgets.Slider, "Unique players required to extract through ROC Prime to complete the op (raise for full COOP).", "1 38 1")]
	protected int m_iRequiredExtractCount;

	[RplProp(onRplName: "OnPhaseChanged")]
	protected int m_iPhase;

	protected static GC_SG_RescueMissionComponent s_Instance;
	protected bool m_bBoundGates;
	protected bool m_bHintRetryQueued;
	protected ref array<IEntity> m_aCaptives = {};
	protected ref array<int> m_aExtractedPlayers = {};

	//------------------------------------------------------------------------------------------------
	static GC_SG_RescueMissionComponent GetInstance()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	int GetPhase()
	{
		return m_iPhase;
	}

	//------------------------------------------------------------------------------------------------
	bool RequiresIntel()
	{
		return m_bRequireIntel;
	}

	//------------------------------------------------------------------------------------------------
	string GetCapturedTeamLabel()
	{
		return m_sCapturedTeamLabel;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		s_Instance = this;

		if (!GetGame().InPlayMode())
			return;

		// Delay so all Riftgates finish registering with GC_SG_GateNetworkManager.
		GetGame().GetCallqueue().CallLater(BindGatesAndInit, 1500, false);
	}

	//------------------------------------------------------------------------------------------------
	void ~GC_SG_RescueMissionComponent()
	{
		if (s_Instance == this)
			s_Instance = null;

		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(BindGatesAndInit);
			GetGame().GetCallqueue().Remove(RetryShowPhaseHint);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BindGatesAndInit()
	{
		if (!GetGame() || !GetGame().InPlayMode())
			return;

		if (Replication.IsServer() && !m_bBoundGates)
		{
			m_bBoundGates = true;

			BindGate(m_sHomeGateName);
			BindGate(m_sPrimaryOffworldGate);
			BindGate(m_sSecondaryOffworldGate);

			InitCaptives();
			Print(string.Format("[GC_SG_RescueMission] Initialized title='%1' phase=%2 requireIntel=%3 captives=%4 home=%5", m_sMissionTitle, m_iPhase, m_bRequireIntel, m_aCaptives.Count(), m_sHomeGateName), LogLevel.NORMAL);
		}

		if (!ShowPhaseHint(m_iPhase) && !m_bHintRetryQueued)
		{
			m_bHintRetryQueued = true;
			GetGame().GetCallqueue().CallLater(RetryShowPhaseHint, 3000, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RetryShowPhaseHint()
	{
		m_bHintRetryQueued = false;
		ShowPhaseHint(m_iPhase);
	}

	//------------------------------------------------------------------------------------------------
	protected void NotifyLobbyFlag(string flagName)
	{
		if (!Replication.IsServer() || flagName.IsEmpty())
			return;

		GC_LobbyManager lobby = GC_LobbyManager.GetManager();
		if (lobby)
			lobby.CallFlag(flagName);
	}

	//------------------------------------------------------------------------------------------------
	protected void BindGate(string gateName)
	{
		if (gateName.IsEmpty())
			return;

		GC_SG_StargateComponent gate = GC_SG_GateNetworkManager.FindGateByName(gateName);
		if (!gate)
		{
			Print(string.Format("[GC_SG_RescueMission] WARNING: Gate '%1' not found!", gateName), LogLevel.WARNING);
			return;
		}

		gate.GetOnPlayerTransited().Insert(OnGatePlayerTransited);
		Print(string.Format("[GC_SG_RescueMission] Bound transit listener on '%1' (%2)", gateName, gate.GetGateAddress()), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void InitCaptives()
	{
		m_aCaptives.Clear();
		TryRegisterCaptive(m_sCaptive1);
		TryRegisterCaptive(m_sCaptive2);
		TryRegisterCaptive(m_sCaptive3);
		TryRegisterCaptive(m_sCaptive4);
	}

	//------------------------------------------------------------------------------------------------
	protected void TryRegisterCaptive(string entName)
	{
		if (entName.IsEmpty() || !GetGame().GetWorld())
			return;

		IEntity ent = GetGame().GetWorld().FindEntityByName(entName);
		if (!ent)
		{
			Print(string.Format("[GC_SG_RescueMission] WARNING: Captive '%1' not found!", entName), LogLevel.WARNING);
			return;
		}

		m_aCaptives.Insert(ent);

		// Keep captive RG-5 operators safe & non-combatant until secured by players.
		AIControlComponent aiCtrl = AIControlComponent.Cast(ent.FindComponent(AIControlComponent));
		if (aiCtrl)
			aiCtrl.DeactivateAI();

		DamageManagerComponent dmg = DamageManagerComponent.Cast(ent.FindComponent(DamageManagerComponent));
		if (dmg)
			dmg.EnableDamageHandling(false);

		FactionAffiliationComponent fac = FactionAffiliationComponent.Cast(ent.FindComponent(FactionAffiliationComponent));
		if (fac)
			fac.SetAffiliatedFactionByKey("");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnGatePlayerTransited(GC_SG_StargateComponent originGate, GC_SG_StargateComponent destGate, int playerId)
	{
		if (!Replication.IsServer() || !originGate || !destGate)
			return;

		string originName = originGate.GetGateName();
		string destName = destGate.GetGateName();

		if (m_iPhase == GC_SG_ERescuePhase.DEPLOY && originName == m_sHomeGateName && destName != m_sHomeGateName)
		{
			if (m_bRequireIntel)
				SetPhase(GC_SG_ERescuePhase.RECON_INTEL);
			else
				SetPhase(GC_SG_ERescuePhase.LOCATE_AND_SECURE);

			Print(string.Format("[GC_SG_RescueMission] Player %1 deployed to %2 -> phase=%3", playerId, destName, m_iPhase), LogLevel.NORMAL);
		}
		else if (m_iPhase == GC_SG_ERescuePhase.EXTRACT && destName == m_sHomeGateName)
		{
			if (!m_aExtractedPlayers.Contains(playerId))
				m_aExtractedPlayers.Insert(playerId);

			int required = Math.Max(1, m_iRequiredExtractCount);
			if (m_aExtractedPlayers.Count() >= required)
			{
				SetPhase(GC_SG_ERescuePhase.COMPLETE);
				NotifyLobbyFlag("rg5_extracted");
				Print(string.Format("[GC_SG_RescueMission] Player %1 extracted (%2/%3) to %4 -> COMPLETE", playerId, m_aExtractedPlayers.Count(), required, destName), LogLevel.NORMAL);
			}
			else
			{
				Print(string.Format("[GC_SG_RescueMission] Player %1 extracted (%2/%3) to %4 — holding for remaining teams", playerId, m_aExtractedPlayers.Count(), required, destName), LogLevel.NORMAL);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void ServerRecoverIntel(IEntity userEntity)
	{
		if (!Replication.IsServer())
			return;

		if (m_iPhase >= GC_SG_ERescuePhase.LOCATE_AND_SECURE)
			return;

		SetPhase(GC_SG_ERescuePhase.LOCATE_AND_SECURE);
		NotifyLobbyFlag("intel_recovered");
		Print(string.Format("[GC_SG_RescueMission] %1 telemetry intel recovered -> LOCATE_AND_SECURE", m_sCapturedTeamLabel), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	void ServerSecureCapturedTeam(IEntity userEntity)
	{
		if (!Replication.IsServer())
			return;

		if (m_iPhase >= GC_SG_ERescuePhase.EXTRACT)
			return;

		foreach (IEntity captive : m_aCaptives)
		{
			if (!captive)
				continue;

			FactionAffiliationComponent fac = FactionAffiliationComponent.Cast(captive.FindComponent(FactionAffiliationComponent));
			if (fac)
				fac.SetAffiliatedFactionByKey("US");

			DamageManagerComponent dmg = DamageManagerComponent.Cast(captive.FindComponent(DamageManagerComponent));
			if (dmg)
				dmg.EnableDamageHandling(true);

			AIControlComponent aiCtrl = AIControlComponent.Cast(captive.FindComponent(AIControlComponent));
			if (aiCtrl)
				aiCtrl.ActivateAI(true);
		}

		SetPhase(GC_SG_ERescuePhase.EXTRACT);
		NotifyLobbyFlag("rg5_secured");
		Print(string.Format("[GC_SG_RescueMission] %1 secured -> EXTRACT phase", m_sCapturedTeamLabel), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetPhase(int newPhase)
	{
		if (m_iPhase == newPhase)
			return;

		m_iPhase = newPhase;
		Replication.BumpMe();
		ShowPhaseHint(m_iPhase);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPhaseChanged()
	{
		ShowPhaseHint(m_iPhase);
	}

	//------------------------------------------------------------------------------------------------
	protected bool ShowPhaseHint(int phase)
	{
		if (System.IsConsoleApp())
			return true;

		SCR_HintManagerComponent hintMgr = SCR_HintManagerComponent.GetInstance();
		if (!hintMgr)
			return false;

		string title = m_sMissionTitle;
		if (title.IsEmpty())
			title = "RIFTGATE OP";

		string text = "";
		switch (phase)
		{
			case GC_SG_ERescuePhase.DEPLOY:
				if (m_bRequireIntel)
					text = string.Format("Phase 1 — Assemble at Granite Peak Complex (Level 28). Optional: launch the Recon Drone on the ramp to scout. Dial %1 (26-06-14-31-11-29) or flank via %2 (04-17-22-09-35-13).", m_sPrimaryOffworldGate, m_sSecondaryOffworldGate);
				else
					text = string.Format("Phase 1 — Assemble at Granite Peak Complex (Level 28). Dial %1 (26-06-14-31-11-29) or flank via %2 (04-17-22-09-35-13) and transit off-world.", m_sPrimaryOffworldGate, m_sSecondaryOffworldGate);
				break;
			case GC_SG_ERescuePhase.RECON_INTEL:
				text = string.Format("Phase 2 — Clear outer patrols and recover %1's lost telemetry case at the %2 to locate their holding pen.", m_sCapturedTeamLabel, m_sIntelLocationHint);
				break;
			case GC_SG_ERescuePhase.LOCATE_AND_SECURE:
				text = string.Format("Objective — Locate missing team %1 at the %2. Neutralize guards and secure %1 at their comms pack.", m_sCapturedTeamLabel, m_sCaptiveLocationHint);
				break;
			case GC_SG_ERescuePhase.EXTRACT:
				text = string.Format("Extract — %1 secured! Return to an off-world Riftgate, dial %2 (01-05-12-19-27-34), and extract through the Riftgate.", m_sCapturedTeamLabel, m_sHomeGateName);
				break;
			case GC_SG_ERescuePhase.COMPLETE:
				text = string.Format("MISSION ACCOMPLISHED — %1 extraction confirmed at %2. Stand by for debrief in Granite Peak Complex.", m_sCapturedTeamLabel, m_sHomeGateName);
				break;
		}

		if (!text.IsEmpty())
			return hintMgr.ShowCustom(text, title, 18.0, false);

		return false;
	}
}

//! UserAction on RG-5's lost telemetry case to advance from RECON_INTEL to LOCATE_AND_SECURE.
class GC_SG_RecoverIntelAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_RescueMissionComponent mission = GC_SG_RescueMissionComponent.GetInstance();
		if (!mission || !mission.RequiresIntel())
			return false;

		return mission.GetPhase() < GC_SG_ERescuePhase.LOCATE_AND_SECURE;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_RescueMissionComponent mission = GC_SG_RescueMissionComponent.GetInstance();
		if (!mission)
			return;

		if (Replication.IsServer())
			mission.ServerRecoverIntel(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_RescueMissionComponent mission = GC_SG_RescueMissionComponent.GetInstance();
		string label = "RG-5";
		if (mission && !mission.GetCapturedTeamLabel().IsEmpty())
			label = mission.GetCapturedTeamLabel();

		outName = string.Format("Recover %1 Telemetry Intel", label);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}

//! UserAction on the RG-5 comms pack / rescue beacon to secure the captured team and trigger Extraction.
class GC_SG_RescueTeamAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		GC_SG_RescueMissionComponent mission = GC_SG_RescueMissionComponent.GetInstance();
		if (!mission)
			return false;

		return mission.GetPhase() < GC_SG_ERescuePhase.EXTRACT;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		GC_SG_RescueMissionComponent mission = GC_SG_RescueMissionComponent.GetInstance();
		if (!mission)
			return;

		if (Replication.IsServer())
			mission.ServerSecureCapturedTeam(pUserEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		GC_SG_RescueMissionComponent mission = GC_SG_RescueMissionComponent.GetInstance();
		string label = "RG-5";
		if (mission && !mission.GetCapturedTeamLabel().IsEmpty())
			label = mission.GetCapturedTeamLabel();

		outName = string.Format("Secure & Rally Captured %1 Team", label);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return false;
	}
}
