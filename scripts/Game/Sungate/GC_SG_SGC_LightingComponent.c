[ComponentEditorProps(category: "GameScripted/Sungate", description: "Manages cinematic multi-zone SGC Level 28/27 interior lighting, dynamic wormhole bounce, blast-door status indicators, and red/amber klaxon alert beacons.")]
class GC_SG_SGC_LightingComponentClass : ScriptComponentClass
{
}

//! Spawns balanced multi-zone lighting across Gate Silo, Control Room, Level 27 Briefing & Commander's Office, Armory, Infirmary, Staging, Self-Destruct Vault, Stairwells, and Main Elevator Lobby.
class GC_SG_SGC_LightingComponent : ScriptComponent
{
	[Attribute("SGC Prime", UIWidgets.EditBox, "Name of the Sungate inside this SGC facility for klaxon and wormhole bounce alerts.")]
	protected string m_sLinkedGateName;

	protected ref array<LightEntity> m_aStaticLights = {};
	protected LightEntity m_KlaxonLeft;
	protected LightEntity m_KlaxonRight;
	protected LightEntity m_KlaxonAssembly;
	protected LightEntity m_KlaxonControl;
	protected LightEntity m_KlaxonBriefing;
	protected LightEntity m_KlaxonLobby;
	protected LightEntity m_AmberLeft;
	protected LightEntity m_AmberRight;
	protected LightEntity m_WormholeBounceGate;
	protected LightEntity m_WormholeBounceCtrl;
	protected ref array<LightEntity> m_aDoorGreenLights = {};
	protected ref array<LightEntity> m_aDoorRedLights = {};
	protected GC_SG_SungateComponent m_LinkedGate;
	protected GC_SG_FacilitySecurityComponent m_FacilitySecurity;
	protected float m_fKlaxonTimer;
	protected float m_fKlaxonSoundTimer;
	protected float m_fWormholeTimer;
	protected bool m_bAlertActive;
	protected bool m_bKlaxonsVisible;
	protected bool m_bAmberVisible;
	protected bool m_bWormholeVisible;
	protected bool m_bDoorStateCached;
	protected bool m_bLastDoorsSealed;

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
		if (System.IsConsoleApp())
			return;

