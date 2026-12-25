/*
env_dlight.cpp - light without a lightmap at any place, also on maps in the format BSP30
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include "user_messages.h"
#include "fx_flags.h"

extern DLL_GLOBAL BOOL g_fGameOver;

#define SF_DLIGHT_ONCE		1
#define SF_DLIGHT_ACTIVE		2
#define SF_DLIGHT_TRACK		4
#define SF_DLIGHT_ENTITY		8	// the place is the name of an entity, not a map value

constexpr float TRACK_INTERVAL = 0.1f;

class CEnvDLight : public CPointEntity
{
	DECLARE_CLASS( CEnvDLight, CPointEntity );
public:
	void Spawn( void );
	void Activate( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	void UpdateOnRemove( void );
	void SendInitialState( CBaseEntity *pPlayer );
	STATE GetState( void ) { return IsActive() ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	bool IsActive( void ) const { return FBitSet( pev->spawnflags, SF_DLIGHT_ACTIVE ) != 0; }
	bool FindPlace( void );
	int VisibleEntity( void );
	void TurnOn( CBaseEntity *pActivator );
	void TurnOff( void );
	void Send( CBaseEntity *pPlayer, int mode );

	Vector	m_vecPlace;
	EHANDLE	m_hActivator;
	EHANDLE	m_hEntity;
	float	m_flEnd;		// 0 is never
	bool	m_bPlaced;	// the place is known
};

LINK_ENTITY_TO_CLASS( env_dlight, CEnvDLight );

BEGIN_DATADESC( CEnvDLight )
	DEFINE_FIELD( m_vecPlace, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flEnd, FIELD_TIME ),
	DEFINE_FIELD( m_bPlaced, FIELD_BOOLEAN ),
END_DATADESC()

void CEnvDLight::Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	if( FStringNull( pev->targetname ))
		SetBits( pev->spawnflags, SF_DLIGHT_ACTIVE );
}

void CEnvDLight::Activate( void )
{
	// all entities exist now. After loading, everything is known already
	if( IsActive() && !m_bPlaced )
		TurnOn( this );
}

void CEnvDLight::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !ShouldToggle( useType, IsActive( )))
		return;

	if( IsActive( ))
		TurnOff();
	else TurnOn( pActivator );
}

bool CEnvDLight::FindPlace( void )
{
	if( FStringNull( pev->message ) || !FBitSet( pev->spawnflags, SF_DLIGHT_ENTITY ))
		return TryCalcLocus_Place( this, m_hActivator, pev->message, m_vecPlace );

	if( m_hEntity == NULL )
		m_hEntity = UTIL_FindEntityByTargetname( NULL, STRING( pev->message ), m_hActivator );
	if( m_hEntity == NULL )
		return false;
	m_vecPlace = m_hEntity->IsBSPModel() ? m_hEntity->Center() : m_hEntity->GetAbsOrigin();
	return true;
}

// the client moves the light with an entity that it knows
int CEnvDLight::VisibleEntity( void )
{
	if( m_hEntity == NULL || !FBitSet( pev->spawnflags, SF_DLIGHT_TRACK ) || m_hEntity->IsBSPModel( ))
		return 0;
	return ( m_hEntity->pev->modelindex && !FBitSet( m_hEntity->pev->effects, EF_NODRAW )) ? m_hEntity->entindex() : 0;
}

void CEnvDLight::TurnOn( CBaseEntity *pActivator )
{
	m_hActivator = pActivator;
	m_hEntity = NULL;
	m_bPlaced = FindPlace();
	if( !m_bPlaced )
	{
		ClearBits( pev->spawnflags, SF_DLIGHT_ACTIVE );
		return;
	}

	SetBits( pev->spawnflags, SF_DLIGHT_ACTIVE );
	m_flEnd = pev->health > 0.0f ? gpGlobals->time + pev->health : 0.0f;
	Send( NULL, DLIGHT_ON );
	if( FBitSet( pev->spawnflags, SF_DLIGHT_TRACK ) && !FStringNull( pev->message ))
		SetNextThink( TRACK_INTERVAL );
	else if( m_flEnd > 0.0f )
		SetNextThink( pev->health );
}

void CEnvDLight::TurnOff( void )
{
	ClearBits( pev->spawnflags, SF_DLIGHT_ACTIVE );
	Send( NULL, DLIGHT_OFF );
	DontThink();
}

void CEnvDLight::Think( void )
{
	if( m_flEnd > 0.0f && gpGlobals->time >= m_flEnd - 0.01f )
	{
		TurnOff();
		if( FBitSet( pev->spawnflags, SF_DLIGHT_ONCE ))
			UTIL_Remove( this );
		return;
	}

	const Vector old = m_vecPlace;
	if( FindPlace() && m_vecPlace != old )
		Send( NULL, DLIGHT_MOVE );
	SetNextThink( m_flEnd > 0.0f ? Q_min( TRACK_INTERVAL, Q_max( m_flEnd - gpGlobals->time, 0.01f )) : TRACK_INTERVAL );
}

void CEnvDLight::UpdateOnRemove( void )
{
	if( IsActive() && !g_fGameOver )
		TurnOff();
	BaseClass::UpdateOnRemove();
}

void CEnvDLight::SendInitialState( CBaseEntity *pPlayer )
{
	if( IsActive() && m_bPlaced )
		Send( pPlayer, DLIGHT_ON );
}

void CEnvDLight::Send( CBaseEntity *pPlayer, int mode )
{
	const int entity = VisibleEntity();
	if( mode == DLIGHT_MOVE && entity )
		return;

	MESSAGE_BEGIN( pPlayer ? MSG_ONE : MSG_ALL, gmsgDLight, NULL, pPlayer ? pPlayer->edict() : NULL );
		WRITE_SHORT( entindex( ));
		WRITE_BYTE( mode );
		if( mode != DLIGHT_OFF )
		{
			WRITE_COORD( m_vecPlace.x );
			WRITE_COORD( m_vecPlace.y );
			WRITE_COORD( m_vecPlace.z );
		}
		if( mode == DLIGHT_ON )
		{
			WRITE_SHORT( pev->renderamt );	// radius
			WRITE_BYTE( pev->rendercolor.x );
			WRITE_BYTE( pev->rendercolor.y );
			WRITE_BYTE( pev->rendercolor.z );
			WRITE_SHORT( entity );
		}
	MESSAGE_END();
}
