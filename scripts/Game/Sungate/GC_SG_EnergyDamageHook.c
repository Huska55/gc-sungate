//! Implements Pulse Disruptor 1-shot stun / 2-shot eliminate and Heavy Energy Lance impact FX.
//! Strictly inspects damageSource (no current-weapon fallback so grenades/other weapons are never hijacked).
modded class SCR_CharacterDamageManagerComponent
{
	protected float m_fGC_SG_PulseStunUntil;
	protected float m_fGC_SG_LastPulseHitSec;
	protected bool m_bGC_SG_IsPulseStunned;

	protected static const float PULSE_STUN_WINDOW_SEC = 25.0;
	protected static const float PULSE_DEBOUNCE_SEC = 1.2;

	//------------------------------------------------------------------------------------------------
	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		if (Replication.IsServer() && IsDamageHandlingEnabled() && damageContext.damageSource && GetState() != EDamageState.DESTROYED)
		{
			int energyType = -1;
			GC_SG_EnergyProjectileComponent energyComp = GC_SG_EnergyProjectileComponent.Cast(damageContext.damageSource.FindComponent(GC_SG_EnergyProjectileComponent));
			if (energyComp)
			{
				energyType = energyComp.GetEnergyType();
			}
			else if (damageContext.damageSource.GetPrefabData())
			{
				string pn = damageContext.damageSource.GetPrefabData().GetPrefabName();
				if (pn.Contains("Ammo_GC_SG_PulseBolt"))
					energyType = GC_SG_EEnergyWeaponType.PULSE_DISRUPTOR;
				else if (pn.Contains("Ammo_GC_SG_LanceBolt"))
					energyType = GC_SG_EEnergyWeaponType.ENERGY_LANCE;
			}

			if (energyType == GC_SG_EEnergyWeaponType.PULSE_DISRUPTOR)
			{
				GC_SG_ApplyPulseHitInternal(damageContext.hitPosition, false, damageContext.instigator);
				return true;
			}

			if (energyType == GC_SG_EEnergyWeaponType.ENERGY_LANCE)
			{
				GC_SG_EnergyFXHelper.MarkLanceDirectHit(GetOwner(), damageContext.hitPosition);
				Rpc(RpcDo_GC_SG_PlayEnergyHitFX, 2, damageContext.hitPosition);
				RpcDo_GC_SG_PlayEnergyHitFX(2, damageContext.hitPosition);
			}
		}

		return super.HijackDamageHandling(damageContext);
	}

	//------------------------------------------------------------------------------------------------
	//! Server-authoritative Pulse Disruptor state machine:
	//!  - Dead target: ignored.
	//!  - Rapid double-tap (< 1.2s): ignored (prevents accidental insta-kill).
	//!  - Awake / recovered / non-Pulse unconscious victim: 1st Pulse shot stuns unconscious (non-lethal).
	//!  - Pulse-stunned victim hit again within 25s while still stunned: eliminated cleanly.
	bool GC_SG_ApplyPulseHitInternal(vector hitPos, bool bypassDebounce, Instigator instigator = null)
	{
		if (!Replication.IsServer() || !GetGame() || !GetGame().GetWorld())
			return false;

		if (GetState() == EDamageState.DESTROYED)
			return false;

		ChimeraCharacter ch = ChimeraCharacter.Cast(GetOwner());
		CharacterControllerComponent ctrl;
		if (ch)
			ctrl = ch.GetCharacterController();

		float nowSec = GetGame().GetWorld().GetWorldTime() * 0.001;
		if (m_fGC_SG_PulseStunUntil > nowSec + 60.0)
		{
			m_fGC_SG_PulseStunUntil = 0.0;
			m_bGC_SG_IsPulseStunned = false;
		}
		if (m_fGC_SG_LastPulseHitSec > nowSec + 10.0)
			m_fGC_SG_LastPulseHitSec = 0.0;

		if (!bypassDebounce && m_fGC_SG_LastPulseHitSec > 0.0 && (nowSec - m_fGC_SG_LastPulseHitSec) < PULSE_DEBOUNCE_SEC)
			return true;

		// Clear Pulse-primed status if the character woke up or was revived.
		if (m_bGC_SG_IsPulseStunned && ctrl && !ctrl.IsUnconscious())
		{
			HitZone checkRes = GetResilienceHitZone();
			if (!checkRes || checkRes.GetHealthScaled() > 0.45)
			{
				m_bGC_SG_IsPulseStunned = false;
				m_fGC_SG_PulseStunUntil = 0.0;
			}
		}

		m_fGC_SG_LastPulseHitSec = nowSec;
		bool pulsePrimed = m_bGC_SG_IsPulseStunned && (nowSec <= m_fGC_SG_PulseStunUntil);
		if (!pulsePrimed)
		{
			m_bGC_SG_IsPulseStunned = true;
			m_fGC_SG_PulseStunUntil = nowSec + PULSE_STUN_WINDOW_SEC;
			if (!GetPermitUnconsciousness())
				SetPermitUnconsciousness(true, true);
			ForceUnconsciousness(0.0);
			HitZone resHz = GetResilienceHitZone();
			if (resHz && resHz.GetHealthScaled() > 0.05)
				resHz.SetHealthScaled(0.0);
			UpdateConsciousness();
			if (ctrl && !ctrl.IsUnconscious())
				ctrl.SetUnconscious(true);
			Rpc(RpcDo_GC_SG_PlayEnergyHitFX, 0, hitPos);
			RpcDo_GC_SG_PlayEnergyHitFX(0, hitPos);
			return true;
		}

		m_bGC_SG_IsPulseStunned = false;
		m_fGC_SG_PulseStunUntil = 0.0;
		if (instigator)
			Kill(instigator);
		else
			Kill(GetInstigator());
		if (GetState() != EDamageState.DESTROYED)
		{
			HitZone defHz = GetDefaultHitZone();
			if (defHz)
				defHz.SetHealthScaled(0.0);
		}
		Rpc(RpcDo_GC_SG_PlayEnergyHitFX, 1, hitPos);
		RpcDo_GC_SG_PlayEnergyHitFX(1, hitPos);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_GC_SG_PlayEnergyHitFX(int fxKind, vector hitPos)
	{
		if (System.IsConsoleApp())
			return;

		vector pos = hitPos;
		if (pos.LengthSq() < 1.0 && GetOwner())
			pos = GetOwner().GetOrigin() + Vector(0.0, 1.0, 0.0);

		if (fxKind == 0)
		{
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_PULSE_HIT", pos);
			GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(45, 220, 255, 255), 9.0, 4.2, 220);
		}
		else if (fxKind == 1)
		{
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_PULSE_KILL", pos);
			GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(105, 240, 255, 255), 14.0, 5.8, 300);
		}
		else
		{
			GC_SG_EnergyFXHelper.MarkLanceImpact(pos);
			GC_SG_EnergyFXHelper.PlaySoundAt("SOUND_SG_LANCE_IMPACT", pos);
			GC_SG_EnergyFXHelper.SpawnFlashLight(pos, Color.FromRGBA(255, 165, 38, 255), 14.0, 5.2, 200);
		}
	}
}
