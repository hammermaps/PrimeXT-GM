/*
game_autosave.cpp - saves the game
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "gamerules.h"

class CGameAutosave : public CPointEntity
{
	DECLARE_CLASS( CGameAutosave, CPointEntity );
public:
	void Spawn( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
};

LINK_ENTITY_TO_CLASS( game_autosave, CGameAutosave );

void CGameAutosave::Spawn( void )
{
	if( g_pGameRules->IsMultiplayer( ))
	{
		REMOVE_ENTITY( edict( ));
		return;
	}
	BaseClass::Spawn();
}

void CGameAutosave::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const CBaseEntity *player = pActivator && pActivator->IsPlayer() ? pActivator : UTIL_PlayerByIndex( 1 );
	if( player && ( player->pev->deadflag != DEAD_NO || player->pev->health < pev->health ))
		return;	// a saved game must not be lost at once

	SERVER_COMMAND( "autosave\n" );
}
