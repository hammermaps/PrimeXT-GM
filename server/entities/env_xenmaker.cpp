/*
env_xenmaker.cpp - a portal of Sven Co-op maps: a monster appears in a flash of beams
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "env_sprite.h"
#include "beam.h"

#define SF_XENMAKER_TRYONCE	BIT( 0 )
#define SF_XENMAKER_NOSPAWN	BIT( 1 )

static const char *const SPRITE_START = "sprites/fexplo1.spr";
static const char *const SPRITE_END = "sprites/xflare1.spr";
static const char *const BEAM_SPRITE = "sprites/lgtning.spr";

static const sound_script_default_t SOUND_PORTAL = { "XenMaker.Portal", CHAN_ITEM, { "debris/beamstart2.wav", "debris/beamstart7.wav" }};

class CEnvXenMaker : public CPointEntity
{
	DECLARE_CLASS( CEnvXenMaker, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Spawn( void ) override { Precache(); }
	void Precache( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override { TrySpawn(); }
	void TrySpawn( void );

	DECLARE_DATADESC();

private:
	void Flash( void );

	string_t	m_monster = 0;
	float	m_beamRadius = 256.0f;
	int	m_beamCount = 8;
	int	m_beamAlpha = 220;
	Vector	m_beamColor = Vector( 197, 243, 169 );
	Vector	m_startColor = Vector( 77, 210, 130 );
	int	m_startAlpha = 255;
	float	m_startScale = 1.0f;
	Vector	m_endColor = Vector( 185, 242, 214 );
	int	m_endAlpha = 255;
	float	m_endScale = 1.0f;
};

LINK_ENTITY_TO_CLASS( env_xenmaker, CEnvXenMaker );

BEGIN_DATADESC( CEnvXenMaker )
	DEFINE_KEYFIELD( m_monster, FIELD_STRING, "monstertype" ),
	DEFINE_KEYFIELD( m_beamRadius, FIELD_FLOAT, "m_flBeamRadius" ),
	DEFINE_KEYFIELD( m_beamCount, FIELD_INTEGER, "m_iBeamCount" ),
	DEFINE_KEYFIELD( m_beamAlpha, FIELD_INTEGER, "m_iBeamAlpha" ),
	DEFINE_KEYFIELD( m_beamColor, FIELD_VECTOR, "m_vBeamColor" ),
	DEFINE_KEYFIELD( m_startColor, FIELD_VECTOR, "m_vStartSpriteColor" ),
	DEFINE_KEYFIELD( m_startAlpha, FIELD_INTEGER, "m_iStartSpriteAlpha" ),
	DEFINE_KEYFIELD( m_startScale, FIELD_FLOAT, "m_flStartSpriteScale" ),
	DEFINE_KEYFIELD( m_endColor, FIELD_VECTOR, "m_vEndSpriteColor" ),
	DEFINE_KEYFIELD( m_endAlpha, FIELD_INTEGER, "m_iEndSpriteAlpha" ),
	DEFINE_KEYFIELD( m_endScale, FIELD_FLOAT, "m_flEndSpriteScale" ),
	DEFINE_FUNCTION( TrySpawn ),
END_DATADESC()

void CEnvXenMaker::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	const char *key = pkvd->szKeyName, *value = pkvd->szValue;

	if( FStrEq( key, "monstertype" )) m_monster = ALLOC_STRING( value );
	else if( FStrEq( key, "m_flBeamRadius" )) m_beamRadius = Q_atof( value );
	else if( FStrEq( key, "m_iBeamCount" )) m_beamCount = Q_atoi( value );
	else if( FStrEq( key, "m_iBeamAlpha" )) m_beamAlpha = Q_atoi( value );
	else if( FStrEq( key, "m_vBeamColor" )) UTIL_StringToVector( m_beamColor, value );
	else if( FStrEq( key, "m_vStartSpriteColor" )) UTIL_StringToVector( m_startColor, value );
	else if( FStrEq( key, "m_iStartSpriteAlpha" )) m_startAlpha = Q_atoi( value );
	else if( FStrEq( key, "m_flStartSpriteScale" )) m_startScale = Q_atof( value );
	else if( FStrEq( key, "m_vEndSpriteColor" )) UTIL_StringToVector( m_endColor, value );
	else if( FStrEq( key, "m_iEndSpriteAlpha" )) m_endAlpha = Q_atoi( value );
	else if( FStrEq( key, "m_flEndSpriteScale" )) m_endScale = Q_atof( value );
	// accepted for the maps of Sven Co-op, the flash has no own light and frame rate
	else if( FStrEq( key, "m_flLightRadius" ) || FStrEq( key, "m_vLightColor" ) || FStrEq( key, "m_flStartSpriteFramerate" ) || FStrEq( key, "m_flEndSpriteFramerate" )) {}
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnvXenMaker::Precache( void )
{
	PRECACHE_MODEL( SPRITE_START );
	PRECACHE_MODEL( SPRITE_END );
	PRECACHE_MODEL( BEAM_SPRITE );
	PrecacheSoundScript( SOUND_PORTAL );
	if( !FBitSet( pev->spawnflags, SF_XENMAKER_NOSPAWN ) && !FStringNull( m_monster ))
		UTIL_PrecacheOther( STRING( m_monster ));
}

void CEnvXenMaker::TrySpawn( void )
{
	if( !FBitSet( pev->spawnflags, SF_XENMAKER_NOSPAWN ) && !FStringNull( m_monster ))
	{
		const Vector origin = GetAbsOrigin();
		TraceResult tr;
		UTIL_TraceLine( origin, origin - Vector( 0, 0, 2048 ), ignore_monsters, edict(), &tr );

		CBaseEntity *blocking[1];
		if( UTIL_EntitiesInBox( blocking, 1, Vector( origin.x - 34, origin.y - 34, tr.vecEndPos.z ), origin + Vector( 34, 34, 0 ), FL_CLIENT|FL_MONSTER ))
		{
			if( !FBitSet( pev->spawnflags, SF_XENMAKER_TRYONCE ))
			{
				SetThink( &CEnvXenMaker::TrySpawn );
				SetNextThink( 0.3f );
			}
			return;
		}

		CBaseEntity *monster = CBaseEntity::Create( const_cast<char *>( STRING( m_monster )), origin, GetAbsAngles( ));
		if( !monster )
			ALERT( at_error, "env_xenmaker \"%s\": cannot create \"%s\"\n", GetTargetname(), STRING( m_monster ));
	}

	SetThink( NULL );
	Flash();
}

void CEnvXenMaker::Flash( void )
{
	const Vector origin = GetAbsOrigin();

	CSprite *start = CSprite::SpriteCreate( SPRITE_START, origin, TRUE );
	start->SetTransparency( kRenderTransAdd, (int)m_startColor.x, (int)m_startColor.y, (int)m_startColor.z, m_startAlpha, kRenderFxNoDissipation );
	start->SetScale( m_startScale );
	start->AnimateAndDie( 12.0f );

	CSprite *end = CSprite::SpriteCreate( SPRITE_END, origin, TRUE );
	end->SetTransparency( kRenderTransAdd, (int)m_endColor.x, (int)m_endColor.y, (int)m_endColor.z, m_endAlpha, kRenderFxNoDissipation );
	end->SetScale( m_endScale );
	end->AnimateAndDie( 12.0f );

	for( int i = 0; i < Q_min( m_beamCount, 32 ); i++ )
	{
		const Vector direction = Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 )).Normalize();
		TraceResult tr;
		UTIL_TraceLine( origin, origin + direction * m_beamRadius, ignore_monsters, edict(), &tr );

		CBeam *beam = CBeam::BeamCreate( BEAM_SPRITE, 25 );
		beam->PointsInit( origin, tr.vecEndPos );
		beam->SetColor( (int)m_beamColor.x, (int)m_beamColor.y, (int)m_beamColor.z );
		beam->SetBrightness( m_beamAlpha );
		beam->SetNoise( 50 );
		beam->LiveForTime( RANDOM_FLOAT( 0.3f, 1.2f ));
	}

	EmitSoundScript( SOUND_PORTAL.name );
}
