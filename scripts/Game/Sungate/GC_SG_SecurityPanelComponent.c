[ComponentEditorProps(category: "GameScripted/Sungate", description: "3D Control Room security console linked to Granite Peak Complex's FacilitySecurityComponent.")]
class GC_SG_SecurityPanelComponentClass : ScriptComponentClass
{
}

//! Drives 3D emissive indicator lamps on GC_SG_SecurityPanel.et for Lockdown, Alert Level, and Self-Destruct keys.
class GC_SG_SecurityPanelComponent : ScriptComponent
{
	[Attribute("40", UIWidgets.Slider, "Max distance to auto-link the parent ROC FacilitySecurityComponent.", "5 100 1")]
	protected float m_fAutoLinkRadius;

	protected GC_SG_FacilitySecurityComponent m_LinkedFacility;
	protected ParametricMaterialInstanceComponent m_LampLockdown;
	protected ParametricMaterialInstanceComponent m_LampAlert;
	protected ParametricMaterialInstanceComponent m_LampKeyA;
	protected ParametricMaterialInstanceComponent m_LampKeyB;
	protected bool m_bSlotsCached;
	protected float m_fRefreshTimer;

	//------------------------------------------------------------------------------------------------
	GC_SG_FacilitySecurityComponent GetLinkedFacility()
	{
		if (m_LinkedFacility && m_LinkedFacility.GetOwner())
			return m_LinkedFacility;

		m_LinkedFacility = GC_SG_FacilitySecurityComponent.FindNearest(GetOwner().GetOrigin(), m_fAutoLinkRadius);
		return m_LinkedFacility;
	}

	//------------------------------------------------------------------------------------------------
	protected void CacheLamps()
	{
		if (m_bSlotsCached)
			return;

		SlotManagerComponent slotMgr = SlotManagerComponent.Cast(GetOwner().FindComponent(SlotManagerComponent));
		if (!slotMgr)
			return;

		EntitySlotInfo sL = slotMgr.GetSlotByName("Lamp_Lockdown");
		EntitySlotInfo sA = slotMgr.GetSlotByName("Lamp_Alert");
		EntitySlotInfo sKA = slotMgr.GetSlotByName("Lamp_KeyA");
		EntitySlotInfo sKB = slotMgr.GetSlotByName("Lamp_KeyB");
		if (sL && sL.GetAttachedEntity())
			m_LampLockdown = ParametricMaterialInstanceComponent.Cast(sL.GetAttachedEntity().FindComponent(ParametricMaterialInstanceComponent));
		if (sA && sA.GetAttachedEntity())
			m_LampAlert = ParametricMaterialInstanceComponent.Cast(sA.GetAttachedEntity().FindComponent(ParametricMaterialInstanceComponent));
		if (sKA && sKA.GetAttachedEntity())
			m_LampKeyA = ParametricMaterialInstanceComponent.Cast(sKA.GetAttachedEntity().FindComponent(ParametricMaterialInstanceComponent));
		if (sKB && sKB.GetAttachedEntity())
			m_LampKeyB = ParametricMaterialInstanceComponent.Cast(sKB.GetAttachedEntity().FindComponent(ParametricMaterialInstanceComponent));

		m_bSlotsCached = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLamps()
	{
		CacheLamps();
		GC_SG_FacilitySecurityComponent fac = GetLinkedFacility();
		if (!fac)
			return;

		if (m_LampLockdown)
		{
			if (fac.AreBlastDoorsSealed())
				m_LampLockdown.SetEmissiveMultiplier(3);
			else
				m_LampLockdown.SetEmissiveMultiplier(0);
		}
		if (m_LampAlert)
		{
			int lvl = fac.GetAlertLevel();
			if (lvl == GC_SG_EAlertLevel.RED_ALERT)
				m_LampAlert.SetEmissiveMultiplier(3);
			else if (lvl == GC_SG_EAlertLevel.STANDBY_AMBER)
				m_LampAlert.SetEmissiveMultiplier(1);
			else
				m_LampAlert.SetEmissiveMultiplier(0);
		}
		if (m_LampKeyA)
		{
			if (fac.IsSelfDestructArmed() || fac.IsKeyTurned(0))
				m_LampKeyA.SetEmissiveMultiplier(3);
			else
				m_LampKeyA.SetEmissiveMultiplier(0);
		}
		if (m_LampKeyB)
		{
			if (fac.IsSelfDestructArmed() || fac.IsKeyTurned(1))
				m_LampKeyB.SetEmissiveMultiplier(3);
			else
				m_LampKeyB.SetEmissiveMultiplier(0);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (System.IsConsoleApp())
			return;

		m_fRefreshTimer += timeSlice;
		if (m_fRefreshTimer < 0.25)
			return;

		m_fRefreshTimer = 0.0;
		UpdateLamps();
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
		UpdateLamps();
	}
}
