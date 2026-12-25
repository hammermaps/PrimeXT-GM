/*
 * Switches for the behaviour of the game, read from features/featureful_server.cfg.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "client.h"
#include "config_file.h"
#include "filesystem_utils.h"
#include "game_features.h"
#include "entity_sounds.h"
#include "entity_templates.h"
#include "visuals.h"
#include "material.h"
#include "monsters/scientist.h"

game_features_t g_features;

static const char *FEATURES_FILE = "features/featureful_server.cfg";
static config::ErrorList g_configErrors;
static int g_unsupportedFeatures;

struct feature_t
{
	const char	*name;
	int		game_features_t::*number;
	bool		game_features_t::*flag;
	int		minValue, maxValue;
};

static const feature_t g_featureList[] =
{
	{ "player_maxhealth", &game_features_t::player_maxhealth, nullptr, 1, 9999 },
	{ "player_maxarmor", &game_features_t::player_maxarmor, nullptr, 0, 9999 },
	{ "suit_sentences", nullptr, &game_features_t::suit_sentences, 0, 1 },
	{ "nosuit_allow_healthcharger", nullptr, &game_features_t::nosuit_allow_healthcharger, 0, 1 },
	{ "doors_blocked_recheck", nullptr, &game_features_t::doors_blocked_recheck, 0, 1 },
	{ "doors_blocked_fade_corpses", nullptr, &game_features_t::doors_blocked_fade_corpses, 0, 1 },
	{ "opfor_grunts_dislike_civilians", nullptr, &game_features_t::opfor_grunts_dislike_civilians, 0, 1 },
	{ "racex_dislike_alien_military", nullptr, &game_features_t::racex_dislike_alien_military, 0, 1 },
	{ "racex_dislike_gargs", nullptr, &game_features_t::racex_dislike_gargs, 0, 1 },
	{ "racex_dislike_alien_monsters", nullptr, &game_features_t::racex_dislike_alien_monsters, 0, 1 },
	{ "monsters_eat_for_health", nullptr, &game_features_t::monsters_eat_for_health, 0, 1 },
	{ "blackops_classify", nullptr, &game_features_t::blackops_classify, 0, 1 },
	{ "medic_drop_healthkit", nullptr, &game_features_t::medic_drop_healthkit, 0, 1 },
	{ "handle_tiny_creatures", &game_features_t::handle_tiny_creatures, nullptr, 0, 2 },
	{ "scientist_random_heads", &game_features_t::scientist_random_heads, nullptr, 1, NUM_SCIENTIST_HEADS },
};

static std::string SetFeature( game_features_t &features, const std::string &key, const std::string &value )
{
	for( const feature_t &feature : g_featureList )
	{
		if( key != feature.name )
			continue;

		if( feature.flag )
		{
			if( !config::ParseBoolean( value, features.*feature.flag ))
				return "\"" + key + "\" must be true or false, not \"" + value + "\"";
			return "";
		}

		int number;
		if( !config::ParseInteger( value, number ) || number < feature.minValue || number > feature.maxValue )
			return "\"" + key + "\" must be a number from " + std::to_string( feature.minValue ) + " to " + std::to_string( feature.maxValue ) + ", not \"" + value + "\"";
		features.*feature.number = number;
		return "";
	}

	// the file of halflife-featureful has more switches than this game
	ALERT( at_aiconsole, "%s: \"%s\" is not supported\n", FEATURES_FILE, key.c_str( ));
	g_unsupportedFeatures++;
	return "";
}

static void ReadFeatures( void )
{
	g_features = game_features_t();
	g_unsupportedFeatures = 0;
	g_configErrors.Clear();

	std::vector<uint8_t> data;
	if( !fs::FileExists( FEATURES_FILE ) || !fs::LoadFileToBuffer( FEATURES_FILE, data ))
		return;

	const std::string_view text( reinterpret_cast<const char *>( data.data( )), data.size( ));
	config::ParseKeyValues( text, FEATURES_FILE, g_configErrors, []( const std::string &key, const std::string &value )
	{
		return SetFeature( g_features, key, value );
	});

	for( const std::string &message : g_configErrors.Messages( ))
		ALERT( at_error, "%s\n", message.c_str( ));
}

static void Cmd_GameFeatures_f( void )
{
	ReadFeatures();

	const game_features_t defaults;
	for( const feature_t &feature : g_featureList )
	{
		const int value = feature.flag ? g_features.*feature.flag : g_features.*feature.number;
		const int standard = feature.flag ? defaults.*feature.flag : defaults.*feature.number;
		ALERT( at_console, "%-28s %d%s\n", feature.name, value, value != standard ? va( " (default %d)", standard ) : "" );
	}
	ALERT( at_console, "game_features: %d errors, %d entries of the file are not supported\n",
		(int)g_configErrors.Messages().size(), g_unsupportedFeatures );
}

void GameFeatures_Init( void )
{
	g_engfuncs.pfnAddServerCommand( "game_features", Cmd_GameFeatures_f );
	ReadFeatures();
}

void GameFeatures_ReportErrors( entvars_t *pevPlayer )
{
	// only the host can correct the files
	std::vector<std::string> messages = g_configErrors.Messages();
	for( const config::ErrorList *errors : { &SoundScripts_Errors(), &Visuals_Errors(), &EntityTemplates_Errors() } )
		messages.insert( messages.end(), errors->Messages().begin(), errors->Messages().end( ));
	messages.insert( messages.end(), COM_MatdefErrors().begin(), COM_MatdefErrors().end( ));
	if( messages.empty() || ENTINDEX( ENT( pevPlayer )) != 1 )
		return;

	ClientPrint( pevPlayer, HUD_PRINTCENTER, UTIL_VarArgs( "%d error(s) in configuration files, see the console\n", (int)messages.size( )));
	for( const std::string &message : messages )
		ClientPrint( pevPlayer, HUD_PRINTCONSOLE, UTIL_VarArgs( "%.180s\n", message.c_str( )));
}
