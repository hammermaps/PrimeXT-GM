/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/

// The young of the gargantua: smaller flames and stomps, any weapon hurts it and it dies like other animals.
// Ported from halflife-featureful.
#include "gargantua.h"
#include "gargantua_stomp.h"
#include "entity_sounds.h"
#include "skill_values.h"

constexpr int BABYGARG_AE_KICK = 7;

#define BABYGARG( name ) "babygarg/gar_" name ".wav"

static const sound_script_default_t SOUNDS[] =
{
	{ "BabyGarg.BeamAttackOn", CHAN_BODY, { BABYGARG( "flameon1" ) } },
	{ "BabyGarg.BeamAttackRun", CHAN_WEAPON, { BABYGARG( "flamerun1" ) } },
	{ "BabyGarg.BeamAttackOff", CHAN_WEAPON, { BABYGARG( "flameoff1" ) } },
	{ "BabyGarg.Footstep", CHAN_BODY, { BABYGARG( "step1" ), BABYGARG( "step2" ) }, { 90, 110 } },
	{ "BabyGarg.Idle", CHAN_VOICE, { BABYGARG( "idle1" ), BABYGARG( "idle2" ), BABYGARG( "idle3" ), BABYGARG( "idle4" ), BABYGARG( "idle5" ) } },
	{ "BabyGarg.Alert", CHAN_VOICE, { BABYGARG( "alert1" ), BABYGARG( "alert2" ), BABYGARG( "alert3" ) } },
	{ "BabyGarg.Pain", CHAN_VOICE, { BABYGARG( "pain1" ), BABYGARG( "pain2" ), BABYGARG( "pain3" ) } },
	{ "BabyGarg.Die", CHAN_VOICE, { BABYGARG( "die1" ), BABYGARG( "die2" ) } },
	{ "BabyGarg.Attack", CHAN_VOICE, { BABYGARG( "attack1" ), BABYGARG( "attack2" ), BABYGARG( "attack3" ) } },
	{ "BabyGarg.StompSound", CHAN_WEAPON, { BABYGARG( "stomp1" ) }, { 90, 110 } },
	{ "BabyGarg.Breath", CHAN_VOICE, { BABYGARG( "breathe1" ), BABYGARG( "breathe2" ), BABYGARG( "breathe3" ) }, { 90, 110 } },
	{ "BabyGarg.AttackHit", CHAN_WEAPON, { "zombie/claw_strike1.wav", "zombie/claw_strike2.wav", "zombie/claw_strike3.wav" }, { 60, 75 } },
	{ "BabyGarg.AttackMiss", CHAN_WEAPON, { "zombie/claw_miss1.wav", "zombie/claw_miss2.wav" }, { 60, 75 } },
};

class CBabyGargantua : public CGargantua
{
	DECLARE_CLASS( CBabyGargantua, CGargantua );
public:
	void Precache( void ) override;
	void SetYawSpeed( void ) override { pev->yaw_speed = ( m_Activity == ACT_TURN_LEFT || m_Activity == ACT_TURN_RIGHT ) ? 180 : 100; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void PainSound( void ) override { EmitSoundScript( "BabyGarg.Pain" ); }
	void DeathSound( void ) override { EmitSoundScript( "BabyGarg.Die" ); }
	void IdleSound( void ) override { EmitSoundScript( "BabyGarg.Idle" ); }
	void AlertSound( void ) override { EmitSoundScript( "BabyGarg.Alert" ); }

	// no armour and no explosion
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
	}
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override
	{
		return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
	}
	void Killed( entvars_t *pevAttacker, int iGib ) override;

protected:
	const traits_t &Traits( void ) override;
	float HealthOfKind( void ) override { return GetSkillValue( "babygargantua_health" ); }
	float SlashDamage( void ) override { return GetSkillValue( "babygargantua_dmg_slash" ); }
	float FireDamage( void ) override { return GetSkillValue( "babygargantua_dmg_fire" ); }
	float StompDamage( void ) override { return GetSkillValue( "babygargantua_dmg_stomp" ); }
	void StyleStomp( CBaseEntity *pStomp ) override;

private:
	void Strike( bool kick );
};

LINK_ENTITY_TO_CLASS( monster_babygarg, CBabyGargantua );

const CGargantua::traits_t &CBabyGargantua::Traits( void )
{
	static const traits_t traits = { "models/babygarg.mdl", "BabyGarg", 32.0f, 100.0f, 165.0f, 120, 70, 0.5f };
	return traits;
}

void CBabyGargantua::Precache( void )
{
	BaseClass::Precache();
	for( const sound_script_default_t &sound : SOUNDS )
		PrecacheSoundScript( sound );
	PRECACHE_MODEL( "sprites/flare3.spr" );
}

void CBabyGargantua::StyleStomp( CBaseEntity *pStomp )
{
	pStomp->pev->model = MAKE_STRING( "sprites/flare3.spr" );
	pStomp->pev->rendercolor = Vector( 225, 170, 80 );
	pStomp->pev->frags = 0.5f;	// size of the sprites
}

void CBabyGargantua::Strike( bool kick )
{
	CBaseEntity *pHurt = GargantuaCheckTraceHullAttack( kick ? 85.0f : 90.0f, (int)SlashDamage(), DMG_SLASH );
	if( !pHurt )
	{
		EmitSoundScript( "BabyGarg.AttackMiss" );
		return;
	}

	if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
	{
		pHurt->pev->punchangle = kick ? Vector( 20, 0, 0 ) : Vector( -20, -20, 20 );
		const Vector push = kick ? gpGlobals->v_forward * 200.0f + gpGlobals->v_up * 100.0f : gpGlobals->v_right * -80.0f;
		pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + push );
	}
	EmitSoundScript( "BabyGarg.AttackHit" );
}

void CBabyGargantua::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case GARG_AE_SLASH_LEFT:
		Strike( false );
		break;
	case BABYGARG_AE_KICK:
		Strike( true );
		break;
	case GARG_AE_LEFT_FOOT:
	case GARG_AE_RIGHT_FOOT:
		UTIL_ScreenShake( GetAbsOrigin(), 2.0f, 3.0f, 1.0f, 400.0f );
		EmitSoundScript( "BabyGarg.Footstep" );
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

void CBabyGargantua::StartTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_DIE )
		CBaseMonster::StartTask( pTask );
	else
		BaseClass::StartTask( pTask );
}

void CBabyGargantua::RunTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_DIE )
		CBaseMonster::RunTask( pTask );
	else
		BaseClass::RunTask( pTask );
}

void CBabyGargantua::Killed( entvars_t *pevAttacker, int iGib )
{
	EyeOff();
	FlameDestroy();
	RemoveEyes();
	CBaseMonster::Killed( pevAttacker, iGib );
}
