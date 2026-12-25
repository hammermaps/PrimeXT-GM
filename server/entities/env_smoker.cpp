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
// Gargantua
//=========================================================
#include	"env_smoker.h"

#include	"locus.h"
#include	"user_messages.h"
#include	"fx_flags.h"

#define SF_SMOKER_ACTIVE		1
#define SF_SMOKER_REPEATABLE	4
#define SF_SMOKER_DIRECTIONAL	8
#define SF_SMOKER_FADE		16

LINK_ENTITY_TO_CLASS( env_smoker, CSmoker );

BEGIN_DATADESC( CSmoker )
	DEFINE_KEYFIELD( m_iszPosition, FIELD_STRING, "position" ),
	DEFINE_KEYFIELD( m_iszDirection, FIELD_STRING, "direction" ),
	DEFINE_KEYFIELD( m_flScaleSpeed, FIELD_FLOAT, "scale_speed" ),
	DEFINE_KEYFIELD( m_iScaleUnit, FIELD_INTEGER, "scale_unit_type" ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bCounting, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flTotal, FIELD_FLOAT ),
END_DATADESC()

void CSmoker::Precache( void )
{
	m_iSprite = FStringNull( pev->model ) ? 0 : PRECACHE_MODEL( GetModel( ));
}

void CSmoker::Spawn( void )
{
	Precache();

	pev->movetype = MOVETYPE_NONE;
	pev->solid = SOLID_NOT;
	UTIL_SetSize(pev, g_vecZero, g_vecZero );
	pev->effects |= EF_NODRAW;

	if( pev->scale <= 0.0f )
		pev->scale = 10.0f;
	if( pev->framerate <= 0.0f )
		pev->framerate = 11.0f;
	if( pev->dmg_take <= 0.0f )
		pev->dmg_take = 0.1f;
	if( pev->dmg_save <= 0.0f )
		pev->dmg_save = 0.2f;

	if( FStringNull( pev->targetname ))
		SetBits( pev->spawnflags, SF_SMOKER_ACTIVE );
	if( FBitSet( pev->spawnflags, SF_SMOKER_ACTIVE ))
		pev->nextthink = gpGlobals->time + 0.1f;
}

void CSmoker::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;

	if( FStrEq( pkvd->szKeyName, "position" ))
		m_iszPosition = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "direction" ))
		m_iszDirection = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "scale_speed" ))
		m_flScaleSpeed = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "scale_unit_type" ))
		m_iScaleUnit = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CSmoker::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const bool active = FBitSet( pev->spawnflags, SF_SMOKER_ACTIVE ) != 0;

	if( !ShouldToggle( useType, active ))
		return;

	m_hActivator = pActivator;
	if( active )
	{
		ClearBits( pev->spawnflags, SF_SMOKER_ACTIVE );
		DontThink();
	}
	else
	{
		SetBits( pev->spawnflags, SF_SMOKER_ACTIVE );
		SetNextThink( 0 );
	}
}

// false if the entity it depends on does not exist at the moment
bool CSmoker::GetPlace( Vector &origin, Vector &direction, bool &directed )
{
	origin = GetAbsOrigin();
	directed = true;

	if( !FStringNull( m_iszPosition ) && !TryCalcLocus_Position( this, m_hActivator, STRING( m_iszPosition ), origin ))
		return false;

	if( !FStringNull( m_iszDirection ))
	{
		if( !TryCalcLocus_Velocity( this, m_hActivator, STRING( m_iszDirection ), direction ))
			return false;
	}
	else if( !FStringNull( pev->target ))
	{
		Vector target;
		if( !TryCalcLocus_Position( this, m_hActivator, GetTarget(), target ))
			return false;
		direction = target - origin;
	}
	else if( FBitSet( pev->spawnflags, SF_SMOKER_DIRECTIONAL ))
		direction = EntityToWorldTransform().VectorRotate( pev->movedir );
	else
		directed = false;

	if( directed )
		direction = direction.Normalize();
	return true;
}

void CSmoker::Think( void )
{
	Vector vecOrigin, vecDir;
	bool directed;

	if( !FBitSet( pev->spawnflags, SF_SMOKER_ACTIVE ))
		return;

	// not in Spawn, some code sets the health after it
	if( !m_bCounting )
	{
		m_flTotal = pev->health;
		m_bCounting = true;
	}

	if( GetPlace( vecOrigin, vecDir, directed ))
	{
		int flags = 0;
		if( directed )
			flags |= SMOKE_FL_DIRECTED;
		if( FBitSet( pev->spawnflags, SF_SMOKER_FADE ))
			flags |= SMOKE_FL_FADE;
		if( m_flScaleSpeed != 0.0f )
			flags |= SMOKE_FL_SCALE_SPEED;

		const float scale = pev->scale * RANDOM_FLOAT( 1.0f, 1.1f ) * ( m_iScaleUnit == 1 ? 1.0f : 0.1f );

		// lots of smoke
		MESSAGE_BEGIN( MSG_PVS, gmsgSmoke, vecOrigin );
			WRITE_BYTE( flags );
			WRITE_COORD( vecOrigin.x + RANDOM_FLOAT( -pev->dmg, pev->dmg ));
			WRITE_COORD( vecOrigin.y + RANDOM_FLOAT( -pev->dmg, pev->dmg ));
			WRITE_COORD( vecOrigin.z );
			WRITE_SHORT( m_iSprite ? m_iSprite : g_sModelIndexSmoke );
			WRITE_SHORT( bound( 1, (int)( scale * SMOKE_SCALE_UNIT ), 32767 ));
			WRITE_BYTE( bound( 1, (int)( pev->framerate + RANDOM_LONG( -1, 1 )), 255 ));
			WRITE_SHORT( pev->speed );
			WRITE_SHORT( pev->frags );
			WRITE_BYTE( pev->rendermode );
			WRITE_BYTE( bound( 0, (int)pev->renderamt, 255 ));
			WRITE_BYTE( pev->rendercolor.x );
			WRITE_BYTE( pev->rendercolor.y );
			WRITE_BYTE( pev->rendercolor.z );
			if( directed )
			{
				WRITE_COORD( vecDir.x );
				WRITE_COORD( vecDir.y );
				WRITE_COORD( vecDir.z );
			}
			if( m_flScaleSpeed != 0.0f )
				WRITE_SHORT( bound( -32767, (int)( m_flScaleSpeed * SMOKE_SCALE_UNIT ), 32767 ));
		MESSAGE_END();
	}

	// without a number, it smokes until it is turned off
	if( m_flTotal > 0.0f && --pev->health <= 0.0f )
	{
		if( FBitSet( pev->spawnflags, SF_SMOKER_REPEATABLE ))
		{
			pev->health = m_flTotal;
			ClearBits( pev->spawnflags, SF_SMOKER_ACTIVE );
		}
		else
			UTIL_Remove( this );
		return;
	}

	SetNextThink( RANDOM_FLOAT( pev->dmg_take, Q_max( pev->dmg_take, pev->dmg_save )));
}
