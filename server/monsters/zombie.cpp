/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// Zombie
//=========================================================

#include	"zombie.h"
#include "entity_sounds.h"
#include "entity_templates.h"

// silent unless sound/soundscripts.json gives them files
static const sound_script_default_t SOUND_HOOK_ZOMBIE_DIE = { "Zombie.Die", CHAN_VOICE, {} };

LINK_ENTITY_TO_CLASS( monster_zombie, CZombie );

static const sound_script_default_t SOUND_ATTACK = { "Zombie.Attack", CHAN_VOICE,
	{ "zombie/zo_attack1.wav", "zombie/zo_attack2.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_IDLE = { "Zombie.Idle", CHAN_VOICE,
	{ "zombie/zo_idle1.wav", "zombie/zo_idle2.wav", "zombie/zo_idle3.wav", "zombie/zo_idle4.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_ALERT = { "Zombie.Alert", CHAN_VOICE,
	{ "zombie/zo_alert10.wav", "zombie/zo_alert20.wav", "zombie/zo_alert30.wav" }, { 95, 104 } };
static const sound_script_default_t SOUND_PAIN = { "Zombie.Pain", CHAN_VOICE,
	{ "zombie/zo_pain1.wav", "zombie/zo_pain2.wav" }, { 95, 104 } };

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int	CZombie :: Classify ( void )
{
	return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER;
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CZombie :: SetYawSpeed ( void )
{
	int ys;

	ys = 120;

#if 0
	switch ( m_Activity )
	{
	}
#endif

	pev->yaw_speed = ys;
}

int CZombie :: TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	// Take 30% damage from bullets
	if ( bitsDamageType == DMG_BULLET )
	{
		Vector vecDir = GetAbsOrigin() - (pevInflictor->absmin + pevInflictor->absmax) * 0.5;
		vecDir = vecDir.Normalize();
		float flForce = DamageForce( flDamage );
		SetAbsVelocity( GetAbsVelocity() + vecDir * flForce );
		flDamage *= 0.3;
	}

	// HACK HACK -- until we fix this.
	if ( IsAlive() && EntityTemplates_PainSound( this, flDamage ))
		PainSound();
	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CZombie :: PainSound( void )
{
	if (RANDOM_LONG(0,5) < 2)
		EmitSoundScript( "Zombie.Pain" );
}

void CZombie :: DeathSound( void )
{
	EmitSoundScript( "Zombie.Die" );
}

void CZombie :: AlertSound( void )
{
	EmitSoundScript( "Zombie.Alert" );
}

void CZombie :: IdleSound( void )
{
	// Play a random idle sound
	EmitSoundScript( "Zombie.Idle" );
}

void CZombie :: AttackSound( void )
{
	// Play a random attack sound
	EmitSoundScript( "Zombie.Attack" );
}


//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//=========================================================
void CZombie :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
		case ZOMBIE_AE_ATTACK_RIGHT:
		{
			// do stuff for this event.
	//		ALERT( at_console, "Slash right!\n" );
			CBaseEntity *pHurt = CheckTraceHullAttack( 70, OneSlashDamage(), DMG_SLASH );
			if ( pHurt )
			{
				if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
				{
					pHurt->pev->punchangle.z = -18;
					pHurt->pev->punchangle.x = 5;
					pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() - gpGlobals->v_right * 100 );
				}
				// Play a random attack hit sound
				EmitSoundScript( "Zombie.AttackHit" );
			}
			else // Play a random attack miss sound
				EmitSoundScript( "Zombie.AttackMiss" );

			if (RANDOM_LONG(0,1))
				AttackSound();
		}
		break;

		case ZOMBIE_AE_ATTACK_LEFT:
		{
			// do stuff for this event.
	//		ALERT( at_console, "Slash left!\n" );
			CBaseEntity *pHurt = CheckTraceHullAttack( 70, OneSlashDamage(), DMG_SLASH );
			if ( pHurt )
			{
				if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
				{
					pHurt->pev->punchangle.z = 18;
					pHurt->pev->punchangle.x = 5;
					pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_right * 100 );
				}
				EmitSoundScript( "Zombie.AttackHit" );
			}
			else
				EmitSoundScript( "Zombie.AttackMiss" );

			if (RANDOM_LONG(0,1))
				AttackSound();
		}
		break;

		case ZOMBIE_AE_ATTACK_BOTH:
		{
			// do stuff for this event.
			CBaseEntity *pHurt = CheckTraceHullAttack( 70, BothSlashDamage(), DMG_SLASH );
			if ( pHurt )
			{
				if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
				{
					pHurt->pev->punchangle.x = 5;
					pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + gpGlobals->v_forward * -100 );
				}
				EmitSoundScript( "Zombie.AttackHit" );
			}
			else
				EmitSoundScript( "Zombie.AttackMiss" );

			if (RANDOM_LONG(0,1))
				AttackSound();
		}
		break;

		default:
			CBaseMonster::HandleAnimEvent( pEvent );
			break;
	}
}

//=========================================================
// Spawn
//=========================================================
void CZombie :: Spawn()
{
	Precache( );

	if (pev->model)
		SET_MODEL(ENT(pev), STRING(pev->model)); //LRC
	else
		SET_MODEL(ENT(pev), DefaultModel());
	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	m_bloodColor		= BLOOD_COLOR_GREEN;
	if (!pev->health) pev->health	= DefaultHealth();
	pev->view_ofs		= VEC_VIEW;// position of the eyes relative to monster's origin.
	m_flFieldOfView		= 0.5;// indicates the width of this monster's forward view cone ( as a dotproduct result )
	m_MonsterState		= MONSTERSTATE_NONE;
	m_afCapability		= bits_CAP_DOORS_GROUP;

	MonsterInit();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CZombie :: Precache()
{
	PrecacheSoundScript( SOUND_HOOK_ZOMBIE_DIE );
	if (pev->model)
		PRECACHE_MODEL((char*)STRING(pev->model)); //LRC
	else
		PRECACHE_MODEL(DefaultModel());

	PrecacheSoundScript( "Zombie.AttackHit", SOUND_NPC_ATTACK_HIT );
	PrecacheSoundScript( "Zombie.AttackMiss", SOUND_NPC_ATTACK_MISS );
	PrecacheSoundScript( SOUND_ATTACK );
	PrecacheSoundScript( SOUND_IDLE );
	PrecacheSoundScript( SOUND_ALERT );
	PrecacheSoundScript( SOUND_PAIN );
}	

//=========================================================
// AI Schedules Specific to this monster
//=========================================================



int CZombie::IgnoreConditions ( void )
{
	int iIgnore = CBaseMonster::IgnoreConditions();

	if ((m_Activity == ACT_MELEE_ATTACK1) || (m_Activity == ACT_MELEE_ATTACK1))
	{
#if 0
		if (pev->health < 20)
			iIgnore |= (bits_COND_LIGHT_DAMAGE|bits_COND_HEAVY_DAMAGE);
		else
#endif			
		if (m_flNextFlinch >= gpGlobals->time)
			iIgnore |= (bits_COND_LIGHT_DAMAGE|bits_COND_HEAVY_DAMAGE);
	}

	if ((m_Activity == ACT_SMALL_FLINCH) || (m_Activity == ACT_BIG_FLINCH))
	{
		if (m_flNextFlinch < gpGlobals->time)
			m_flNextFlinch = gpGlobals->time + ZOMBIE_FLINCH_DELAY;
	}

	return iIgnore;
	
}
