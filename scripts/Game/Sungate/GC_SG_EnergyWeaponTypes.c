//! Magazine wells dedicated to Sungate energy weapons (prevents loading ballistic mags).
class GC_SG_MagazineWellPulse : BaseMagazineWell
{
}

class GC_SG_MagazineWellLance : BaseMagazineWell
{
}

enum GC_SG_EEnergyWeaponType
{
	PULSE_DISRUPTOR = 0,
	ENERGY_LANCE = 1
}

//! Client-safe audio, capped flash-light pool, capped flight-light pool, and impact-FX dedup helpers.
class GC_SG_EnergyFXHelper
{
	protected static const ResourceName SOUND_PROJECT = "{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp";
	protected static const int MAX_ACTIVE_FLASHES = 8;
	protected static const int MAX_FLIGHT_LIGHTS = 6;
	protected static ref array<LightEntity> s_aActiveFlashes = {};
	protected static ref array<float> s_aFlashExpireSec = {};
	protected static ref array<LightEntity> s_aFlightLights = {};
	protected static bool s_bCleanupScheduled;
	protected static vector s_vLastLanceImpactPos;
	protected static float s_fLastLanceImpactSec;
	protected static IEntity s_LastLanceDirectHitVictim;
	protected static float s_fLastLanceDirectHitSec;

	//------------------------------------------------------------------------------------------------
	static void MarkLanceDirectHit(IEntity victim, vector worldPos)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return;

