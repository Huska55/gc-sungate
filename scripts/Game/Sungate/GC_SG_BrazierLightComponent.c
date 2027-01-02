[ComponentEditorProps(category: "GameScripted/Sungate", description: "Adds subtle flickering warm firelight above off-world Dominion temple braziers.")]
class GC_SG_BrazierLightComponentClass : ScriptComponentClass
{
}

//! Client-side flickering ember point light for GC_SG_Brazier.et.
class GC_SG_BrazierLightComponent : ScriptComponent
{
	[Attribute("1.45", UIWidgets.Slider, "Height above brazier base for the flame light.", "0.5 3.0 0.05")]
	protected float m_fFlameHeight;

	[Attribute("9.5", UIWidgets.Slider, "Firelight radius (metres).", "3.0 20.0 0.5")]
	protected float m_fLightRadius;

	protected LightEntity m_FlameLight;
	protected float m_fFlickerPhase;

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

		m_fFlickerPhase = Math.RandomFloat01() * 10.0;
		vector worldPos = owner.CoordToParent(Vector(0.0, m_fFlameHeight, 0.0));
		m_FlameLight = LightEntity.CreateLight(LightType.POINT, 0, m_fLightRadius, Color.FromRGBA(255, 138, 42, 255), 3.6, worldPos, vector.Zero);
		if (m_FlameLight)
			owner.AddChild(m_FlameLight, -1, EAddChildFlags.AUTO_TRANSFORM | EAddChildFlags.RECALC_LOCAL_TRANSFORM);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (System.IsConsoleApp() || !m_FlameLight)
			return;

		IEntity localPlayer = SCR_PlayerController.GetLocalControlledEntity();
		if (localPlayer && vector.DistanceSq(localPlayer.GetOrigin(), owner.GetOrigin()) > 3600.0)
			return;

		m_fFlickerPhase += timeSlice;
		float wobble = 0.04 * Math.Sin(m_fFlickerPhase * 7.3) + 0.025 * Math.Sin(m_fFlickerPhase * 13.7);
		vector worldPos = owner.CoordToParent(Vector(wobble * 0.5, m_fFlameHeight + wobble, wobble * 0.3));
		m_FlameLight.SetOrigin(worldPos);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_FlameLight)
		{
			SCR_EntityHelper.DeleteEntityAndChildren(m_FlameLight);
			m_FlameLight = null;
		}
		super.OnDelete(owner);
	}
}
