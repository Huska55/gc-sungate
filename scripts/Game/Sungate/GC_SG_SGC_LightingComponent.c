[ComponentEditorProps(category: "GameScripted/Sungate", description: "Manages cinematic multi-zone SGC Level 28/27 interior lighting and red/amber klaxon alert beacons synced to the SGC Sungate state.")]
class GC_SG_SGC_LightingComponentClass : ScriptComponentClass
{
}

//! Spawns focused multi-zone lighting across Gate Silo, Control Room, Level 27 Briefing & Commander's Office, Armory, Infirmary, Staging, Self-Destruct Alcove, Stairwells, and Main Elevator Lobby.
class GC_SG_SGC_LightingComponent : ScriptComponent
{
	[Attribute("SGC Prime", UIWidgets.EditBox, "Name of the Sungate inside this SGC facility for klaxon alerts.")]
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
	protected GC_SG_SungateComponent m_LinkedGate;
	protected GC_SG_FacilitySecurityComponent m_FacilitySecurity;
	protected float m_fKlaxonTimer;
	protected float m_fKlaxonSoundTimer;
	protected bool m_bAlertActive;
	protected bool m_bKlaxonsVisible;
	protected bool m_bAmberVisible;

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
		AddLight(owner, Vector(0.0, 13.8, -6.1), Color.FromRGBA(162, 184, 212, 255), 18.0, 2.3);
		AddLight(owner, Vector(0.0, 7.6, -5.8), Color.FromRGBA(218, 228, 240, 255), 18.0, 3.7);
		AddLight(owner, Vector(0.0, 5.2, 0.8), Color.FromRGBA(232, 222, 204, 255), 15.0, 3.0);
		AddLight(owner, Vector(-13.8, 5.0, -4.8), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.5);
		AddLight(owner, Vector(13.8, 5.0, -4.8), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.5);
		AddLight(owner, Vector(-13.8, 5.0, 2.0), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.4);
		AddLight(owner, Vector(13.8, 5.0, 2.0), Color.FromRGBA(224, 216, 198, 255), 12.0, 2.4);

		// === Level 28.5 Control Room (cool cyan/slate console glow) ===
		AddLight(owner, Vector(-3.4, 6.4, 12.0), Color.FromRGBA(145, 206, 245, 255), 11.5, 2.9);
		AddLight(owner, Vector(3.4, 6.4, 12.0), Color.FromRGBA(145, 206, 245, 255), 11.5, 2.9);

		// === Level 27 Briefing Room (warm 3600K command glow visible behind upper glass!) ===
		AddLight(owner, Vector(2.6, 10.2, 13.8), Color.FromRGBA(255, 210, 148, 255), 14.0, 3.8);
		AddLight(owner, Vector(7.0, 9.8, 13.8), Color.FromRGBA(240, 204, 158, 255), 10.0, 2.8);

		// === Level 27 Base Commander's Office (warm executive lamp feel) ===
		AddLight(owner, Vector(-7.0, 9.8, 13.0), Color.FromRGBA(255, 200, 138, 255), 11.0, 3.5);

		// === Level 27 Rear Gallery ===
		AddLight(owner, Vector(0.0, 10.0, 21.8), Color.FromRGBA(222, 224, 228, 255), 12.0, 2.6);

		// === Center Blast Passage & Self-Destruct Alcove ===
		AddLight(owner, Vector(0.0, 2.8, 12.8), Color.FromRGBA(232, 214, 182, 255), 10.0, 2.7);
		AddLight(owner, Vector(6.8, 2.8, 12.8), Color.FromRGBA(255, 164, 122, 255), 9.0, 2.5);

		// === Ground Corridors & Dual Stairwells ===
		AddLight(owner, Vector(11.9, 2.9, 12.8), Color.FromRGBA(222, 214, 196, 255), 10.0, 2.5);
		AddLight(owner, Vector(-11.9, 2.9, 12.8), Color.FromRGBA(222, 214, 196, 255), 10.0, 2.5);
		AddLight(owner, Vector(-15.0, 5.2, 12.0), Color.FromRGBA(226, 218, 202, 255), 9.5, 2.5);
		AddLight(owner, Vector(15.0, 5.2, 12.0), Color.FromRGBA(226, 218, 202, 255), 9.5, 2.5);

		// === West Armory & Munitions Room ===
		AddLight(owner, Vector(-12.2, 3.6, 21.5), Color.FromRGBA(232, 226, 210, 255), 12.0, 3.1);

		// === Center Staging & Locker Ready Room ===
		AddLight(owner, Vector(-3.6, 3.6, 21.5), Color.FromRGBA(226, 222, 212, 255), 13.0, 2.9);
		AddLight(owner, Vector(3.6, 3.6, 21.5), Color.FromRGBA(226, 222, 212, 255), 13.0, 2.9);

		// === East Infirmary / Medical Bay (crisp clinical 5500K cool-white) ===
		AddLight(owner, Vector(12.4, 3.5, 21.4), Color.FromRGBA(224, 242, 255, 255), 12.5, 3.6);

		// === North Main Elevator Lobby & Security Checkpoint ===
		AddLight(owner, Vector(-6.0, 3.6, 29.2), Color.FromRGBA(224, 222, 214, 255), 12.0, 2.8);
		AddLight(owner, Vector(6.0, 3.6, 29.2), Color.FromRGBA(224, 222, 214, 255), 12.0, 2.8);

		// Pre-spawn persistent klaxon beacons (hidden until alert)
		m_KlaxonLeft = CreateFacilityLight(owner, Vector(-9.5, 6.2, -9.2), Color.FromRGBA(255, 56, 18, 255), 15.0, 4.5);
		m_KlaxonRight = CreateFacilityLight(owner, Vector(9.5, 6.2, -9.2), Color.FromRGBA(255, 56, 18, 255), 15.0, 4.5);
		m_KlaxonAssembly = CreateFacilityLight(owner, Vector(0.0, 3.1, 17.6), Color.FromRGBA(255, 56, 18, 255), 12.0, 4.0);
		m_KlaxonControl = CreateFacilityLight(owner, Vector(0.0, 6.6, 10.6), Color.FromRGBA(255, 42, 18, 255), 11.0, 3.8);
		m_KlaxonBriefing = CreateFacilityLight(owner, Vector(1.8, 10.4, 13.8), Color.FromRGBA(255, 46, 18, 255), 11.0, 3.8);
		m_KlaxonLobby = CreateFacilityLight(owner, Vector(0.0, 3.2, 29.5), Color.FromRGBA(255, 46, 18, 255), 12.0, 3.8);
		m_AmberLeft = CreateFacilityLight(owner, Vector(-9.5, 6.2, -9.2), Color.FromRGBA(255, 168, 32, 255), 15.0, 3.9);
		m_AmberRight = CreateFacilityLight(owner, Vector(9.5, 6.2, -9.2), Color.FromRGBA(255, 168, 32, 255), 15.0, 3.9);
		m_bKlaxonsVisible = true;
		m_bAmberVisible = true;
		SetKlaxonsVisible(false);
		SetAmberVisible(false);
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
		foreach (LightEntity light : m_aStaticLights)
		{
			if (light)
				SCR_EntityHelper.DeleteEntityAndChildren(light);
		}
		m_aStaticLights.Clear();
		super.OnDelete(owner);
	}
}
