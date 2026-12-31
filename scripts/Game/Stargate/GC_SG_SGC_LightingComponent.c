[ComponentEditorProps(category: "GameScripted/Stargate", description: "Manages ROC interior lighting and red/amber klaxon alert beacons synced to the ROC Riftgate state.")]
class GC_SG_SGC_LightingComponentClass : ScriptComponentClass
{
}

//! Spawns moody Gateroom, Control Room, and Staging Bay lighting plus reactive klaxon beacons.
class GC_SG_SGC_LightingComponent : ScriptComponent
{
	[Attribute("ROC Prime", UIWidgets.EditBox, "Name of the Riftgate inside this ROC facility for klaxon alerts.")]
	protected string m_sLinkedGateName;

	protected ref array<LightEntity> m_aStaticLights = {};
	protected LightEntity m_KlaxonLeft;
	protected LightEntity m_KlaxonRight;
	protected LightEntity m_KlaxonAssembly;
	protected GC_SG_StargateComponent m_LinkedGate;
	protected float m_fKlaxonTimer;
	protected bool m_bAlertActive;
	protected bool m_bKlaxonsVisible;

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
	protected void SpawnStaticLights(IEntity owner)
	{
		LightEntity l;

		// === Gateroom Silo (Z=-15..+8.5, ceiling Y=12.2) ===
		l = CreateFacilityLight(owner, Vector(0.0, 10.6, -4.5), Color.FromRGBA(218, 224, 232, 255), 22.0, 3.8);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(-8.2, 9.4, -7.8), Color.FromRGBA(198, 212, 228, 255), 16.0, 3.1);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(8.2, 9.4, -7.8), Color.FromRGBA(198, 212, 228, 255), 16.0, 3.1);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(0.0, 7.8, 3.8), Color.FromRGBA(228, 222, 206, 255), 16.0, 3.3);
		if (l)
			m_aStaticLights.Insert(l);

		// West staircase landing illumination
		l = CreateFacilityLight(owner, Vector(-12.2, 5.4, 5.6), Color.FromRGBA(224, 214, 192, 255), 10.0, 2.7);
		if (l)
			m_aStaticLights.Insert(l);

		// === Control Room (Y=3.6..8.0, Z=+8.5..+16.5) ===
		l = CreateFacilityLight(owner, Vector(-3.2, 6.8, 12.2), Color.FromRGBA(158, 206, 236, 255), 12.0, 3.0);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(3.2, 6.8, 12.2), Color.FromRGBA(158, 206, 236, 255), 12.0, 3.0);
		if (l)
			m_aStaticLights.Insert(l);

		// === Center Blast Passage Tunnel (X=-3.4..+3.4, Z=+8.5..+17.0) ===
		l = CreateFacilityLight(owner, Vector(0.0, 2.9, 12.8), Color.FromRGBA(232, 216, 184, 255), 11.0, 2.8);
		if (l)
			m_aStaticLights.Insert(l);

		// === East & West Military Security Corridors ===
		l = CreateFacilityLight(owner, Vector(12.4, 3.0, 14.0), Color.FromRGBA(222, 214, 196, 255), 10.5, 2.7);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(12.4, 3.9, 23.0), Color.FromRGBA(222, 214, 196, 255), 11.5, 2.9);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(-12.4, 3.0, 14.0), Color.FromRGBA(222, 214, 196, 255), 10.5, 2.7);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(-12.4, 3.9, 23.0), Color.FromRGBA(222, 214, 196, 255), 11.5, 2.9);
		if (l)
			m_aStaticLights.Insert(l);

		// === Troop Assembly / Briefing & Armory Ready Room (X=-9.6..+9.6, Z=+17..+29) ===
		l = CreateFacilityLight(owner, Vector(-4.8, 4.1, 22.5), Color.FromRGBA(232, 224, 206, 255), 14.0, 3.2);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(4.8, 4.1, 22.5), Color.FromRGBA(232, 224, 206, 255), 14.0, 3.2);
		if (l)
			m_aStaticLights.Insert(l);

		l = CreateFacilityLight(owner, Vector(0.0, 4.1, 26.8), Color.FromRGBA(220, 228, 236, 255), 12.0, 3.0);
		if (l)
			m_aStaticLights.Insert(l);

		// Pre-spawn persistent klaxon beacons (hidden until alert) to avoid Create/Delete thrashing.
		m_KlaxonLeft = CreateFacilityLight(owner, Vector(-9.5, 6.2, -9.2), Color.FromRGBA(255, 56, 18, 255), 15.0, 4.5);
		m_KlaxonRight = CreateFacilityLight(owner, Vector(9.5, 6.2, -9.2), Color.FromRGBA(255, 56, 18, 255), 15.0, 4.5);
		m_KlaxonAssembly = CreateFacilityLight(owner, Vector(0.0, 3.1, 17.4), Color.FromRGBA(255, 56, 18, 255), 12.0, 4.1);
		m_bKlaxonsVisible = true;
		SetKlaxonsVisible(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetKlaxonsVisible(bool visible)
	{
		if (m_bKlaxonsVisible == visible)
			return;

		m_bKlaxonsVisible = visible;
		if (visible)
		{
			if (m_KlaxonLeft)
				m_KlaxonLeft.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonRight)
				m_KlaxonRight.SetFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonAssembly)
				m_KlaxonAssembly.SetFlags(EntityFlags.VISIBLE, false);
		}
		else
		{
			if (m_KlaxonLeft)
				m_KlaxonLeft.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonRight)
				m_KlaxonRight.ClearFlags(EntityFlags.VISIBLE, false);
			if (m_KlaxonAssembly)
				m_KlaxonAssembly.ClearFlags(EntityFlags.VISIBLE, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (System.IsConsoleApp())
			return;

		if (!m_LinkedGate && !m_sLinkedGateName.IsEmpty())
			m_LinkedGate = GC_SG_GateNetworkManager.FindGateByName(m_sLinkedGateName);

		bool wantAlert = false;
		if (m_LinkedGate)
		{
			GC_SG_EGateState st = m_LinkedGate.GetGateState();
			wantAlert = (st == GC_SG_EGateState.DIALING || st == GC_SG_EGateState.KAWOOSH || st == GC_SG_EGateState.OPEN_INCOMING);
		}

		if (!wantAlert)
		{
			if (m_bAlertActive)
			{
				SetKlaxonsVisible(false);
				m_bAlertActive = false;
			}
			return;
		}

		m_bAlertActive = true;
		m_fKlaxonTimer += timeSlice;
		bool pulseOn = (Math.Sin(m_fKlaxonTimer * 5.2) > 0.0);
		SetKlaxonsVisible(pulseOn);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_KlaxonLeft)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonLeft);
			m_KlaxonLeft = null;
		}
		if (m_KlaxonRight)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonRight);
			m_KlaxonRight = null;
		}
		if (m_KlaxonAssembly)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_KlaxonAssembly);
			m_KlaxonAssembly = null;
		}
		foreach (LightEntity light : m_aStaticLights)
		{
			if (light)
				SCR_EntityHelper.DeleteEntityAndChildren(light);
		}
		m_aStaticLights.Clear();
		super.OnDelete(owner);
	}
}
