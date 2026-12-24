/*
 * In-game icons, names and boxes of server entities (entity_show).
 * The server sends the entities around the player, see server/entity_debug.cpp.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "const.h"
#include "entity_types.h"
#include "entity_debug.h"
#include "render_api/renderer_public.h"
#include "visualizer/debug_visualizer.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

struct DebugEntity
{
	Vector		center, mins, maxs;
	std::string	classname, name, target;
	model_t		*icon = nullptr;
	cl_entity_t	sprite = {};
};

static constexpr float kIconSize = 24.0f;	// world units
static constexpr size_t kMaxNames = 48;

static int g_mode;
static std::map<int, DebugEntity> g_entities;
static std::map<std::string, model_t *> g_icons;

// classes whose icon in sprites/fgd has another name
static const struct { const char *classname, *icon; } g_iconNames[] =
{
	{ "ambient_music", "speaker_ent" }, { "speaker", "speaker_ent" }, { "env_postfx_controller", "env_postfx" },
	{ "env_rainmodify", "rainmodify" }, { "env_electrified_wire", "env_electrified" }, { "gibshooter", "gib_shooter" },
	{ "info_portal_destination", "info_portal" }, { "light", "lightbulb" }, { "light_environment", "light_env" },
	{ "multisource", "multi_source" }, { "path_corner", "pathcorner" }, { "path_track", "rail" },
	{ "player_keycatcher", "keycatcher" }, { "player_loadsaved", "loadsaver" }, { "target_cdaudio", "cd_audio" },
	{ "trigger_playerfreeze", "player_freeze" },
};

// classes without an own icon, the first matching prefix is used
static const struct { const char *prefix, *icon; } g_iconGroups[] =
{
	{ "trigger_", "trigger" }, { "monster_", "monster_target" }, { "env_", "env_customize" }, { "light", "lightbulb" },
	{ "multi_", "multi_manager" }, { "func_", "env_render" }, { "", "info_target" },
};

static model_t *LoadIcon( const char *name )
{
	char path[128];
	Q_snprintf( path, sizeof( path ), "sprites/fgd/%s.spr", name );
	int length = 0;
	byte *file = gEngfuncs.COM_LoadFile( path, 5, &length );
	if( !file )
		return nullptr;
	gEngfuncs.COM_FreeFile( file );
	const SpriteHandle handle = SPR_Load( path );
	return handle ? (model_t *)gEngfuncs.GetSpritePointer( handle ) : nullptr;
}

static model_t *IconForClass( const std::string &classname )
{
	const auto known = g_icons.find( classname );
	if( known != g_icons.end( ))
		return known->second;

	const char *name = classname.c_str();
	for( const auto &entry : g_iconNames )
	{
		if( classname == entry.classname )
			name = entry.icon;
	}
	model_t *icon = LoadIcon( name );
	for( const auto &group : g_iconGroups )
	{
		if( icon )
			break;
		if( !classname.compare( 0, strlen( group.prefix ), group.prefix ))
			icon = LoadIcon( group.icon );
	}
	return g_icons[classname] = icon;
}

static Vector ColorForClass( const std::string &classname )
{
	if( !classname.compare( 0, 8, "trigger_" )) return Vector( 1.0f, 0.5f, 0.0f );
	if( !classname.compare( 0, 8, "monster_" )) return Vector( 1.0f, 0.2f, 0.2f );
	if( !classname.compare( 0, 5, "func_" )) return Vector( 0.3f, 0.7f, 1.0f );
	if( !classname.compare( 0, 5, "light" ) || classname == "env_dynlight" ) return Vector( 1.0f, 1.0f, 0.3f );
	return Vector( 0.4f, 1.0f, 0.4f );
}

static Vector ReadVector( void )
{
	Vector value;
	for( int a = 0; a < 3; a++ )
		value[a] = READ_FLOAT();
	return value;
}

static int __MsgFunc_EntDebug( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	g_mode = READ_BYTE();
	if( g_mode == 0 )
	{
		g_entities.clear();
		END_READ();
		return 1;
	}

	const int index = READ_SHORT();
	if( READ_BYTE( ))
	{
		DebugEntity &entity = g_entities[index];
		entity.center = ReadVector();
		entity.mins = ReadVector();
		entity.maxs = ReadVector();
		entity.classname = READ_STRING();
		entity.name = READ_STRING();
		entity.target = READ_STRING();
		entity.icon = IconForClass( entity.classname );
	}
	else g_entities.erase( index );

	END_READ();
	return 1;
}

void EntityDebug_Init( void )
{
	HOOK_MESSAGE( EntDebug );
}

void EntityDebug_VidInit( void )
{
	// the engine frees client sprites with the map
	g_mode = 0;
	g_entities.clear();
	g_icons.clear();
}

void EntityDebug_AddEntities( void )
{
	for( auto &entry : g_entities )
	{
		DebugEntity &entity = entry.second;
		if( entity.icon )
		{
			cl_entity_t &sprite = entity.sprite;
			const float width = entity.icon->maxs.y - entity.icon->mins.y;
			sprite.model = entity.icon;
			sprite.origin = sprite.curstate.origin = entity.center;
			sprite.curstate.scale = kIconSize / Q_max( width, 1.0f );
			sprite.curstate.rendermode = kRenderTransAlpha;
			sprite.curstate.renderamt = 255;
			const Vector color = ColorForClass( entity.classname ) * 160.0f;	// full white blooms
			sprite.curstate.rendercolor = { byte( color.x ), byte( color.y ), byte( color.z ) };
			gEngfuncs.CL_CreateVisibleEntity( ET_NORMAL, &sprite );
			sprite.curstate.effects |= EF_FULLBRIGHT;	// cleared by the engine
		}
		if( g_mode >= 3 )
			CDebugVisualizer::GetInstance().DrawAABB( entity.mins, entity.maxs, ColorForClass( entity.classname ), std::nullopt, true );
	}
}

void EntityDebug_DrawNames( void )
{
	if( g_mode < 2 || g_entities.empty() || !RendererAPI().UseCustomRenderer( ))
		return;

	struct Label { float distance; int x, y, index; };
	std::vector<Label> labels;
	const Vector eye = GET_LOCAL_PLAYER()->origin;
	for( const auto &entry : g_entities )
	{
		Vector screen;
		if( !RendererAPI().WorldToScreen( entry.second.center, screen ) || fabs( screen.x ) > 1.0f || fabs( screen.y ) > 1.0f )
			continue;
		labels.push_back({ ( entry.second.center - eye ).Length(), int(( 0.5f + 0.5f * screen.x ) * ScreenWidth ),
			int(( 0.5f - 0.5f * screen.y ) * ScreenHeight ), entry.first });
	}
	std::sort( labels.begin(), labels.end(), []( const Label &a, const Label &b ) { return a.distance < b.distance; });
	if( labels.size() > kMaxNames )
		labels.resize( kMaxNames );

	for( const Label &label : labels )
	{
		const DebugEntity &entity = g_entities[label.index];
		std::string text = std::to_string( label.index ) + " " + entity.classname;
		if( !entity.name.empty( )) text += " \"" + entity.name + "\"";
		if( !entity.target.empty( )) text += " -> " + entity.target;
		int width = 0, height = 0;
		GetConsoleStringSize( text.c_str(), &width, &height );
		const Vector color = ColorForClass( entity.classname );
		DrawSetTextColor( color.x, color.y, color.z );
		DrawConsoleString( label.x - width / 2, label.y + height, (char *)text.c_str( ));
	}
}