		SpawnStaticLights(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected LightEntity CreateFacilityLight(IEntity owner, vector localPos, Color color, float radius, float ev)
	{
		vector worldPos = owner.CoordToParent(localPos);
		LightEntity light = LightEntity.CreateLight(LightType.POINT, 0, radius, color, ev, worldPos, vector.Zero);
		if (light)
			owner.AddChild(light, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);

		return light;
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLight(IEntity owner, vector localPos, Color color, float radius, float ev)
	{
		LightEntity l = CreateFacilityLight(owner, localPos, color, radius, ev);
		if (l)
			m_aStaticLights.Insert(l);
	}

	//------------------------------------------------------------------------------------------------
	protected void SpawnStaticLights(IEntity owner)
	{
		// === Embarkation Room / Gate Silo (moody upper silo + crisp focused gate/ramp pools) ===
		AddLight(owner, Vector(0.0, 14.0, -6.1), Color.FromRGBA(146, 174, 212, 255), 18.0, 2.5);
		AddLight(owner, Vector(0.0, 11.4, -6.1), Color.FromRGBA(168, 196, 228, 255), 14.0, 2.3);
		AddLight(owner, Vector(0.0, 7.6, -5.8), Color.FromRGBA(218, 228, 240, 255), 18.0, 3.6);
		AddLight(owner, Vector(0.0, 5.2, 0.8), Color.FromRGBA(232, 222, 204, 255), 15.0, 2.9);
		AddLight(owner, Vector(-13.8, 5.0, -4.8), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.4);
		AddLight(owner, Vector(13.8, 5.0, -4.8), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.4);
		AddLight(owner, Vector(-13.8, 5.0, 2.0), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.3);
		AddLight(owner, Vector(13.8, 5.0, 2.0), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.3);

		// === Level 28.5 Control Room (pushed forward Z=10.6 EV 2.4 to kill back-wall screen glare!) ===
		AddLight(owner, Vector(-4.4, 6.2, 10.6), Color.FromRGBA(145, 206, 245, 255), 10.5, 2.4);
		AddLight(owner, Vector(0.0, 6.2, 10.6), Color.FromRGBA(158, 214, 248, 255), 9.5, 2.3);
		AddLight(owner, Vector(4.4, 6.2, 10.6), Color.FromRGBA(145, 206, 245, 255), 10.5, 2.4);

		// === Level 27 Briefing Room (balanced warm 3500K command glow over satin-matte walnut table) ===
		AddLight(owner, Vector(2.6, 10.1, 13.8), Color.FromRGBA(255, 206, 144, 255), 13.5, 3.3);
		AddLight(owner, Vector(7.0, 9.7, 13.8), Color.FromRGBA(238, 198, 152, 255), 9.5, 2.4);

		// === Level 27 Base Commander's Office (warm executive lamp + desk pool) ===
		AddLight(owner, Vector(-7.0, 9.8, 13.2), Color.FromRGBA(255, 200, 138, 255), 10.5, 3.2);
		AddLight(owner, Vector(-7.0, 8.9, 12.8), Color.FromRGBA(255, 216, 168, 255), 5.5, 2.5);

		// === Level 27 Rear Gallery ===
		AddLight(owner, Vector(0.0, 10.0, 21.8), Color.FromRGBA(222, 224, 228, 255), 12.0, 2.5);

		// === Center Blast Passage & Hardened Self-Destruct Vault ===
		AddLight(owner, Vector(0.0, 2.8, 12.8), Color.FromRGBA(232, 214, 182, 255), 10.0, 2.6);
		AddLight(owner, Vector(6.8, 2.8, 12.4), Color.FromRGBA(255, 92, 68, 255), 8.5, 2.8);

		// === Ground Corridors & Dual Stairwells ===
		AddLight(owner, Vector(11.9, 2.9, 12.8), Color.FromRGBA(222, 214, 196, 255), 10.0, 2.5);
		AddLight(owner, Vector(-11.9, 2.9, 12.8), Color.FromRGBA(222, 214, 196, 255), 10.0, 2.5);
		AddLight(owner, Vector(-15.0, 5.2, 12.0), Color.FromRGBA(226, 218, 202, 255), 9.5, 2.5);
		AddLight(owner, Vector(15.0, 5.2, 12.0), Color.FromRGBA(226, 218, 202, 255), 9.5, 2.5);

		// === West Armory & Munitions Room ===
		AddLight(owner, Vector(-12.2, 3.5, 21.5), Color.FromRGBA(232, 226, 210, 255), 12.0, 3.0);

		// === Center Staging & Locker Ready Room ===
		AddLight(owner, Vector(-3.6, 3.5, 21.5), Color.FromRGBA(226, 222, 212, 255), 12.5, 2.7);
		AddLight(owner, Vector(3.6, 3.5, 21.5), Color.FromRGBA(226, 222, 212, 255), 12.5, 2.7);

		// === East Infirmary / Medical Bay (crisp clinical 5500K cool-white) ===
		AddLight(owner, Vector(11.2, 3.5, 20.0), Color.FromRGBA(224, 242, 255, 255), 11.0, 3.3);
		AddLight(owner, Vector(14.4, 3.5, 22.8), Color.FromRGBA(224, 242, 255, 255), 10.5, 3.2);

		// === North Main Elevator Lobby & Security Checkpoint ===
		AddLight(owner, Vector(-6.0, 3.5, 29.2), Color.FromRGBA(224, 222, 214, 255), 11.5, 2.7);
		AddLight(owner, Vector(6.0, 3.5, 29.2), Color.FromRGBA(224, 222, 214, 255), 11.5, 2.7);
		AddLight(owner, Vector(-10.8, 3.0, 29.0), Color.FromRGBA(240, 228, 198, 255), 7.5, 2.5);

		// === Dynamic Wormhole Bounce Lights (#22 — off until SGC Prime opens!) ===
		m_WormholeBounceGate = CreateFacilityLight(owner, Vector(0.0, 3.6, -4.5), Color.FromRGBA(56, 178, 255, 255), 16.5, 3.2);
		m_WormholeBounceCtrl = CreateFacilityLight(owner, Vector(0.0, 5.4, 9.8), Color.FromRGBA(72, 192, 255, 255), 9.0, 2.1);
		m_bWormholeVisible = true;
		SetWormholeBounceVisible(false);

		// === Dynamic Blast-Door Lockdown Status Indicators (#23 — Green=Open, Red=Sealed) ===
		array<vector> doorPts = {
			Vector(0.0, 3.45, 8.15),
			Vector(-12.35, 3.45, 8.15),
			Vector(12.35, 3.45, 8.15)
		};
		foreach (vector pt : doorPts)
		{
			LightEntity gl = CreateFacilityLight(owner, pt, Color.FromRGBA(58, 240, 128, 255), 4.8, 2.4);
			LightEntity rl = CreateFacilityLight(owner, pt, Color.FromRGBA(255, 52, 42, 255), 5.2, 2.8);
			if (gl) m_aDoorGreenLights.Insert(gl);
			if (rl) m_aDoorRedLights.Insert(rl);
		}
		m_bDoorStateCached = false;
		ApplyDoorIndicatorLights(false);

		// === Pre-spawn persistent klaxon beacons (hidden until alert) ===
		m_KlaxonLeft = CreateFacilityLight(owner, Vector(-8.1, 6.2, -11.5), Color.FromRGBA(255, 56, 18, 255), 15.0, 4.5);
		m_KlaxonRight = CreateFacilityLight(owner, Vector(8.1, 6.2, -11.5), Color.FromRGBA(255, 56, 18, 255), 15.0, 4.5);
		m_KlaxonAssembly = CreateFacilityLight(owner, Vector(0.0, 3.2, 17.6), Color.FromRGBA(255, 56, 18, 255), 12.0, 4.0);
		m_KlaxonControl = CreateFacilityLight(owner, Vector(0.0, 6.5, 9.5), Color.FromRGBA(255, 42, 18, 255), 11.0, 3.8);
		m_KlaxonBriefing = CreateFacilityLight(owner, Vector(2.6, 10.4, 19.4), Color.FromRGBA(255, 46, 18, 255), 11.0, 3.8);
		m_KlaxonLobby = CreateFacilityLight(owner, Vector(0.0, 3.2, 29.5), Color.FromRGBA(255, 46, 18, 255), 12.0, 3.8);
		m_AmberLeft = CreateFacilityLight(owner, Vector(-8.1, 6.2, -11.5), Color.FromRGBA(255, 168, 32, 255), 15.0, 3.9);
		m_AmberRight = CreateFacilityLight(owner, Vector(8.1, 6.2, -11.5), Color.FromRGBA(255, 168, 32, 255), 15.0, 3.9);
		m_bKlaxonsVisible = true;
		m_bAmberVisible = true;
		SetKlaxonsVisible(false);
		SetAmberVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetWormholeBounceVisible(bool visible)
	{
		if (m_bWormholeVisible == visible)
			return;

		m_bWormholeVisible = visible;
		if (visible)
		{
			if (m_WormholeBounceGate) m_WormholeBounceGate.SetFlags(EntityFlags.VISIBLE, false);
			if (m_WormholeBounceCtrl) m_WormholeBounceCtrl.SetFlags(EntityFlags.VISIBLE, false);
		}
		else
		{
			if (m_WormholeBounceGate) m_WormholeBounceGate.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_WormholeBounceCtrl) m_WormholeBounceCtrl.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyDoorIndicatorLights(bool isSealed)
	{
		if (m_bDoorStateCached && m_bLastDoorsSealed == isSealed)
			return;

		m_bDoorStateCached = true;
		m_bLastDoorsSealed = isSealed;
		foreach (LightEntity gl : m_aDoorGreenLights)
		{
			if (!gl) continue;
			if (isSealed) gl.ClearFlags(EntityFlags.VISIBLE, false);
			else gl.SetFlags(EntityFlags.VISIBLE, false);
		}
		foreach (LightEntity rl : m_aDoorRedLights)
		{
			if (!rl) continue;
			if (isSealed) rl.SetFlags(EntityFlags.VISIBLE, false);
			else rl.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetAmberVisible(bool visible)
	{
		if (m_bAmberVisible == visible)
			return;

		m_bAmberVisible = visible;
		if (visible)
		{
			if (m_AmberLeft) m_AmberLeft.SetFlags(EntityFlags.VISIBLE, false);
			if (m_AmberRight) m_AmberRight.SetFlags(EntityFlags.VISIBLE, false);
		}
		else
		{
			if (m_AmberLeft) m_AmberLeft.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_AmberRight) m_AmberRight.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SetKlaxonsVisible(bool visible)
	{
		if (m_bKlaxonsVisible == visible)
			return;

		m_bKlaxonsVisible = visible;
		if (visible)
		{
			if (m_KlaxonLeft) m_KlaxonLeft.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonRight) m_KlaxonRight.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonAssembly) m_KlaxonAssembly.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonControl) m_KlaxonControl.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonBriefing) m_KlaxonBriefing.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonLobby) m_KlaxonLobby.SetFlags(EntityFlags.VISIBLE, false);
		}
		else
		{
			if (m_KlaxonLeft) m_KlaxonLeft.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonRight) m_KlaxonRight.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonAssembly) m_KlaxonAssembly.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonControl) m_KlaxonControl.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonBriefing) m_KlaxonBriefing.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonLobby) m_KlaxonLobby.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (System.IsConsoleApp())
			return;

		if (!m_LinkedGate && !m_sLinkedGateName.IsEmpty())
			m_LinkedGate = GC_SG_GateNetworkManager.FindGateByName(m_sLinkedGateName);

		if (!m_FacilitySecurity)
			m_FacilitySecurity = GC_SG_FacilitySecurityComponent.Cast(owner.FindComponent(GC_SG_FacilitySecurityComponent));

		// Update blast-door green/red status indicators (#23)
		if (m_FacilitySecurity)
			ApplyDoorIndicatorLights(m_FacilitySecurity.AreBlastDoorsSealed());

		// Update dynamic cyan wormhole bounce shimmer (#22)
		bool wormholeOpen = false;
		if (m_LinkedGate)
		{
			GC_SG_EGateState gst = m_LinkedGate.GetGateState();
			wormholeOpen = (gst == GC_SG_EGateState.KAWOOSH || gst == GC_SG_EGateState.OPEN_OUTGOING || gst == GC_SG_EGateState.OPEN_INCOMING);
		}
		SetWormholeBounceVisible(wormholeOpen);
		if (wormholeOpen && m_WormholeBounceGate)
		{
			m_fWormholeTimer += timeSlice;
			float shimmer = 3.0 + 0.45 * Math.Sin(m_fWormholeTimer * 6.5) + 0.20 * Math.Sin(m_fWormholeTimer * 13.7);
			m_WormholeBounceGate.SetColor(Color.FromRGBA(56, 178, 255, 255), shimmer);
			if (m_WormholeBounceCtrl)
				m_WormholeBounceCtrl.SetColor(Color.FromRGBA(72, 192, 255, 255), 1.9 + 0.25 * Math.Sin(m_fWormholeTimer * 5.2));
		}

		bool wantRed = false;
		bool wantAmber = false;
		bool facilityRed = false;
		if (m_FacilitySecurity)
		{
			if (m_FacilitySecurity.IsSelfDestructArmed() || m_FacilitySecurity.GetAlertLevel() == GC_SG_EAlertLevel.RED_ALERT)
			{
				wantRed = true;
				facilityRed = true;
			}
			else if (m_FacilitySecurity.GetAlertLevel() == GC_SG_EAlertLevel.STANDBY_AMBER)
			{
				wantAmber = true;
			}
		}

		if (!wantRed && m_LinkedGate)
		{
			GC_SG_EGateState st = m_LinkedGate.GetGateState();
			wantRed = (st == GC_SG_EGateState.DIALING || st == GC_SG_EGateState.KAWOOSH || st == GC_SG_EGateState.OPEN_INCOMING);
		}

		if (!wantRed && !wantAmber)
		{
			if (m_bAlertActive)
			{
				SetKlaxonsVisible(false);
				SetAmberVisible(false);
				m_bAlertActive = false;
			}
			m_fKlaxonSoundTimer = 0.0;
			return;
		}

		m_bAlertActive = true;
		m_fKlaxonTimer += timeSlice;
		if (wantRed)
		{
			SetAmberVisible(false);
			float freq = 5.2;
			if (facilityRed)
				freq = 7.5;
			SetKlaxonsVisible(Math.Sin(m_fKlaxonTimer * freq) > 0.0);
			if (facilityRed)
			{
				m_fKlaxonSoundTimer += timeSlice;
				if (m_fKlaxonSoundTimer >= 3.2)
				{
					m_fKlaxonSoundTimer = 0.0;
					vector mat[4];
					owner.GetWorldTransform(mat);
					mat[3] = owner.CoordToParent(Vector(0.0, 6.2, 0.0));
					AudioSystem.PlayEvent("{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp", "SOUND_SG_DIAL_FAIL", mat);
				}
			}
		}
		else
		{
			SetKlaxonsVisible(false);
			SetAmberVisible(Math.Sin(m_fKlaxonTimer * 3.0) > 0.0);
			m_fKlaxonSoundTimer = 0.0;
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_KlaxonLeft) { SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonLeft); m_KlaxonLeft = null; }
		if (m_KlaxonRight) { SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonRight); m_KlaxonRight = null; }
		if (m_KlaxonAssembly) { SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonAssembly); m_KlaxonAssembly = null; }
		if (m_KlaxonControl) { SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonControl); m_KlaxonControl = null; }
		if (m_KlaxonBriefing) { SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonBriefing); m_KlaxonBriefing = null; }
		if (m_KlaxonLobby) { SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonLobby); m_KlaxonLobby = null; }
		if (m_AmberLeft) { SCR_EntityHelper.DeleteEntityAndChildren(m_AmberLeft); m_AmberLeft = null; }
		if (m_AmberRight) { SCR_EntityHelper.DeleteEntityAndChildren(m_AmberRight); m_AmberRight = null; }
		if (m_WormholeBounceGate) { SCR_EntityHelper.DeleteEntityAndChildren(m_WormholeBounceGate); m_WormholeBounceGate = null; }
		if (m_WormholeBounceCtrl) { SCR_EntityHelper.DeleteEntityAndChildren(m_WormholeBounceCtrl); m_WormholeBounceCtrl = null; }
		foreach (LightEntity gl : m_aDoorGreenLights)
		{
			if (gl) SCR_EntityHelper.DeleteEntityAndChildren(gl);
		}
		m_aDoorGreenLights.Clear();
		foreach (LightEntity rl : m_aDoorRedLights)
		{
			if (rl) SCR_EntityHelper.DeleteEntityAndChildren(rl);
		}
		m_aDoorRedLights.Clear();
		foreach (LightEntity light : m_aStaticLights)
		{
			if (light) SCR_EntityHelper.DeleteEntityAndChildren(light);
		}
		m_aStaticLights.Clear();
		super.OnDelete(owner);
	}
}
