/*
env_mirror.cpp - brush that is a mirror whatever texture it has
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "fx_flags.h"

class CEnvMirror : public CBaseEntity
{
	DECLARE_CLASS( CEnvMirror, CBaseEntity );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	STATE GetState( void ) { return IsActive() ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	bool IsActive( void ) const { return pev->body != MIRROR_OFF; }
	void SetActive( bool active );

	int		m_iRenderMode;	// while it is off, a mirror itself is always solid
};

LINK_ENTITY_TO_CLASS( env_mirror, CEnvMirror );

BEGIN_DATADESC( CEnvMirror )
	DEFINE_FIELD( m_iRenderMode, FIELD_INTEGER ),
END_DATADESC()

void CEnvMirror::KeyValue( KeyValueData *pkvd )
{
	// distance of the models that the original shows, here everything is visible
	if( FStrEq( pkvd->szKeyName, "radius" ))
		pkvd->fHandled = TRUE;
	else BaseClass::KeyValue( pkvd );
}

// the client finds the faces in the list of entities of the map
void CEnvMirror::Spawn( void )
{
	pev->flags |= FL_WORLDBRUSH;
	SetLocalAngles( g_vecZero );
	pev->movetype = MOVETYPE_PUSH;	// so it doesn't get pushed by anything
	pev->solid = SOLID_BSP;
	SET_MODEL( edict(), GetModel( ));
	RelinkEntity( TRUE );

	m_iRenderMode = pev->rendermode ? pev->rendermode : kRenderTransTexture;
	SetActive( true );
}

void CEnvMirror::SetActive( bool active )
{
	pev->body = active ? 0 : MIRROR_OFF;
	pev->rendermode = active ? kRenderNormal : m_iRenderMode;
}

void CEnvMirror::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( ShouldToggle( useType, IsActive( )))
		SetActive( !IsActive( ));
}