		s_LastLanceDirectHitVictim = victim;
		s_fLastLanceDirectHitSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		s_vLastLanceImpactPos = worldPos;
		s_fLastLanceImpactSec = s_fLastLanceDirectHitSec;
	}

	//------------------------------------------------------------------------------------------------
	static bool WasRecentLanceDirectHit(IEntity victim, float windowSec = 0.25)
	{
		if (!victim || victim != s_LastLanceDirectHitVictim || !GetGame() || !GetGame().GetWorld())
			return false;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (nowSec - s_fLastLanceDirectHitSec > windowSec || s_fLastLanceDirectHitSec > nowSec + 5.0)
			return false;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void PlaySoundAt(string eventName, vector worldPos)
	{
		if (System.IsConsoleApp() || eventName.IsEmpty())
			return;

		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = worldPos;
		AudioSystem.PlayEvent(SOUND_PROJECT, eventName, mat);
	}

	//------------------------------------------------------------------------------------------------
	static void MarkLanceImpact(vector worldPos)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return;

		s_vLastLanceImpactPos = worldPos;
		s_fLastLanceImpactSec = GetGame().GetWorld().GetWorldTime() * 0.001;
	}

	//------------------------------------------------------------------------------------------------
	static bool WasRecentLanceImpact(vector worldPos, float windowSec = 0.25, float radiusM = 4.0)
	{
		if (!GetGame() || !GetGame().GetWorld())
			return false;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (nowSec - s_fLastLanceImpactSec > windowSec || s_fLastLanceImpactSec > nowSec + 5.0)
			return false;

		return vector.DistanceSq(worldPos, s_vLastLanceImpactPos) <= (radiusM * radiusM);
	}

	//------------------------------------------------------------------------------------------------
	static LightEntity AcquireFlightLight(vector worldPos, Color col, float radius, float ev)
	{
		if (System.IsConsoleApp() || !GetGame() || !GetGame().GetWorld())
			return null;

		// Distance-gate so distant AI bolts across the map never evict local player bolt lights.
		CameraManager camMgr = GetGame().GetCameraManager();
		if (camMgr && camMgr.CurrentCamera())
		{
			if (vector.DistanceSq(camMgr.CurrentCamera().GetOrigin(), worldPos) > (140.0 * 140.0))
				return null;
		}

		for (int i = s_aFlightLights.Count() - 1; i >= 0; i--)
		{
			if (!s_aFlightLights[i])
				s_aFlightLights.RemoveOrdered(i);
		}

		while (s_aFlightLights.Count() >= MAX_FLIGHT_LIGHTS)
		{
			LightEntity evicted = s_aFlightLights[0];
			s_aFlightLights.RemoveOrdered(0);
			if (evicted)
				SCR_EntityHelper.DeleteEntityAndChildren(evicted);
		}

		LightEntity light = LightEntity.CreateLight(LightType.POINT, 0, radius, col, ev, worldPos, vector.Zero);
		if (light)
			s_aFlightLights.Insert(light);

		return light;
	}

	//------------------------------------------------------------------------------------------------
	static void ReleaseFlightLight(LightEntity light)
	{
		if (!light)
			return;

		int idx = s_aFlightLights.Find(light);
		if (idx >= 0)
			s_aFlightLights.RemoveOrdered(idx);

		SCR_EntityHelper.DeleteEntityAndChildren(light);
	}

	//------------------------------------------------------------------------------------------------
	static void SpawnFlashLight(vector worldPos, Color col, float radius, float ev, int durationMs = 130)
	{
		if (System.IsConsoleApp() || !GetGame() || !GetGame().GetWorld())
			return;

		while (s_aActiveFlashes.Count() >= MAX_ACTIVE_FLASHES)
		{
			LightEntity evicted = s_aActiveFlashes[0];
			s_aActiveFlashes.RemoveOrdered(0);
			s_aFlashExpireSec.RemoveOrdered(0);
			if (evicted)
				SCR_EntityHelper.DeleteEntityAndChildren(evicted);
		}

		LightEntity light = LightEntity.CreateLight(LightType.POINT, 0, radius, col, ev, worldPos, vector.Zero);
		if (!light)
			return;

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		s_aActiveFlashes.Insert(light);
		s_aFlashExpireSec.Insert(nowSec + Math.Max(0.05, durationMs * 0.001));

		if (!s_bCleanupScheduled)
		{
			s_bCleanupScheduled = true;
			GetGame().GetCallqueue().CallLater(TickFlashCleanup, 40, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void TickFlashCleanup()
	{
		if (!GetGame() || !GetGame().GetWorld() || s_aActiveFlashes.IsEmpty())
		{
			if (GetGame())
				GetGame().GetCallqueue().Remove(TickFlashCleanup);
			s_bCleanupScheduled = false;
			return;
		}

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		for (int i = s_aActiveFlashes.Count() - 1; i >= 0; i--)
		{
			LightEntity light = s_aActiveFlashes[i];
			float expire = s_aFlashExpireSec[i];
			if (!light || nowSec >= expire || expire > nowSec + 10.0)
			{
				if (light)
					SCR_EntityHelper.DeleteEntityAndChildren(light);
				s_aActiveFlashes.RemoveOrdered(i);
				s_aFlashExpireSec.RemoveOrdered(i);
			}
		}

		if (s_aActiveFlashes.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(TickFlashCleanup);
			s_bCleanupScheduled = false;
		}
	}
}

[ComponentEditorProps(category: "GameScripted/Sungate", description: "Tags an energy projectile, tracks its traveling glow light, and plays plasma splash/impact FX.")]
class GC_SG_EnergyProjectileComponentClass : ScriptComponentClass
{
}

//! Attached to Ammo_GC_SG_PulseBolt.et and Ammo_GC_SG_LanceBolt.et.
class GC_SG_EnergyProjectileComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Energy weapon type.", "", ParamEnumArray.FromEnum(GC_SG_EEnergyWeaponType))]
	protected int m_eEnergyType;

	protected float m_fSpawnTimeSec;
	protected LightEntity m_FlightLight;
	protected static const float LANCE_SPLASH_RADIUS = 2.2;
	protected static const float LANCE_SPLASH_DMG = 20.0;

	//------------------------------------------------------------------------------------------------
	int GetEnergyType()
	{
		return m_eEnergyType;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame() && GetGame().GetWorld())
			m_fSpawnTimeSec = GetGame().GetWorld().GetWorldTime() * 0.001;

		if (!System.IsConsoleApp() && owner && GetGame() && GetGame().InPlayMode())
		{
			if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
				m_FlightLight = GC_SG_EnergyFXHelper.AcquireFlightLight(owner.GetOrigin(), Color.FromRGBA(255, 168, 40, 255), 8.5, 4.4);
			else
				m_FlightLight = GC_SG_EnergyFXHelper.AcquireFlightLight(owner.GetOrigin(), Color.FromRGBA(55, 225, 255, 255), 5.5, 3.2);

			if (m_FlightLight)
				SetEventMask(owner, EntityEvent.FRAME);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (m_FlightLight && owner)
			m_FlightLight.SetOrigin(owner.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (m_FlightLight)
		{
			GC_SG_EnergyFXHelper.ReleaseFlightLight(m_FlightLight);
			m_FlightLight = null;
		}

		if (owner && GetGame() && GetGame().GetWorld() && GetGame().InPlayMode())
		{
			float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
			float lifeSec = nowSec - m_fSpawnTimeSec;
			vector pos = owner.GetOrigin();
			if (pos.LengthSq() > 1.0 && lifeSec >= 0.02 && lifeSec <= 4.0)
			{
				if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
				{
					if (Replication.IsServer())
						GC_SG_LanceSplashCollector.ApplySplash(pos, LANCE_SPLASH_RADIUS, LANCE_SPLASH_DMG);

					if (!System.IsConsoleApp() && !GC_SG_EnergyFXHelper.WasRecentLanceImpact(pos, 0.25, 4.0))
					{
						GC_SG_EnergyFXHelper.MarkLanceImpact(pos);
						GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_LANCE_IMPACT", pos);
						GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(255, 165, 38, 255), 16.0, 5.8, 220);
					}
				}
				else if (!System.IsConsoleApp())
				{
					GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(45, 220, 255, 255), 7.0, 3.6, 120);
				}
			}
		}

		super.OnDelete(owner);
	}
}

