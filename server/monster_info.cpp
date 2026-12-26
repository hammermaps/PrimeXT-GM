/*
monster_info.cpp - name and health of what the player looks at

sp_allowmonsterinfo and mp_allowmonsterinfo as in featureful: 0 nothing, 1 all monsters,
2 allies, 3 allies while the medkit is out. Brushes with the flag 32 are shown always.
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "user_messages.h"
#include "monster_info.h"
#include <cctype>
#include <cmath>
#include <string>

static constexpr float LINGER_TIME = 1.6f;
static constexpr float INFO_RANGE = 2048.0f;

static cvar_t sp_allowmonsterinfo = { "sp_allowmonsterinfo", "0", FCVAR_SERVER };
static cvar_t mp_allowmonsterinfo = { "mp_allowmonsterinfo", "0", FCVAR_SERVER };

// names that the class name does not give
static const struct
{
	const char *classname, *name;
} g_displayNames[] =
{
	{ "func_breakable", "Breakable" },
	{ "func_pushable", "Pushable" },
	{ "item_airtank", "Airtank" },
	{ "monster_alien_babyvoltigore", "Baby Voltigore" },
	{ "monster_alien_slave", "Alien Slave" },
	{ "monster_alien_tor", "Tor" },
	{ "monster_alien_voltigore", "Voltigore" },
	{ "monster_archerfish", "Archer" },
	{ "monster_babycrab", "Baby Headcrab" },
	{ "monster_babygarg", "Baby Gargantua" },
	{ "monster_barney", "Security Guard" },
	{ "monster_bigmomma", "Big Momma" },
	{ "monster_bullchicken", "Bullsquid" },
	{ "monster_drillsergeant", "Drill Sergeant" },
	{ "monster_geneworm", "Gene Worm" },
	{ "monster_gman", "G-man" },
	{ "monster_human_assassin", "Female Assassin" },
	{ "monster_human_grunt_ally", "Grunt" },
	{ "monster_human_medic_ally", "Medic Grunt" },
	{ "monster_human_torch_ally", "Torch Grunt" },
	{ "monster_hwgrunt", "Heavy Weapons Grunt" },
	{ "monster_miniturret", "Mini-Turret" },
	{ "monster_panther", "Panthereye" },
	{ "monster_pitdrone", "Pit Drone" },
	{ "monster_pitworm", "Pit Worm" },
	{ "monster_pitworm_up", "Pit Worm" },
	{ "monster_robogrunt", "Robo Grunt" },
	{ "monster_rosenberg", "Dr. Rosenberg" },
	{ "monster_sentry", "Sentry Turret" },
	{ "monster_shockroach", "Shock Roach" },
	{ "monster_shocktrooper", "Shock Trooper" },
	{ "monster_vortigaunt", "Alien Slave" },
	{ "monster_wheelchair", "Richard Keller" },
};

void MonsterInfo_RegisterCvars( void )
{
	CVAR_REGISTER( &sp_allowmonsterinfo );
	CVAR_REGISTER( &mp_allowmonsterinfo );
}

static std::string DisplayName( CBaseEntity *entity )
{
	if( !FStringNull( entity->m_iszDisplayName ))
		return STRING( entity->m_iszDisplayName );

	const char *classname = STRING( entity->pev->classname );
	for( const auto &entry : g_displayNames )
	{
		if( FStrEq( classname, entry.classname ))
			return entry.name;
	}

	if( strncmp( classname, "monster_", 8 ))
		return classname;

	std::string name = classname + 8;
	bool upper = true;
	for( char &c : name )
	{
		if( c == '_' )
			c = ' ';
		else if( upper )
			c = (char)std::toupper( (unsigned char)c );
		upper = c == ' ';
	}
	return name;
}

static bool IsShown( CBasePlayer *player, CBaseEntity *entity, bool &ally )
{
	CBaseMonster *monster = entity->MyMonsterPointer();
	ally = monster && !entity->IsPlayer() && monster->IRelationship( player ) == R_AL;

	if( entity->MustDisplayHUDInfo( ))
		return entity->pev->health > 0;

	if( !monster || entity->IsPlayer() || !entity->IsAlive( ))
		return false;

	const int allow = (int)( g_pGameRules->IsMultiplayer() ? mp_allowmonsterinfo.value : sp_allowmonsterinfo.value );
	switch( allow )
	{
	case 1:
		return true;
	case 2:
		return ally;
	case 3:
		return ally && player->m_pActiveItem && FClassnameIs( player->m_pActiveItem->pev, "weapon_medkit" );
	default:
		return false;
	}
}

static void Send( CBasePlayer *player, CBaseEntity *entity, int health, bool ally )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgMonsterInfo, NULL, player->pev );
		WRITE_BYTE( entity ? 1 : 0 );
		if( entity )
		{
			WRITE_BYTE( ( ally ? 1 : 0 ) | ( entity->MyMonsterPointer() ? 2 : 0 ));
			WRITE_STRING( DisplayName( entity ).c_str( ));
			WRITE_SHORT( health );
			WRITE_SHORT( (int)std::ceil( entity->pev->max_health ));
			WRITE_SHORT( (int)entity->pev->armorvalue );
		}
	MESSAGE_END();
}

void MonsterInfo_Update( CBasePlayer *pPlayer )
{
	UTIL_MakeVectors( pPlayer->pev->v_angle + pPlayer->pev->punchangle );
	const Vector start = pPlayer->EyePosition();
	TraceResult tr;
	UTIL_TraceLine( start, start + gpGlobals->v_forward * INFO_RANGE, dont_ignore_monsters, pPlayer->edict(), &tr );

	CBaseEntity *target = tr.flFraction < 1.0f && !FNullEnt( tr.pHit ) ? CBaseEntity::Instance( tr.pHit ) : NULL;
	bool ally = false;
	const bool shown = target && IsShown( pPlayer, target, ally );
	CBaseEntity *seen = pPlayer->m_hInfoTarget;

	if( shown )
		pPlayer->m_flInfoTime = gpGlobals->time;
	else if( seen && gpGlobals->time < pPlayer->m_flInfoTime + LINGER_TIME )
	{
		// keep it for a moment, with the current health
		target = seen;
		CBaseMonster *monster = seen->MyMonsterPointer();
		ally = monster && monster->IRelationship( pPlayer ) == R_AL;
	}
	else target = NULL;

	int health = 0;
	if( target && ( !target->MyMonsterPointer() || target->IsAlive( )))
		health = Q_max( (int)std::ceil( target->pev->health ), 0 );

	if( !target )
	{
		if( pPlayer->m_iInfoHealth >= 0 )
			Send( pPlayer, NULL, 0, false );
		pPlayer->m_hInfoTarget = NULL;
		pPlayer->m_iInfoHealth = -1;
		return;
	}

	if( target == seen && health == pPlayer->m_iInfoHealth )
		return;

	Send( pPlayer, target, health, ally );
	pPlayer->m_hInfoTarget = target;
	pPlayer->m_iInfoHealth = health;
}
