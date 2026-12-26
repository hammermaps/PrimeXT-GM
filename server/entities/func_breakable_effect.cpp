/*
func_breakable_effect.cpp - pieces and sound of a breakable without a breakable
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "func_break.h"
#include "locus.h"

#define SF_BREAKEFFECT_REPEATABLE	1

class CBreakableEffect : public CBreakable
{
	DECLARE_CLASS( CBreakableEffect, CBreakable );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int TakeDamage( entvars_t *, entvars_t *, float, int ) override { return 0; }

	DECLARE_DATADESC();

	string_t m_iszPosition;	// map value, see locus.h
};

LINK_ENTITY_TO_CLASS( func_breakable_effect, CBreakableEffect );

BEGIN_DATADESC( CBreakableEffect )
	DEFINE_KEYFIELD( m_iszPosition, FIELD_STRING, "position" ),
END_DATADESC()

void CBreakableEffect::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "position" ))
	{
		m_iszPosition = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		BaseClass::KeyValue( pkvd );
}

void CBreakableEffect::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	SET_MODEL( edict(), GetModel( ));	// for the size
	pev->effects |= EF_NODRAW;
}

void CBreakableEffect::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector center = Center();

	if( !FStringNull( m_iszPosition ) && !TryCalcLocus_Position( this, pActivator, STRING( m_iszPosition ), center ))
		return;

	int flags = GibFlags( m_Material );
	if( FBitSet( pev->spawnflags, SF_BREAK_SMOKE_TRAILS ))
		flags |= BREAK_SMOKE;
	if( FBitSet( pev->spawnflags, SF_BREAK_TRANSPARENT_GIBS ))
		flags |= BREAK_TRANS;

	BreakSound( this, m_Material );
	ThrowGibs( center, pev->size, g_vecZero, m_idShard, m_iGibs, flags, m_flGibScale );

	if( !FBitSet( pev->spawnflags, SF_BREAKEFFECT_REPEATABLE ))
	{
		// the sound would stop with the entity
		SetThink( &CBaseEntity::SUB_Remove );
		SetNextThink( 0.1f );
		pev->targetname = NULL_STRING;
	}
}