//! Server-side helper applying a light 2.2m concussive plasma blast pulse on Lance impact.
class GC_SG_LanceSplashCollector
{
	protected static vector s_vImpactPos;
	protected static float s_fRadius;
	protected static float s_fMaxDmg;

	//------------------------------------------------------------------------------------------------
	static void ApplySplash(vector impactPos, float radius, float maxDmg)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld())
			return;

		s_vImpactPos = impactPos;
		s_fRadius = radius;
		s_fMaxDmg = maxDmg;
		GetGame().GetWorld().QueryEntitiesBySphere(impactPos, radius, OnEntityInSplash, null, EQueryEntitiesFlags.DYNAMIC);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool OnEntityInSplash(IEntity ent)
	{
		SCR_CharacterDamageManagerComponent dmg = SCR_CharacterDamageManagerComponent.Cast(ent.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!dmg || dmg.GetState() == EDamageState.DESTROYED)
			return true;

		float dist = vector.Distance(ent.GetOrigin() + Vector(0, 1.0, 0), s_vImpactPos);
		if (dist > s_fRadius)
			return true;

		// Skip direct-hit victim (exact entity match or horizontal cylinder < 0.55m).
		if (GC_SG_EnergyFXHelper.WasRecentLanceDirectHit(ent, 0.25))
			return true;

		float dx = ent.GetOrigin()[0] - s_vImpactPos[0];
		float dz = ent.GetOrigin()[2] - s_vImpactPos[2];
		if ((dx * dx + dz * dz) < (0.55 * 0.55) && Math.AbsFloat(ent.GetOrigin()[1] + 1.0 - s_vImpactPos[1]) < 1.35)
			return true;

		// Prevent splash from piercing solid cover/walls.
		BaseWorld world = GetGame().GetWorld();
		if (world)
		{
			TraceParam tp = new TraceParam();
			tp.Start = s_vImpactPos + Vector(0.0, 0.15, 0.0);
			tp.End = ent.GetOrigin() + Vector(0.0, 1.0, 0.0);
			tp.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			tp.Exclude = ent;
			if (world.TraceMove(tp, null) < 0.96)
				return true;
		}

		float falloff = Math.Clamp(1.0 - (dist / s_fRadius), 0.15, 1.0);
		HitZone defHz = dmg.GetDefaultHitZone();
		if (defHz && dmg.IsDamageHandlingEnabled())
			defHz.HandleDamage(s_fMaxDmg * falloff, EDamageType.EXPLOSIVE, null);

		HitZone resHz = dmg.GetResilienceHitZone();
		if (resHz && dmg.IsDamageHandlingEnabled())
			resHz.HandleDamage(18.0 * falloff, EDamageType.EXPLOSIVE, null);

		return true;
	}
}

[ComponentEditorProps(category: "GameScripted/Sungate", description: "Hooks energy weapon firing, animates the 4-petal ceremonial staff head & molten plasma core, and plays audio/flash FX.")]
class GC_SG_EnergyWeaponComponentClass : ScriptComponentClass
{
}

