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

//! Client-safe audio, capped flash-light pool, and impact-FX dedup helpers for Sungate energy weapons.
class GC_SG_EnergyFXHelper
{
	protected static const ResourceName SOUND_PROJECT = "{6E53473100000100}Sounds/Sungate/GC_SG_Sungate.acp";
	protected static const int MAX_ACTIVE_FLASHES = 8;
	protected static ref array<LightEntity> s_aActiveFlashes = {};
	protected static ref array<float> s_aFlashExpireSec = {};
	protected static bool s_bCleanupScheduled;
	protected static vector s_vLastLanceImpactPos;
	protected static float s_fLastLanceImpactSec;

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
	static void SpawnFlashLight(vector worldPos, Color col, float radius, float ev, int durationMs = 130)
	{
		if (System.IsConsoleApp() || !GetGame() || !GetGame().GetWorld())
			return;

		// Enforce strict concurrent dynamic point-light cap for 20-38 player COOP performance.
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
	//! Removes each flash strictly by its own expiration timestamp (no FIFO race!).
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

[ComponentEditorProps(category: "GameScripted/Sungate", description: "Tags an energy projectile (Pulse Disruptor bolt or Heavy Energy Lance bolt) and plays terrain impact FX.")]
class GC_SG_EnergyProjectileComponentClass : ScriptComponentClass
{
}

//! Attached to Ammo_GC_SG_PulseBolt.et and Ammo_GC_SG_LanceBolt.et.
class GC_SG_EnergyProjectileComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Energy weapon type.", "", ParamEnumArray.FromEnum(GC_SG_EEnergyWeaponType))]
	protected int m_eEnergyType;

	protected float m_fSpawnTimeSec;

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
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (!System.IsConsoleApp() && owner && GetGame() && GetGame().GetWorld() && GetGame().InPlayMode())
		{
			float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
			float lifeSec = nowSec - m_fSpawnTimeSec;
			vector pos = owner.GetOrigin();
			// Skip despawn/unload edge cases and dedup against server character-hit RPCs.
			if (pos.LengthSq() > 1.0 && lifeSec >= 0.02 && lifeSec <= 3.5)
			{
				if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
				{
					if (!GC_SG_EnergyFXHelper.WasRecentLanceImpact(pos, 0.25, 4.0))
					{
						GC_SG_EnergyFXHelper.MarkLanceImpact(pos);
						GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_LANCE_IMPACT", pos);
						GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(255, 165, 38, 255), 14.0, 5.2, 180);
					}
				}
				else
				{
					GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(45, 220, 255, 255), 6.5, 3.4, 110);
				}
			}
		}

		super.OnDelete(owner);
	}
}

[ComponentEditorProps(category: "GameScripted/Sungate", description: "Hooks weapon firing to play sci-fi energy audio and cyan/amber muzzle flash light.")]
class GC_SG_EnergyWeaponComponentClass : ScriptComponentClass
{
}

//! Attached to Handgun_GC_SG_PulseDisruptor.et and Weapon_GC_SG_EnergyLance.et.
class GC_SG_EnergyWeaponComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Energy weapon type.", "", ParamEnumArray.FromEnum(GC_SG_EEnergyWeaponType))]
	protected int m_eEnergyType;

	protected SCR_MuzzleEffectComponent m_MuzzleEffect;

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
		if (System.IsConsoleApp())
			return;

		TryBindMuzzleHook();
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
	protected void OnEnergyWeaponFired(IEntity effectEntity, BaseMuzzleComponent muzzle, IEntity projectile)
	{
		if (System.IsConsoleApp() || !GetOwner())
			return;

		vector pos;
		if (projectile && projectile.GetOrigin().LengthSq() > 1.0)
			pos = projectile.GetOrigin();
		else if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
			pos = GetOwner().CoordToParent(Vector(0.0, 0.02, 1.18));
		else
			pos = GetOwner().CoordToParent(Vector(0.0, 0.05, 0.24));

		if (m_eEnergyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
		{
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_LANCE_FIRE", pos);
			GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(255, 160, 35, 255), 11.5, 4.8, 120);
		}
		else
		{
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_PULSE_FIRE", pos);
			GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(45, 215, 255, 255), 8.0, 4.0, 100);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Live verification helper returning loaded shell/ammo/type info for Playtest assertions.
	string DebugGetEnergyWeaponInfo()
	{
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

		return string.Format("type=%1 children=%2 shell=%3 ammo=%4 mag=%5 muzzleHook=%6", m_eEnergyType, childCount, hasShell, ammoCount, magName, m_MuzzleEffect != null);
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
		if (m_MuzzleEffect)
		{
			m_MuzzleEffect.GetOnWeaponFired().Remove(OnEnergyWeaponFired);
			m_MuzzleEffect = null;
		}
		super.OnDelete(owner);
	}
}
