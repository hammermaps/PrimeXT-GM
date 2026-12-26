/*
 * Console commands to inspect and test entities, and the feed for the
 * in-game entity icons of the client (client/entity_debug.cpp).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "client.h"
#include "user_messages.h"
#include "entity_debug.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "monsters/squadmonster.h"

// ALERT is silent with "developer 0", but these commands exist for their output
static void EntityPrint( const char *format, ... )
{
	char text[1024];
	va_list args;

	va_start( args, format );
	Q_vsnprintf( text, sizeof( text ), format, args );
	va_end( args );
	g_engfuncs.pfnServerPrint( text );
}

// entity_show: 0 off, 1 icons, 2 icons and names, 3 icons, names and boxes
static cvar_t entity_show = { "entity_show", "0", 0 };
static cvar_t entity_show_range = { "entity_show_range", "1024", 0 };
static cvar_t entity_show_filter = { "entity_show_filter", "", 0 };

static constexpr size_t kMaxShown = 128;		// nearest entities around the player
static constexpr int kMaxMessagesPerUpdate = 12;	// keeps the reliable channel small
static constexpr float kUpdateInterval = 0.1f;
static constexpr float kResendInterval = 5.0f;		// covers a client which was not ready yet
static constexpr size_t kMaxNameLength = 39;

struct ShownEntity
{
	std::string	state;
	float		sentTime;
};

static std::map<int, ShownEntity> g_shown;
static float g_nextUpdate;

static CBaseEntity *EntityAt( int index )
{
	if( index < 0 || index >= gpGlobals->maxEntities )
		return NULL;
	edict_t *ent = INDEXENT( index );
	if( !ent || ent->free || !ent->pvPrivateData )
		return NULL;
	return CBaseEntity::Instance( ent );
}

static CBaseEntity *DebugPlayer( void )
{
	CBaseEntity *player = EntityAt( 1 );
	return ( player && player->IsPlayer( )) ? player : NULL;
}

// brush entities usually have their origin at zero
static Vector EntityCenter( const CBaseEntity *ent )
{
	if( ent->pev->solid == SOLID_BSP || STRING( ent->pev->model )[0] == '*' )
		return ( ent->pev->absmin + ent->pev->absmax ) * 0.5f;
	return ent->GetAbsOrigin();
}

// exact name, or the beginning of it with a trailing '*'
static bool NameMatches( const char *name, const char *pattern )
{
	const size_t length = strlen( pattern );
	if( length && pattern[length - 1] == '*' )
		return Q_strnicmp( name, pattern, length - 1 ) == 0 || length == 1;
	return Q_stricmp( name, pattern ) == 0;
}

static bool EntityMatches( const CBaseEntity *ent, const char *pattern )
{
	return NameMatches( ent->GetClassname(), pattern ) || NameMatches( ent->GetTargetname(), pattern );
}

// the entity closest to the crosshair, point entities included
static CBaseEntity *EntityInView( void )
{
	CBaseEntity *player = DebugPlayer();
	if( !player )
		return NULL;

	UTIL_MakeVectors( player->pev->v_angle );
	const Vector eye = player->EyePosition();
	const Vector forward = gpGlobals->v_forward;
	TraceResult tr;
	UTIL_TraceLine( eye, eye + forward * 8192.0f, dont_ignore_monsters, player->edict(), &tr );
	const float wall = ( tr.vecEndPos - eye ).Length();

	CBaseEntity *best = NULL;
	float bestCos = 0.995f;	// about 6 degrees
	for( int i = 2; i < gpGlobals->maxEntities; i++ )
	{
		CBaseEntity *ent = EntityAt( i );
		if( !ent || ent->pev->owner == player->edict() || ent->pev->aiment == player->edict( ))
			continue;
		if( STRING( ent->pev->model )[0] == '*' )
			continue;	// found by the trace
		const Vector delta = EntityCenter( ent ) - eye;
		const float distance = delta.Length();
		if( distance < 1.0f || distance > wall + 32.0f )
			continue;
		const float cosine = DotProduct( delta, forward ) / distance;
		if( cosine > bestCos )
		{
			bestCos = cosine;
			best = ent;
		}
	}
	if( best )
		return best;
	return ( tr.pHit && ENTINDEX( tr.pHit ) > 0 ) ? CBaseEntity::Instance( tr.pHit ) : NULL;
}

// <index>, <targetname> or <classname>; "!aim" or nothing is the entity in view
static std::vector<CBaseEntity *> SelectEntities( const char *selector )
{
	std::vector<CBaseEntity *> found;
	if( !selector || !*selector || !Q_stricmp( selector, "!aim" ))
	{
		if( CBaseEntity *ent = EntityInView( ))
			found.push_back( ent );
	}
	else if( strspn( selector, "0123456789" ) == strlen( selector ))
	{
		if( CBaseEntity *ent = EntityAt( Q_atoi( selector )))
			found.push_back( ent );
	}
	else
	{
		for( int i = 0; i < gpGlobals->maxEntities; i++ )
		{
			CBaseEntity *ent = EntityAt( i );
			if( ent && EntityMatches( ent, selector ))
				found.push_back( ent );
		}
	}
	if( found.empty( ))
		EntityPrint( "no entity found for \"%s\"\n", ( selector && *selector ) ? selector : "!aim" );
	return found;
}

static void PrintEntityLine( CBaseEntity *ent )
{
	const Vector center = EntityCenter( ent );
	EntityPrint( "%5i %-24s name=\"%s\" target=\"%s\" pos=%.0f %.0f %.0f\n", ent->entindex(), ent->GetClassname(),
		ent->GetTargetname(), STRING( ent->pev->target ), center.x, center.y, center.z );
}

static void Cmd_EntList_f( void )
{
	const char *filter = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : "*";
	std::map<std::string, int> classes;
	int count = 0, total = 0;

	for( int i = 0; i < gpGlobals->maxEntities; i++ )
	{
		CBaseEntity *ent = EntityAt( i );
		if( !ent )
			continue;
		total++;
		if( !EntityMatches( ent, filter ))
			continue;
		count++;
		classes[ent->GetClassname()]++;
		if( CMD_ARGC() > 1 )
			PrintEntityLine( ent );
	}
	if( CMD_ARGC() <= 1 )
	{
		for( const auto &entry : classes )
			EntityPrint( "%5i %s\n", entry.second, entry.first.c_str( ));
	}
	EntityPrint( "entity_list: %i of %i entities, limit %i\n", count, total, gpGlobals->maxEntities );
}

static void Cmd_EntInfo_f( void )
{
	for( CBaseEntity *ent : SelectEntities( CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : NULL ))
	{
		const entvars_t *pev = ent->pev;
		const Vector origin = ent->GetAbsOrigin(), angles = ent->GetAbsAngles();
		PrintEntityLine( ent );
		EntityPrint( "      origin=%.2f %.2f %.2f angles=%.2f %.2f %.2f velocity=%.1f %.1f %.1f\n", origin.x, origin.y, origin.z,
			angles.x, angles.y, angles.z, pev->velocity.x, pev->velocity.y, pev->velocity.z );
		EntityPrint( "      absmin=%.1f %.1f %.1f absmax=%.1f %.1f %.1f\n", pev->absmin.x, pev->absmin.y, pev->absmin.z,
			pev->absmax.x, pev->absmax.y, pev->absmax.z );
		EntityPrint( "      model=\"%s\" index=%i sequence=%i frame=%.1f body=%i skin=%i scale=%.2f\n", STRING( pev->model ),
			pev->modelindex, pev->sequence, pev->frame, pev->body, pev->skin, pev->scale );
		EntityPrint( "      solid=%i movetype=%i spawnflags=0x%x flags=0x%x effects=0x%x\n", pev->solid, pev->movetype,
			pev->spawnflags, pev->flags, pev->effects );
		if( CBaseMonster *monster = ent->MyMonsterPointer( ))
		{
			CSquadMonster *squad = monster->MySquadMonsterPointer();
			EntityPrint( "      hears=0x%x capabilities=0x%x blood=%i squad=%i\n", monster->HeardSounds(), monster->m_afCapability, monster->BloodColor(),
				squad && squad->InSquad() ? squad->MySquadLeader()->SquadCount() : 0 );
		}
		EntityPrint( "      rendermode=%i renderamt=%.0f renderfx=%i color=%.0f %.0f %.0f health=%.1f armor=%.1f/%.1f nextthink=%.2f (now %.2f)\n",
			pev->rendermode, pev->renderamt, pev->renderfx, pev->rendercolor.x, pev->rendercolor.y, pev->rendercolor.z,
			pev->health, pev->armorvalue, pev->armortype, pev->nextthink, gpGlobals->time );
		EntityPrint( "      state=%s style=%i parent=\"%s\" message=\"%s\"\n", GetStringForState( ent->GetState( )),
			ent->m_iStyle, STRING( ent->m_iParent ), ent->GetMessage( ));
	}
}

static void Cmd_EntFire_f( void )
{
	if( CMD_ARGC() < 2 )
	{
		EntityPrint( "usage: entity_fire <index|name|class|!aim> [toggle|on|off|set|reset] [value]\n" );
		return;
	}

	USE_TYPE type = USE_TOGGLE;
	const char *name = CMD_ARGC() > 2 ? CMD_ARGV( 2 ) : "toggle";
	if( !Q_stricmp( name, "on" )) type = USE_ON;
	else if( !Q_stricmp( name, "off" )) type = USE_OFF;
	else if( !Q_stricmp( name, "set" )) type = USE_SET;
	else if( !Q_stricmp( name, "reset" )) type = USE_RESET;
	else if( Q_stricmp( name, "toggle" ))
	{
		EntityPrint( "entity_fire: unknown use type \"%s\"\n", name );
		return;
	}
	const float value = CMD_ARGC() > 3 ? Q_atof( CMD_ARGV( 3 )) : 0.0f;
	CBaseEntity *player = DebugPlayer();

	// a used entity may remove others of the selection
	std::vector<EHANDLE> targets;
	for( CBaseEntity *ent : SelectEntities( CMD_ARGV( 1 )))
		targets.emplace_back( ent );
	for( EHANDLE &target : targets )
	{
		CBaseEntity *ent = target;
		if( !ent || FBitSet( ent->pev->flags, FL_KILLME ))
			continue;
		const STATE before = ent->GetState();
		ent->Use( player, player, type, value );
		EntityPrint( "entity_fire: %i %s \"%s\" %s, state %s -> %s\n", ent->entindex(), ent->GetClassname(), ent->GetTargetname(),
			name, GetStringForState( before ), GetStringForState( ent->GetState( )));
	}
}

// the values that map logic gets from an entity, with the player as activator
static void Cmd_EntCalc_f( void )
{
	if( CMD_ARGC() < 2 )
	{
		EntityPrint( "usage: entity_calc <index|name|class>\n" );
		return;
	}

	CBaseEntity *player = DebugPlayer();
	for( CBaseEntity *ent : SelectEntities( CMD_ARGV( 1 )))
	{
		Vector position, velocity;
		float number;
		EntityPrint( "entity_calc: %s \"%s\"", ent->GetClassname(), ent->GetTargetname( ));
		if( ent->CalcPosition( player, &position ))
			EntityPrint( " position %.2f %.2f %.2f", position.x, position.y, position.z );
		if( ent->CalcVelocity( player, &velocity ))
			EntityPrint( " velocity %.2f %.2f %.2f", velocity.x, velocity.y, velocity.z );
		if( ent->CalcRatio( player, &number ))
			EntityPrint( " number %.3f", number );
		EntityPrint( "\n" );
	}
}

static void Cmd_EntGoto_f( void )
{
	CBaseEntity *player = DebugPlayer();
	if( !player || CMD_ARGC() < 2 )
	{
		EntityPrint( "usage: entity_goto <index|name|class> [number of the match]\n" );
		return;
	}

	const std::vector<CBaseEntity *> found = SelectEntities( CMD_ARGV( 1 ));
	if( found.empty( ))
		return;
	const size_t number = CMD_ARGC() > 2 ? size_t( Q_max( 1, Q_atoi( CMD_ARGV( 2 )))) : 1;
	CBaseEntity *ent = found[( number - 1 ) % found.size()];
	const Vector center = EntityCenter( ent );

	// the first free place around the entity which can see it
	const float distance = Q_min(( ent->pev->absmax - ent->pev->absmin ).Length() * 0.5f, 512.0f ) + 80.0f;
	Vector place = center;
	bool free = false;
	static const float slopes[] = { 0.25f, -0.6f, 1.0f };
	for( int i = 0; i < 24 && !free; i++ )
	{
		const float yaw = DEG2RAD( i * 45.0f );
		const Vector end = center + Vector( cos( yaw ), sin( yaw ), slopes[i / 8] ) * distance;
		TraceResult tr;
		UTIL_TraceLine( center, end, ignore_monsters, ent->edict(), &tr );
		if( tr.fStartSolid )
			tr.vecEndPos = end;
		const Vector spot = center + ( tr.vecEndPos - center ) * 0.8f;
		UTIL_TraceHull( spot, spot, dont_ignore_monsters, human_hull, player->edict(), &tr );
		if( !tr.fStartSolid && !tr.fAllSolid )
		{
			place = spot;
			free = true;
		}
	}

	const Vector angles = UTIL_VecToAngles( center - ( place + player->pev->view_ofs ));
	Vector view( free ? angles.x : 0.0f, angles.y, 0.0f );
	if( view.x > 180.0f ) view.x -= 360.0f;
	player->SetAbsOrigin( place );
	player->SetAbsVelocity( g_vecZero );
	player->pev->flags &= ~FL_ONGROUND;
	player->pev->v_angle = view;
	player->SetAbsAngles( view );
	player->pev->fixangle = TRUE;

	PrintEntityLine( ent );
	EntityPrint( "entity_goto: match %i of %i%s\n", int(( number - 1 ) % found.size( )) + 1, int( found.size( )),
		free ? "" : ", no free place around it, use noclip" );
}

static void SetKeyValue( CBaseEntity *ent, const char *key, const char *value )
{
	char keyName[256], keyValue[1024];
	Q_strncpy( keyName, key, sizeof( keyName ));
	Q_strncpy( keyValue, value, sizeof( keyValue ));

	KeyValueData data = {};
	data.szClassName = (char *)ent->GetClassname();
	data.szKeyName = keyName;
	data.szValue = keyValue;
	DispatchKeyValue( ent->edict(), &data );
	if( !data.fHandled )
		EntityPrint( "%s does not know the key \"%s\"\n", ent->GetClassname(), key );
}

static void Cmd_EntSet_f( void )
{
	if( CMD_ARGC() < 4 )
	{
		EntityPrint( "usage: entity_set <index|name|class|!aim> <key> <value>\n" );
		return;
	}
	for( CBaseEntity *ent : SelectEntities( CMD_ARGV( 1 )))
	{
		SetKeyValue( ent, CMD_ARGV( 2 ), CMD_ARGV( 3 ));
		if( !Q_stricmp( CMD_ARGV( 2 ), "origin" ))
			UTIL_SetOrigin( ent, ent->pev->origin );
		PrintEntityLine( ent );
	}
}

static void Cmd_EntCreate_f( void )
{
	CBaseEntity *player = DebugPlayer();
	if( !player || CMD_ARGC() < 2 || CMD_ARGC() % 2 )
	{
		EntityPrint( "usage: entity_create <class> [<key> <value>]...\n" );
		return;
	}

	CBaseEntity *ent = CreateEntityByName( STRING( ALLOC_STRING( CMD_ARGV( 1 ))));
	if( !ent )
	{
		EntityPrint( "entity_create: unknown class \"%s\"\n", CMD_ARGV( 1 ));
		return;
	}

	UTIL_MakeVectors( player->pev->v_angle );
	TraceResult tr;
	const Vector eye = player->EyePosition();
	UTIL_TraceLine( eye, eye + gpGlobals->v_forward * 160.0f, dont_ignore_monsters, player->edict(), &tr );
	ent->SetAbsOrigin( tr.vecEndPos - gpGlobals->v_forward * 24.0f );

	for( int i = 2; i + 1 < CMD_ARGC(); i += 2 )
		SetKeyValue( ent, CMD_ARGV( i ), CMD_ARGV( i + 1 ));

	const int index = ent->entindex();
	if( DispatchSpawn( ent->edict( )) < 0 || !( ent = EntityAt( index )) || FBitSet( ent->pev->flags, FL_KILLME ))
	{
		EntityPrint( "entity_create: %s removed itself while spawning\n", CMD_ARGV( 1 ));
		return;
	}
	ent->Activate();
	// effects which only the client shows, sent to players when they join
	ent->StartMessage( static_cast<CBasePlayer *>( player ));
	PrintEntityLine( ent );
}

static void Cmd_EntRemove_f( void )
{
	if( CMD_ARGC() < 2 )
	{
		EntityPrint( "usage: entity_remove <index|name|class|!aim>\n" );
		return;
	}
	int count = 0;
	for( CBaseEntity *ent : SelectEntities( CMD_ARGV( 1 )))
	{
		if( ent->entindex() == 0 || ent->IsPlayer( ))
			continue;
		UTIL_Remove( ent );
		count++;
	}
	EntityPrint( "entity_remove: %i entities removed\n", count );
}

// problems which are usually mistakes of the map or of its conversion
static void Cmd_EntCheck_f( void )
{
	int problems = 0;
	auto report = [&problems]( CBaseEntity *ent, const char *text, const char *detail )
	{
		problems++;
		PrintEntityLine( ent );
		EntityPrint( "      ^ %s%s\n", text, detail );
	};

	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		CBaseEntity *ent = EntityAt( i );
		if( !ent || ent->IsPlayer( ))
			continue;

		const char *target = STRING( ent->pev->target );
		if( FStrEq( target, "!activator" ) || FStrEq( target, "!caller" ) || FStrEq( target, "!player" ))
			continue;
		if( *target == '+' || *target == '-' || *target == '<' || *target == '>' || *target == '!' )
			target++;
		// trigger_jump and other entities take a position here
		if( isdigit( (byte)*target ))
			continue;
		// "name.state" and "name(value)" address an entity called "name"
		const std::string targetName( target, strcspn( target, "(" ));
		if( *target && *target != '*' && !UTIL_FindEntityByTargetname( NULL, targetName.c_str( ))
			&& !UTIL_FindEntityByTargetname( NULL, targetName.substr( 0, targetName.rfind( '.' )).c_str( )))
			report( ent, "target does not exist: ", target );
		if( ent->m_iParent != NULL_STRING && ent->m_hParent == NULL )
			report( ent, "parent is not attached: ", STRING( ent->m_iParent ));

		const char *model = STRING( ent->pev->model );
		if( *model && ent->pev->modelindex == 0 && !FBitSet( ent->pev->effects, EF_NODRAW ))
			report( ent, "model is not loaded: ", model );
		if( *model == '*' && ( ent->pev->absmax - ent->pev->absmin ).Length() < 3.0f )
			report( ent, "brush model without volume: ", model );
		if( *model != '*' && ent->pev->solid != SOLID_NOT && ent->pev->solid != SOLID_TRIGGER
			&& !strstr( ent->GetClassname(), "turret" )	// flush with the floor or the ceiling
			&& ent->pev->movetype != MOVETYPE_FOLLOW && UTIL_PointContents( ent->Center( )) == CONTENTS_SOLID )
			report( ent, "is inside of a wall", "" );
	}
	EntityPrint( "entity_check: %i problems\n", problems );
}

void EntityDebug_Init( void )
{
	CVAR_REGISTER( &entity_show );
	CVAR_REGISTER( &entity_show_range );
	CVAR_REGISTER( &entity_show_filter );
	g_engfuncs.pfnAddServerCommand( "entity_list", Cmd_EntList_f );
	g_engfuncs.pfnAddServerCommand( "entity_inspect", Cmd_EntInfo_f );
	g_engfuncs.pfnAddServerCommand( "entity_fire", Cmd_EntFire_f );
	g_engfuncs.pfnAddServerCommand( "entity_goto", Cmd_EntGoto_f );
	g_engfuncs.pfnAddServerCommand( "entity_calc", Cmd_EntCalc_f );
	g_engfuncs.pfnAddServerCommand( "entity_set", Cmd_EntSet_f );
	g_engfuncs.pfnAddServerCommand( "entity_create", Cmd_EntCreate_f );
	g_engfuncs.pfnAddServerCommand( "entity_remove", Cmd_EntRemove_f );
	g_engfuncs.pfnAddServerCommand( "entity_check", Cmd_EntCheck_f );
}

void EntityDebug_Reset( void )
{
	g_shown.clear();
	g_nextUpdate = 0.0f;
}

static void WriteFloat( std::string &out, float value )
{
	out.append( reinterpret_cast<const char *>( &value ), sizeof( value ));
}

static void WriteName( std::string &out, const char *name )
{
	out.append( name, strnlen( name, kMaxNameLength ));
	out.push_back( '\0' );
}

// EntDebug: byte mode, then for mode > 0 short index, and unless the entity is
// gone (byte 0) byte 1, 3 floats position, 6 floats box, class, name and target
static void SendState( CBaseEntity *player, int mode, int index, const std::string *state )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgEntDebug, NULL, player->pev );
		WRITE_BYTE( mode );
		if( mode > 0 )
		{
			WRITE_SHORT( index );
			WRITE_BYTE( state != NULL );
			if( state )
			{
				for( unsigned char c : *state )
					WRITE_BYTE( c );
			}
		}
	MESSAGE_END();
}

void EntityDebug_Frame( void )
{
	static int lastMode = 0;
	const int mode = bound( 0, int( entity_show.value ), 3 );
	if(( mode == 0 && lastMode == 0 ) || gpGlobals->time < g_nextUpdate )
		return;
	CBaseEntity *player = DebugPlayer();
	if( !player || !player->IsNetClient( ))
		return;

	g_nextUpdate = gpGlobals->time + kUpdateInterval;
	if( mode != lastMode )
	{
		g_shown.clear();
		SendState( player, 0, 0, NULL );
		lastMode = mode;
	}
	if( mode == 0 )
		return;

	const Vector eye = player->EyePosition();
	const float range = Q_max( entity_show_range.value, 0.0f );
	const char *filter = CVAR_GET_STRING( "entity_show_filter" );
	std::vector<std::pair<float, int>> nearest;
	for( int i = 2; i < gpGlobals->maxEntities; i++ )
	{
		const CBaseEntity *ent = EntityAt( i );
		if( !ent || ent->pev->owner == player->edict() || ent->pev->aiment == player->edict( ))
			continue;
		if( *filter && !EntityMatches( ent, filter ))
			continue;
		if( !*ent->GetClassname() || FClassnameIs( ent->pev, "bodyque" ))
			continue;
		const float distance = ( EntityCenter( ent ) - eye ).Length();
		if( distance <= range )
			nearest.emplace_back( distance, i );
	}
	std::sort( nearest.begin(), nearest.end( ));
	if( nearest.size() > kMaxShown )
		nearest.resize( kMaxShown );

	int messages = 0;
	for( auto it = g_shown.begin(); it != g_shown.end() && messages < kMaxMessagesPerUpdate; )
	{
		const int index = it->first;
		if( std::none_of( nearest.begin(), nearest.end(), [index]( const auto &entry ) { return entry.second == index; }))
		{
			SendState( player, mode, index, NULL );
			it = g_shown.erase( it );
			messages++;
		}
		else ++it;
	}

	for( const auto &entry : nearest )
	{
		if( messages >= kMaxMessagesPerUpdate )
			break;
		const CBaseEntity *ent = EntityAt( entry.second );
		const Vector center = EntityCenter( ent );
		std::string state;
		for( int a = 0; a < 3; a++ ) WriteFloat( state, center[a] );
		for( int a = 0; a < 3; a++ ) WriteFloat( state, ent->pev->absmin[a] );
		for( int a = 0; a < 3; a++ ) WriteFloat( state, ent->pev->absmax[a] );
		WriteName( state, ent->GetClassname( ));
		WriteName( state, ent->GetTargetname( ));
		WriteName( state, STRING( ent->pev->target ));

		ShownEntity &shown = g_shown[entry.second];
		if( shown.state == state && gpGlobals->time < shown.sentTime + kResendInterval )
			continue;
		SendState( player, mode, entry.second, &state );
		shown.state = std::move( state );
		shown.sentTime = gpGlobals->time;
		messages++;
	}
}
