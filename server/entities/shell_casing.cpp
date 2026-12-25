/*
shell_casing.cpp - ejected shells as PhysX bodies
Copyright (C) 2026 PrimeXT contributors

SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "game.h"
#include "gamerules.h"
#include "shell_casing.h"

class CShellCasing : public CBaseEntity
{
	DECLARE_CLASS( CShellCasing, CBaseEntity );
public:
	DECLARE_DATADESC();

	int ObjectCaps() { return FCAP_DONT_SAVE; }
	void Touch( CBaseEntity *pOther );

	int m_iSound;
	float m_flNextSound;
};

BEGIN_DATADESC( CShellCasing )
	DEFINE_FIELD( m_iSound, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextSound, FIELD_TIME ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( physics_shell, CShellCasing );

static const char *const g_brassSounds[] = { "player/pl_shell1.wav", "player/pl_shell2.wav", "player/pl_shell3.wav" };
static const char *const g_shotSounds[] = { "weapons/sshell1.wav", "weapons/sshell2.wav", "weapons/sshell3.wav" };

void PrecacheShellCasings( void )
{
	for( const char *sound : g_brassSounds )
		PRECACHE_SOUND( sound );
	for( const char *sound : g_shotSounds )
		PRECACHE_SOUND( sound );
}

void CShellCasing::Touch( CBaseEntity *pOther )
{
	const float speed = GetAbsVelocity().Length();
	if( speed < 40.0f || gpGlobals->time < m_flNextSound )
		return;
	m_flNextSound = gpGlobals->time + 0.2f;

	const char *const *sounds = m_iSound == TE_BOUNCE_SHOTSHELL ? g_shotSounds : g_brassSounds;
	EMIT_SOUND( edict(), CHAN_BODY, sounds[RANDOM_LONG( 0, 2 )], Q_min( speed / 250.0f, 0.8f ), ATTN_NORM );
}

bool UTIL_ThrowPhysicsShell( const Vector &origin, const Vector &velocity, float yaw, int modelIndex, int soundType )
{
	const int limit = (int)g_physics_shells.value;
	model_t *model = (model_t *)MODEL_HANDLE( modelIndex );

	if( limit <= 0 || g_pGameRules->IsMultiplayer() || !WorldPhysic->Initialized( )
		|| !model || model->type != mod_studio || UTIL_PointContents( origin ) == CONTENTS_SOLID )
		return false;

	// the oldest one goes if there are too many
	CBaseEntity *pOther = NULL, *pOldest = NULL;
	int count = 0;
	while(( pOther = UTIL_FindEntityByClassname( pOther, "physics_shell" )) != NULL )
	{
		if( FBitSet( pOther->pev->flags, FL_KILLME ))
			continue;
		if( !pOldest || pOther->pev->animtime < pOldest->pev->animtime )
			pOldest = pOther;
		count++;
	}
	if( count >= limit && pOldest )
		UTIL_Remove( pOldest );

	CShellCasing *pShell = GetClassPtr( (CShellCasing *)NULL );
	pShell->pev->classname = MAKE_STRING( "physics_shell" );
	pShell->pev->animtime = gpGlobals->time;
	pShell->pev->movetype = MOVETYPE_BOUNCE;
	pShell->pev->solid = SOLID_NOT;
	pShell->m_iSound = soundType;
	SET_MODEL( pShell->edict(), model->name );
	UTIL_SetSize( pShell->pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pShell, origin );
	pShell->SetAbsAngles( Vector( 0.0f, yaw, 0.0f ));
	pShell->SetAbsVelocity( velocity );
	pShell->SetLocalAvelocity( Vector( RANDOM_FLOAT( -9, 9 ), RANDOM_FLOAT( -4, 4 ), RANDOM_FLOAT( -4, 4 )));	// radians

	if( !WorldPhysic->CreateBodyFromEntity( pShell ))
	{
		UTIL_Remove( pShell );
		return false;
	}

	pShell->pev->movetype = MOVETYPE_PHYSIC;
	WorldPhysic->MakeDebris( pShell );
	pShell->SetThink( &CBaseEntity::SUB_Remove );
	pShell->SetNextThink( 10.0f );
	return true;
}