//! Attached to Handgun_GC_SG_PulseDisruptor.et and Weapon_GC_SG_EnergyLance.et.
class GC_SG_EnergyWeaponComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Energy weapon type.", "", ParamEnumArray.FromEnum(GC_SG_EEnergyWeaponType))]
	protected int m_eEnergyType;

	protected SCR_MuzzleEffectComponent m_MuzzleEffect;
	protected IEntity m_aPetals[4];
	protected float m_aBaseRolls[4];
	protected vector m_aBaseOffsets[4];
	protected int m_iPetalCount;
	protected IEntity m_CoreEntity;
	protected float m_fPetalOpen;
	protected float m_fTargetOpen;
	protected float m_fCorePulse;
	protected float m_fCloseAtSec;
	protected bool m_bAnimating;
	protected bool m_bDebugForcedOpen;
	protected IEntity m_HiddenLoadedMag;

	protected static const float PETAL_OPEN_ANGLE_DEG = 28.0;
	protected static const float PETAL_OPEN_SPEED = 11.0;
	protected static const float PETAL_CLOSE_SPEED = 4.2;
	protected static const float PETAL_IDLE_HOLD_SEC = 2.8;

	//------------------------------------------------------------------------------------------------
	int GetEnergyType()
	{
		return m_eEnergyType;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		CacheStaffHeadParts();
		SyncLoadedMagazineVisibility();
		if (System.IsConsoleApp())
			return;

		TryBindMuzzleHook();
		if (GetGame())
		{
			if (!m_MuzzleEffect)
				GetGame().GetCallqueue().CallLater(TryBindMuzzleHook, 250, false);
			GetGame().GetCallqueue().CallLater(SyncLoadedMagazineVisibility, 250, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Hides the host weapon's slotted magazine mesh while inserted so no brick protrudes from the staff/serpent grip.
	protected void SyncLoadedMagazineVisibility()
	{
		IEntity owner = GetOwner();
		if (!owner)
			return;

		if (m_HiddenLoadedMag && m_HiddenLoadedMag.GetParent() != owner)
		{
			m_HiddenLoadedMag.SetFlags(EntityFlags.VISIBLE, false);
			m_HiddenLoadedMag = null;
		}

		BaseWeaponComponent wpn = BaseWeaponComponent.Cast(owner.FindComponent(BaseWeaponComponent));
		if (wpn && wpn.GetCurrentMuzzle())
		{
			BaseMagazineComponent mag = wpn.GetCurrentMuzzle().GetMagazine();
			if (mag && mag.GetOwner() && mag.GetOwner().GetParent() == owner)
			{
				IEntity magEnt = mag.GetOwner();
				if (m_HiddenLoadedMag && m_HiddenLoadedMag != magEnt && m_HiddenLoadedMag.GetParent() != owner)
					m_HiddenLoadedMag.SetFlags(EntityFlags.VISIBLE, false);
				magEnt.ClearFlags(EntityFlags.VISIBLE, false);
				m_HiddenLoadedMag = magEnt;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CacheStaffHeadParts()
	{
		m_iPetalCount = 0;
		m_CoreEntity = null;
		if (!GetOwner())
			return;

		IEntity c = GetOwner().GetChildren();
		while (c)
		{
			string pn = "";
			if (c.GetPrefabData())
				pn = c.GetPrefabData().GetPrefabName();

			if (pn.Contains("EnergyLance_Core"))
			{
				m_CoreEntity = c;
			}
			else if (pn.Contains("EnergyLance_Petal") && m_iPetalCount < 4)
			{
				vector localMat[4];
				c.GetLocalTransform(localMat);
				vector ang = Math3D.MatrixToAngles(localMat);
				m_aPetals[m_iPetalCount] = c;
				m_aBaseOffsets[m_iPetalCount] = localMat[3];
				m_aBaseRolls[m_iPetalCount] = ang[2];
				m_iPetalCount++;
			}

			c = c.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TryBindMuzzleHook()
	{
		if (m_MuzzleEffect || !GetOwner())
			return;

		m_MuzzleEffect = SCR_MuzzleEffectComponent.Cast(GetOwner().FindComponent(SCR_MuzzleEffectComponent));
		if (!m_MuzzleEffect)
		{
			WeaponComponent wpn = WeaponComponent.Cast(GetOwner().FindComponent(WeaponComponent));
			if (wpn)
			{
				BaseMuzzleComponent muz = wpn.GetCurrentMuzzle();
				if (muz)
					m_MuzzleEffect = SCR_MuzzleEffectComponent.Cast(muz.FindComponent(SCR_MuzzleEffectComponent));
			}
		}

		if (m_MuzzleEffect)
			m_MuzzleEffect.GetOnWeaponFired().Insert(OnEnergyWeaponFired);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetLanceOpenTarget(bool open, bool triggerPulse)
	{
		if (m_iPetalCount == 0)
			CacheStaffHeadParts();

		bool wasClosed = (m_fTargetOpen < 0.5);
		if (open)
			m_fTargetOpen = 1.0;
		else
			m_fTargetOpen = 0.0;

		if (triggerPulse)
			m_fCorePulse = 1.0;

		if (open && wasClosed && !System.IsConsoleApp() && GetOwner())
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_LANCE_OPEN", GetOwner().CoordToParent(Vector(0, 0, 1.0)));

		if (!m_bAnimating && GetOwner())
		{
			m_bAnimating = true;
			SetEventMask(GetOwner(), EntityEvent.FRAME);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyPetalAndCoreTransforms()
	{
		for (int i = 0; i < m_iPetalCount; i++)
		{
			IEntity petal = m_aPetals[i];
			if (!petal)
				continue;

			// Explicit roll around +Z (quadrant), then local pitch flare around petal X hinge.
			float pitchOut = -m_fPetalOpen * PETAL_OPEN_ANGLE_DEG;
			vector rollMat[3];
			vector pitchMat[3];
			vector outRot[3];
			Math3D.AnglesToMatrix(Vector(0.0, 0.0, m_aBaseRolls[i]), rollMat);
			Math3D.AnglesToMatrix(Vector(0.0, pitchOut, 0.0), pitchMat);
			Math3D.MatrixMultiply3(rollMat, pitchMat, outRot);
			vector mat[4];
			mat[0] = outRot[0];
			mat[1] = outRot[1];
			mat[2] = outRot[2];
			mat[3] = m_aBaseOffsets[i];
			petal.SetLocalTransform(mat);
			petal.Update();
		}

		if (m_CoreEntity)
		{
			float s = 0.85 + m_fPetalOpen * 0.25 + m_fCorePulse * 0.42;
			m_CoreEntity.SetScale(s);
			m_CoreEntity.Update();
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (!m_bAnimating || m_eEnergyType != GC_SG_EEnergyWeaponType.ENERGY_LANCE)
			return;

		float nowSec = 0.0;
		if (GetGame() && GetGame().GetWorld())
			nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;

		if (!m_bDebugForcedOpen && m_fTargetOpen > 0.5 && nowSec >= m_fCloseAtSec)
			m_fTargetOpen = 0.0;

		float speed = PETAL_CLOSE_SPEED;
		if (m_fTargetOpen > m_fPetalOpen)
			speed = PETAL_OPEN_SPEED;

		if (m_fPetalOpen < m_fTargetOpen)
			m_fPetalOpen = Math.Min(m_fTargetOpen, m_fPetalOpen + timeSlice * speed);
		else if (m_fPetalOpen > m_fTargetOpen)
			m_fPetalOpen = Math.Max(m_fTargetOpen, m_fPetalOpen - timeSlice * speed);

		if (m_fCorePulse > 0.0)
			m_fCorePulse = Math.Max(0.0, m_fCorePulse - timeSlice * 4.5);

		ApplyPetalAndCoreTransforms();

		if (Math.AbsFloat(m_fPetalOpen - m_fTargetOpen) < 0.002 && m_fCorePulse <= 0.002 && m_fTargetOpen < 0.01)
		{
			m_bAnimating = false;
			ClearEventMask(owner, EntityEvent.FRAME);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEnergyWeaponFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectile)
	{
		if (!GetOwner())
			return;

		SyncLoadedMagazineVisibility();

		vector pos;
		if (projectile && projectile.GetOrigin().LengthSq() > 1.0)
			pos = projectile.GetOrigin();
		else if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
			pos = GetOwner().CoordToParent(Vector(0.0, 0.0, 1.15));
		else
			pos = GetOwner().CoordToParent(Vector(0.0, 0.04, 0.25));

		if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
		{
			if (GetGame() && GetGame().GetWorld())
				m_fCloseAtSec = GetGame().GetWorld().GetWorldTime() * 0.001 + PETAL_IDLE_HOLD_SEC;
			SetLanceOpenTarget(true, true);

			if (!System.IsConsoleApp())
			{
				GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_LANCE_FIRE", pos);
				GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(255, 168, 38, 255), 14.0, 5.8, 160);
			}
		}
		else if (!System.IsConsoleApp())
		{
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_PULSE_FIRE", pos);
			GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(45, 215, 255, 255), 8.5, 4.2, 110);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Live verification/showcase helper forcing the 4-petal staff head open or closed immediately.
	string DebugSetLanceOpen(bool open)
	{
		if (m_iPetalCount == 0)
			CacheStaffHeadParts();

		m_bDebugForcedOpen = open;
		if (open)
		{
			m_fTargetOpen = 1.0;
			m_fPetalOpen = 1.0;
			m_fCorePulse = 0.75;
		}
		else
		{
			m_fTargetOpen = 0.0;
			m_fPetalOpen = 0.0;
			m_fCorePulse = 0.0;
		}
		ApplyPetalAndCoreTransforms();
		return string.Format("open=%1 petals=%2 core=%3", m_fPetalOpen, m_iPetalCount, m_CoreEntity != null);
	}

	//------------------------------------------------------------------------------------------------
	//! Live verification helper returning loaded shell/ammo/type/petal info for Playtest assertions.
	string DebugGetEnergyWeaponInfo()
	{
		if (m_iPetalCount == 0)
			CacheStaffHeadParts();

		int childCount = 0;
		bool hasShell = false;
		IEntity c = GetOwner().GetChildren();
		while (c)
		{
			childCount++;
			if (c.GetPrefabData() && c.GetPrefabData().GetPrefabName().Contains("Shell"))
				hasShell = true;
			c = c.GetSibling();
		}

		string magName = "NONE";
		int ammoCount = -1;
		BaseWeaponComponent wpn = BaseWeaponComponent.Cast(GetOwner().FindComponent(BaseWeaponComponent));
		if (wpn && wpn.GetCurrentMuzzle())
		{
			BaseMagazineComponent mag = wpn.GetCurrentMuzzle().GetMagazine();
			if (mag)
			{
				ammoCount = mag.GetAmmoCount();
				if (mag.GetOwner() && mag.GetOwner().GetPrefabData())
					magName = mag.GetOwner().GetPrefabData().GetPrefabName();
			}
		}

		return string.Format("type=%1 children=%2 shell=%3 ammo=%4 mag=%5 muzzleHook=%6 petals=%7 core=%8", m_eEnergyType, childCount, hasShell, ammoCount, magName, m_MuzzleEffect != null, m_iPetalCount, m_CoreEntity != null);
	}

	//------------------------------------------------------------------------------------------------
	//! Live Playtest driver allowing stepped Hit 1 stun / wait / Hit 2 kill assertions across ticks.
	string DebugPulseStep(string targetName, int step)
	{
		if (!Replication.IsServer())
			return "NOT_SERVER";

		IEntity target = GetGame().GetWorld().FindEntityByName(targetName);
		if (!target)
			return "TARGET_NOT_FOUND";

		SCR_CharacterDamageManagerComponent dmg = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
		ChimeraCharacter ch = ChimeraCharacter.Cast(target);
		if (!dmg || !ch || !ch.GetCharacterController())
			return "MISSING_COMPONENTS";

		CharacterControllerComponent ctrl = ch.GetCharacterController();
		if (step == 1 || step == 2)
			dmg.GC_SG_ApplyPulseHitInternal(target.GetOrigin() + Vector(0, 1.0, 0), true);

		float resVal = -1.0;
		HitZone resHz = dmg.GetResilienceHitZone();
		if (resHz)
			resVal = resHz.GetHealthScaled();

		return string.Format("dead=%1 unc=%2 canUnc=%3 res=%4 dmgOn=%5", dmg.GetState() == EDamageState.DESTROYED, ctrl.IsUnconscious(), ctrl.CanEnterUnconsciousness(), resVal, dmg.IsDamageHandlingEnabled());
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame())
		{
			GetGame().GetCallqueue().Remove(TryBindMuzzleHook);
			GetGame().GetCallqueue().Remove(SyncLoadedMagazineVisibility);
		}
		if (m_HiddenLoadedMag && m_HiddenLoadedMag.GetParent() != owner)
			m_HiddenLoadedMag.SetFlags(EntityFlags.VISIBLE, false);
		m_HiddenLoadedMag = null;
		if (m_MuzzleEffect)
		{
			m_MuzzleEffect.GetOnWeaponFired().Remove(OnEnergyWeaponFired);
			m_MuzzleEffect = null;
		}
		super.OnDelete(owner);
	}
}
