/*
env_energy_ball_trap.cpp - an energy ball that attacks a player who stays near it for too long
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "skill_values.h"

static const sound_script_default_t SOUND_DETECT = { "ZapTrap.Detect", CHAN_ITEM, { "ambience/alien_frantic.wav" }, 110, 0.8f, ATTN_STATIC };
static const sound_script_default_t SOUND_LAUNCH = { "ZapTrap.Launch", CHAN_WEAPON, { "debris/beamstart4.wav" }, PITCH_NORM, 1.0f, ATTN_STATIC };
static const char *const BALL_SPRITE = "sprites/xspark4.spr";

static const int MAX_AWARENESS = 20;

class CEnergyBallTrap : public CBaseEntity
{
	DECLARE_CLASS( CEnergyBallTrap, CBaseEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Spawn( void ) override;
	void Precache( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void Materialize( void );
	void DetectThink( void );

	DECLARE_DATADESC();

private:
	void Show( void );
	void Launch( CBaseEntity *target );

	float	m_radius = 0.0f;
	float	m_respawnTime = 0.0f;
	float	m_nextLook = 0.0f;
	int	m_awareness = 0;
	bool	m_started = false;
};

LINK_ENTITY_TO_CLASS( env_energy_ball_trap, CEnergyBallTrap );

BEGIN_DATADESC( CEnergyBallTrap )
	DEFINE_KEYFIELD( m_radius, FIELD_FLOAT, "radius" ),
	DEFINE_KEYFIELD( m_respawnTime, FIELD_FLOAT, "wait" ),
	DEFINE_FIELD( m_nextLook, FIELD_TIME ),
	DEFINE_FIELD( m_awareness, FIELD_INTEGER ),
	DEFINE_FIELD( m_started, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( Materialize ),
	DEFINE_FUNCTION( DetectThink ),
END_DATADESC()

void CEnergyBallTrap::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "radius" ))
		m_radius = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "wait" ))
		m_respawnTime = Q_atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnergyBallTrap::Precache( void )
{
	PRECACHE_MODEL( BALL_SPRITE );
	UTIL_PrecacheOther( "controller_head_ball" );
	PrecacheSoundScript( SOUND_DETECT );
	PrecacheSoundScript( SOUND_LAUNCH );
}

void CEnergyBallTrap::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	SET_MODEL( edict(), BALL_SPRITE );
	pev->rendermode = kRenderTransAdd;
	pev->rendercolor = Vector( 255, 255, 255 );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	SetBits( pev->effects, EF_NODRAW );

	// one with a name waits to be triggered
	if( FStringNull( pev->targetname ))
		Materialize();
}

void CEnergyBallTrap::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( useType != USE_OFF && !m_started )
		Materialize();
}

void CEnergyBallTrap::Materialize( void )
{
	m_started = true;
	m_awareness = 0;
	ClearBits( pev->effects, EF_NODRAW );
	Show();
	SetThink( &CEnergyBallTrap::DetectThink );
	m_nextLook = gpGlobals->time + 0.1f;
	SetNextThink( 0.1f );
}

// the ball grows and brightens with the attention of the trap
void CEnergyBallTrap::Show( void )
{
	const float factor = (float)m_awareness / MAX_AWARENESS;
	pev->scale = 1.0f + factor;
	pev->renderamt = 80.0f + 175.0f * Q_min( factor, 1.0f );
}

void CEnergyBallTrap::DetectThink( void )
{
	const int frames = MODEL_FRAMES( pev->modelindex );
	if( frames > 0 )
		pev->frame = fmod( pev->frame + 1.0f, (float)frames );

	if( m_nextLook <= gpGlobals->time )
	{
		const float radius = m_radius > 0.0f ? m_radius : SkillValue( "zaptrap_sense_radius" );
		m_nextLook = gpGlobals->time + ( m_awareness ? 0.1f : 0.2f );
		bool seen = false;

		for( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CBaseEntity *player = UTIL_PlayerByIndex( i );
			if( !player || !player->IsAlive( ))
				continue;

			const float distance = ( player->GetAbsOrigin() - GetAbsOrigin( )).Length();
			if( distance > radius )
				continue;

			TraceResult tr;
			UTIL_TraceLine( GetAbsOrigin(), player->Center(), dont_ignore_monsters, edict(), &tr );
			if( CBaseEntity::Instance( tr.pHit ) != player )
				continue;

			if( !m_awareness )
				EmitSoundScript( SOUND_DETECT.name );
			seen = true;
			m_awareness += distance <= radius / 3.0f ? 4 : 2;
			if( m_awareness >= MAX_AWARENESS )
			{
				Launch( player );
				return;
			}
			Show();
		}

		if( !seen && m_awareness > 0 )
		{
			if( !--m_awareness )
				StopSoundScript( SOUND_DETECT.name );
			Show();
		}
	}
	SetNextThink( 0.1f );
}

void CEnergyBallTrap::Launch( CBaseEntity *target )
{
	StopSoundScript( SOUND_DETECT.name );
	EmitSoundScript( SOUND_LAUNCH.name );
	SetBits( pev->effects, EF_NODRAW );

	CBaseEntity *ball = CBaseEntity::Create( "controller_head_ball", GetAbsOrigin(), GetAbsAngles(), edict() );
	if( CBaseMonster *monster = ball ? ball->MyMonsterPointer() : NULL )
	{
		monster->SetAbsVelocity( Vector( 0, 0, 32 ));
		monster->m_hEnemy = target;
	}

	SetThink( &CEnergyBallTrap::Materialize );
	SetNextThink( m_respawnTime > 0.0f ? m_respawnTime : SkillValue( "zaptrap_respawn_time" ));
}
