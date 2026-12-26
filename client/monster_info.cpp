/*
monster_info.cpp - name and health of what the player looks at

displaynames.json replaces names: { "Security Guard": "Wachmann" }
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "hud.h"
#include "utils.h"
#include "parsemsg.h"
#include "monster_info.h"
#include "hud_text.h"
#include "config_file.h"
#include <map>
#include <string>

static const char *const DISPLAYNAMES_SCHEMA = R"({ "type": "object", "additionalProperties": { "type": "string" } })";

static cvar_t *hud_showmonsterinfo;
static std::map<std::string, std::string> g_names;
static std::string g_lines[3];
static bool g_ally;

static std::string Label( const char *name, const char *fallback )
{
	const client_textmessage_t *title = TextMessageGet( name );
	return title && title->pMessage ? title->pMessage : fallback;
}

static int __MsgFunc_MonsterInfo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pszName, pbuf, iSize );
	const bool shown = READ_BYTE() != 0;

	if( !shown )
	{
		MonsterInfo_Reset();
	}
	else
	{
		const int flags = READ_BYTE();
		const std::string name = READ_STRING();
		const int health = READ_SHORT();
		const int maxHealth = READ_SHORT();
		const int armor = READ_SHORT();
		const bool monster = ( flags & 2 ) != 0;

		auto it = g_names.find( name );
		g_ally = ( flags & 1 ) != 0;
		g_lines[0] = it != g_names.end() ? it->second : name;
		g_lines[1] = monster ? Label( "__SHOWINFO_HEALTH", "Health" ) : Label( "__SHOWINFO_STRENGTH", "Strength" );
		g_lines[1] += ": " + std::to_string( health );
		if( monster && health > 0 )
			g_lines[1] += "/" + std::to_string( maxHealth );
		g_lines[2] = monster && armor > 0 ? Label( "__SHOWINFO_POWERSHIELD", "Power Shield" ) + ": " + std::to_string( armor ) : "";
	}

	END_READ();
	return 1;
}

void MonsterInfo_Init( void )
{
	HOOK_MESSAGE( MonsterInfo );
	hud_showmonsterinfo = CVAR_REGISTER( "hud_showmonsterinfo", "1", FCVAR_ARCHIVE );
}

void MonsterInfo_Reset( void )
{
	for( std::string &line : g_lines )
		line.clear();
}

void MonsterInfo_VidInit( void )
{
	MonsterInfo_Reset();
	g_names.clear();

	std::string text;
	rapidjson::Document document;
	config::ErrorList errors;
	if( !HudText_ReadFile( "displaynames.json", text ))
		return;

	if( config::ParseJson( document, text, DISPLAYNAMES_SCHEMA, "displaynames.json", errors ))
	{
		for( const auto &member : document.GetObject( ))
			g_names[member.name.GetString()] = member.value.GetString();
	}

	for( const std::string &message : errors.Messages( ))
		gEngfuncs.Con_Printf( "%s\n", message.c_str( ));
}

void MonsterInfo_Draw( void )
{
	if( g_lines[0].empty() || hud_showmonsterinfo->value <= 0.0f )
		return;

	const int x = ScreenWidth / 10;
	int y = ScreenHeight * 6 / 10;

	for( const std::string &line : g_lines )
	{
		if( line.empty( ))
			continue;
		HudText_Draw( x, y, line, g_ally ? 0 : 255, g_ally ? 255 : 75, g_ally ? 0 : 75 );
		y += HudText_LineHeight();
	}
}
