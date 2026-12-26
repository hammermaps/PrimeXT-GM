/*
object_hints.cpp - sprites at the entities that the player can use

The server tells which entities are marked, see server/object_hints.cpp.
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "const.h"
#include "entity_types.h"
#include "object_hints.h"
#include <map>
#include <string>

struct object_hint_sprite_t
{
	Vector		offset;
	bool		hudColor;
	cl_entity_t	sprite = {};
};

static std::map<int, object_hint_sprite_t> g_hints;	// by entity
static std::map<std::string, model_t *> g_sprites;

static model_t *LoadHintSprite( const std::string &name )
{
	const auto it = g_sprites.find( name );
	if( it != g_sprites.end( ))
		return it->second;
	const SpriteHandle handle = SPR_Load( name.c_str( ));
	model_t *model = handle ? const_cast<model_t *>( gEngfuncs.GetSpritePointer( handle )) : nullptr;
	if( !model )
		gEngfuncs.Con_Printf( "^1Error:^7 templates/objecthint.json: sprite \"%s\" not found\n", name.c_str( ));
	return g_sprites[name] = model;
}

static int __MsgFunc_ObjectHint( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const bool show = READ_BYTE() != 0;
	const int entity = READ_SHORT();
	if( !show )
	{
		END_READ();
		g_hints.erase( entity );
		return 1;
	}

	color24 color;
	color.r = READ_BYTE();
	color.g = READ_BYTE();
	color.b = READ_BYTE();
	const float size = READ_COORD();
	Vector offset;
	offset.x = READ_COORD();
	offset.y = READ_COORD();
	offset.z = READ_COORD();
	model_t *model = LoadHintSprite( READ_STRING( ));
	END_READ();
	if( !model )
	{
		g_hints.erase( entity );
		return 1;
	}

	object_hint_sprite_t &hint = g_hints[entity];
	hint.offset = offset;
	hint.hudColor = !color.r && !color.g && !color.b;
	hint.sprite.model = model;
	hint.sprite.curstate.rendercolor = color;
	hint.sprite.curstate.rendermode = kRenderGlow;
	hint.sprite.curstate.renderfx = kRenderFxNoDissipation;
	hint.sprite.curstate.renderamt = 255;
	hint.sprite.curstate.scale = size / 64.0f;
	return 1;
}

void ObjectHints_AddEntities( void )
{
	if( !gHUD.m_pCvarDraw->value || gHUD.m_iIntermission )
		return;
	for( auto &[index, hint] : g_hints )
	{
		const cl_entity_t *entity = GET_ENTITY( index );
		if( !entity || !entity->model )
			continue;
		hint.sprite.origin = hint.sprite.curstate.origin = Vector( entity->origin ) + hint.offset;
		if( hint.hudColor )
			hint.sprite.curstate.rendercolor = { (byte)gHUD.m_color.r, (byte)gHUD.m_color.g, (byte)gHUD.m_color.b };
		gEngfuncs.CL_CreateVisibleEntity( ET_NORMAL, &hint.sprite );
		hint.sprite.curstate.effects |= EF_FULLBRIGHT;	// cleared by the engine
	}
}

void ObjectHints_Init( void )
{
	HOOK_MESSAGE( ObjectHint );
}

void ObjectHints_Reset( void )
{
	g_hints.clear();
}

void ObjectHints_VidInit( void )
{
	g_hints.clear();
	g_sprites.clear();	// the engine frees them with the map
}
