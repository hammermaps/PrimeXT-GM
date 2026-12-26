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
//=========================================================
// shock roach - the living weapon of the shock troopers
//=========================================================
#include "shockroach.h"
#include "player.h"
#include "entity_sounds.h"
#include "skill_values.h"

constexpr float FLIGHT_TIME = 0.2f;	// seconds without gravity after it has left the trooper
constexpr float SAFE_TIME = 2.0f;	// seconds in which it can't be killed

LINK_ENTITY_TO_CLASS( monster_shockroach, CShockRoach );

BEGIN_DATADESC( CShockRoach )
	DEFINE_FIELD( m_flBirthTime, FIELD_TIME ),
	DEFINE_FIELD( m_flDieTime, FIELD_TIME ),
	DEFINE_FIELD( m_fFromTrooper, FIELD_BOOLEAN ),
END_DATADESC()

static const sound_script_default_t SOUND_IDLE = { "Shockroach.Idle", CHAN_VOICE,
	{ "shockroach/shock_idle1.wav", "shockroach/shock_idle2.wav", "shockroach/shock_idle3.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_ALERT = { "Shockroach.Alert", CHAN_VOICE, { "shockroach/shock_angry.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_PAIN = { "Shockroach.Pain", CHAN_VOICE, { "shockroach/shock_flinch.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_LEAP = { "Shockroach.Leap", CHAN_WEAPON, { "shockroach/shock_jump1.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_ATTACK = { "Shockroach.Attack", CHAN_VOICE, { "shockroach/shock_jump2.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_DIE = { "Shockroach.Die", CHAN_VOICE, { "shockroach/shock_die.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_BITE = { "Shockroach.Bite", CHAN_WEAPON, { "shockroach/shock_bite.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };

void CShockRoach::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/w_shock_rifle.mdl" );
	for( const sound_script_default_t *sound : { &SOUND_IDLE, &SOUND_ALERT, &SOUND_PAIN, &SOUND_LEAP, &SOUND_ATTACK, &SOUND_DIE, &SOUND_BITE } )
		PrecacheSoundScript( *sound );
	PRECACHE_SOUND( "shockroach/shock_walk.wav" );	// played by the model
}

void CShockRoach::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/w_shock_rifle.mdl" );
	UTIL_SetSize( pev, Vector( -12.0f, -12.0f, 0.0f ), Vector( 12.0f, 12.0f, 4.0f ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_FLY;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	pev->effects = 0;
	if( !pev->health )
		pev->health = GetSkillValue( "shockroach_health" );
	pev->view_ofs = Vector( 0.0f, 0.0f, 20.0f );
	pev->yaw_speed = 5;
	m_flFieldOfView = 0.5f;
	m_MonsterState = MONSTERSTATE_NONE;

	m_flBirthTime = gpGlobals->time;
	const float lifespan = GetSkillValue( "shockroach_lifespan" );
	m_flDieTime = lifespan >= 0.0f ? gpGlobals->time + lifespan : 0.0f;
	m_fFromTrooper = !FNullEnt( pev->owner ) && FClassnameIs( pev->owner, "monster_shocktrooper" );

	MonsterInit();
}

void CShockRoach::MonsterThink( void )
{
	if( pev->movetype == MOVETYPE_FLY && gpGlobals->time - m_flBirthTime >= FLIGHT_TIME )
		pev->movetype = MOVETYPE_STEP;

	if( m_flDieTime && gpGlobals->time >= m_flDieTime && IsAlive( ))
	{
		m_flDieTime = 0.0f;
		CBaseMonster::TakeDamage( pev, pev, pev->health, DMG_GENERIC | DMG_NEVERGIB );
	}
	BaseClass::MonsterThink();
}

int CShockRoach::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( m_flDieTime && IsAlive() && gpGlobals->time < Q_min( m_flDieTime, m_flBirthTime + SAFE_TIME ))
		flDamage = Q_min( flDamage, Q_max( pev->health - 1.0f, 0.0f ));
	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

// Becomes the weapon of a player who has none yet.
bool CShockRoach::GiveAsWeapon( CBaseEntity *pOther )
{
	if( !pOther || !pOther->IsPlayer() || !pOther->IsAlive() || !IsAlive( ))
		return false;

	CBasePlayer *pPlayer = static_cast<CBasePlayer *>( pOther );
	if( pPlayer->HasNamedPlayerItem( "weapon_shockrifle" ))
		return false;
	pPlayer->GiveNamedItem( "weapon_shockrifle" );
	if( !pPlayer->HasNamedPlayerItem( "weapon_shockrifle" ))
		return false;	// not part of this game

	SetTouch( NULL );
	UTIL_Remove( this );
	return true;
}

void CShockRoach::LeapTouch( CBaseEntity *pOther )
{
	if( !GiveAsWeapon( pOther ))
		BaseClass::LeapTouch( pOther );
}

void CShockRoach::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !GiveAsWeapon( pCaller ))
		BaseClass::Use( pActivator, pCaller, useType, value );
}

int CShockRoach::ObjectCaps( void )
{
	const int caps = BaseClass::ObjectCaps();
	return pev->deadflag == DEAD_NO ? caps | FCAP_IMPULSE_USE | FCAP_ONLYDIRECT_USE : caps;
}

bool CShockRoach::IsUsefulFor( CBasePlayer *pPlayer )
{
	return pev->deadflag == DEAD_NO && !pPlayer->HasNamedPlayerItem( "weapon_shockrifle" );
}

BOOL CShockRoach::ShouldFadeOnDeath( void )
{
	if( m_fFromTrooper )	// not one of a monstermaker
		return FBitSet( pev->spawnflags, SF_MONSTER_FADECORPSE );
	return BaseClass::ShouldFadeOnDeath();
}

float CShockRoach::GetDamageAmount( void ) { return GetSkillValue( "shockroach_dmg_bite" ); }
void CShockRoach::IdleSound( void ) { EmitSoundScript( SOUND_IDLE.name ); }
void CShockRoach::AlertSound( void ) { EmitSoundScript( SOUND_ALERT.name ); }
void CShockRoach::PainSound( void ) { EmitSoundScript( SOUND_PAIN.name ); }
void CShockRoach::DeathSound( void ) { EmitSoundScript( SOUND_DIE.name ); }
void CShockRoach::LeapSound( void ) { EmitSoundScript( SOUND_LEAP.name ); }
void CShockRoach::AttackSound( void ) { EmitSoundScript( SOUND_ATTACK.name ); }
void CShockRoach::BiteSound( void ) { EmitSoundScript( SOUND_BITE.name ); }
