/*
locus_beam.cpp - creates a beam between two places each time it is activated
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include "beam.h"

#define SF_LOCUSBEAM_SINE	BIT( 10 )

class CLocusBeam : public CPointEntity
{
	DECLARE_CLASS( CLocusBeam, CPointEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	bool FindEnd( CBaseEntity *locus, string_t name, bool wantEntity, CBaseEntity *&entity, Vector &position );

	string_t	m_sprite = 0;
	string_t	m_childName = 0;
	string_t	m_start = 0;
	string_t	m_end = 0;
	int	m_width = 0;
	int	m_distortion = 0;
	float	m_frame = 0;
	int	m_scrollRate = 0;
	float	m_duration = 0;
	float	m_damage = 0;
	int	m_damageType = 0;
	int	m_startAttachment = 0;
	int	m_endAttachment = 0;
};

LINK_ENTITY_TO_CLASS( locus_beam, CLocusBeam );

BEGIN_DATADESC( CLocusBeam )
	DEFINE_KEYFIELD( m_sprite, FIELD_STRING, "m_iszSprite" ),
	DEFINE_KEYFIELD( m_childName, FIELD_STRING, "m_iszTargetName" ),
	DEFINE_KEYFIELD( m_start, FIELD_STRING, "m_iszStart" ),
	DEFINE_KEYFIELD( m_end, FIELD_STRING, "m_iszEnd" ),
	DEFINE_KEYFIELD( m_width, FIELD_INTEGER, "m_iWidth" ),
	DEFINE_KEYFIELD( m_distortion, FIELD_INTEGER, "m_iDistortion" ),
	DEFINE_KEYFIELD( m_frame, FIELD_FLOAT, "m_fFrame" ),
	DEFINE_KEYFIELD( m_scrollRate, FIELD_INTEGER, "m_iScrollRate" ),
	DEFINE_KEYFIELD( m_duration, FIELD_FLOAT, "m_fDuration" ),
	DEFINE_KEYFIELD( m_damage, FIELD_FLOAT, "m_fDamage" ),
	DEFINE_KEYFIELD( m_damageType, FIELD_INTEGER, "m_iDamageType" ),
	DEFINE_KEYFIELD( m_startAttachment, FIELD_INTEGER, "m_iStartAttachment" ),
	DEFINE_KEYFIELD( m_endAttachment, FIELD_INTEGER, "m_iEndAttachment" ),
END_DATADESC()

void CLocusBeam::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "m_iszSprite" ))
		m_sprite = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszTargetName" ))
		m_childName = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszStart" ))
		m_start = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszEnd" ))
		m_end = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iWidth" ))
		m_width = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iDistortion" ))
		m_distortion = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_fFrame" ))
		m_frame = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iScrollRate" ))
		m_scrollRate = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_fDuration" ))
		m_duration = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_fDamage" ))
		m_damage = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iDamageType" ))
		m_damageType = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iStartAttachment" ))
		m_startAttachment = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iEndAttachment" ))
		m_endAttachment = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CLocusBeam::Spawn( void )
{
	BaseClass::Spawn();
	Precache();
	m_startAttachment = bound( 0, m_startAttachment, 4 );
	m_endAttachment = bound( 0, m_endAttachment, 4 );
}

void CLocusBeam::Precache( void )
{
	if( FStringNull( m_sprite ))
		m_sprite = MAKE_STRING( "sprites/laserbeam.spr" );
	PRECACHE_MODEL( (char *)STRING( m_sprite ));
}

// one end of the beam: an entity or a position, both are here if the key is empty
bool CLocusBeam::FindEnd( CBaseEntity *locus, string_t name, bool wantEntity, CBaseEntity *&entity, Vector &position )
{
	if( wantEntity )
	{
		entity = FStringNull( name ) ? this : UTIL_FindEntityByTargetname( NULL, STRING( name ), locus );
		if( entity )
			position = entity->GetAbsOrigin();
		else
			ALERT( at_console, "locus_beam \"%s\": no entity \"%s\"\n", GetTargetname(), STRING( name ));
		return entity != NULL && entity != this;	// clients do not know this entity, it has no model
	}
	position = GetAbsOrigin();
	return FStringNull( name ) || TryCalcLocus_Position( this, locus, STRING( name ), position );
}

void CLocusBeam::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	enum { ENTITY_ENTITY = 0, POINT_ENTITY, POINT_POINT, POINT_OFFSET };
	CBaseEntity *startEntity = NULL, *endEntity = NULL;
	Vector start, end;
	const int type = pev->impulse;

	if( type < ENTITY_ENTITY || type > POINT_OFFSET )
	{
		ALERT( at_error, "locus_beam \"%s\": unknown type %d\n", GetTargetname(), type );
		return;
	}

	// an empty start is this place, which is a point
	const bool fromEntity = type == ENTITY_ENTITY && !FStringNull( m_start );
	const bool toEntity = type <= POINT_ENTITY && !FStringNull( m_end );
	if( !FindEnd( pActivator, m_start, fromEntity, startEntity, start ))
		return;
	if( type == POINT_OFFSET )
	{
		if( !TryCalcLocus_Velocity( this, pActivator, STRING( m_end ), end ))
			return;
		end += start;
	}
	else if( !FindEnd( pActivator, m_end, toEntity, endEntity, end ))
		return;

	CBeam *beam = CBeam::BeamCreate( STRING( m_sprite ), m_width );
	if( startEntity && endEntity )
	{
		beam->EntsInit( startEntity->entindex(), endEntity->entindex( ));
		beam->SetStartAttachment( m_startAttachment );
		beam->SetEndAttachment( m_endAttachment );
	}
	else if( startEntity || endEntity )
	{
		beam->PointEntInit( startEntity ? end : start, ( startEntity ? startEntity : endEntity )->entindex( ));
		beam->SetEndAttachment( startEntity ? m_startAttachment : m_endAttachment );
	}
	else beam->PointsInit( start, end );

	int flags = 0;
	if( FBitSet( pev->spawnflags, SF_BEAM_SHADEIN )) flags |= BEAM_FSHADEIN;
	if( FBitSet( pev->spawnflags, SF_BEAM_SHADEOUT )) flags |= BEAM_FSHADEOUT;
	if( FBitSet( pev->spawnflags, SF_BEAM_SOLID )) flags |= BEAM_FSOLID;
	if( FBitSet( pev->spawnflags, SF_LOCUSBEAM_SINE )) flags |= BEAM_FSINE;

	beam->SetColor( pev->rendercolor.x, pev->rendercolor.y, pev->rendercolor.z );
	beam->SetBrightness( pev->renderamt );
	beam->SetNoise( m_distortion );
	beam->SetFrame( m_frame );
	beam->SetScrollRate( m_scrollRate );
	beam->SetFlags( flags );
	beam->pev->spawnflags |= pev->spawnflags & ( SF_BEAM_RING | SF_BEAM_SPARKSTART | SF_BEAM_SPARKEND | SF_BEAM_DECALS );
	beam->pev->targetname = m_childName;

	if( m_damage != 0.0f )
	{
		TraceResult tr;
		UTIL_TraceLine( start, end, dont_ignore_monsters, startEntity ? startEntity->edict() : NULL, &tr );
		CBaseEntity *hit = tr.flFraction < 1.0f ? CBaseEntity::Instance( tr.pHit ) : NULL;
		if( hit && m_damage < 0.0f )
			hit->TakeHealth( -m_damage, DMG_GENERIC );
		else if( hit )
			hit->TakeDamage( pev, pActivator ? pActivator->pev : pev, m_damage, m_damageType );
	}
	if( m_duration > 0.0f )
		beam->LiveForTime( m_duration );
	if( !FStringNull( pev->target ))
		UTIL_FireTargets( pev->target, beam, this, USE_TOGGLE );
}
