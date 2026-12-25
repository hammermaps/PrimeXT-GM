/*
weapon_template_set_test.cpp - regression test of the weapon templates
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

g++ -std=c++17 -fsanitize=address -Igame_shared -Ibuild/vcpkg_installed/x64-linux/include tests/weapon_template_set_test.cpp \
	game_shared/weapon_template_set.cpp game_shared/weapon_template_base.cpp game_shared/config_file.cpp -o weapon_template_set_test
./weapon_template_set_test [more files with a single weapon to read]
*/

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "weapon_template_base.h"
#include "weapon_template_set.h"

static bool Near( float a, float b ) { return std::fabs( a - b ) < 0.001f; }

static void Print( const config::ErrorList &errors )
{
	for( const std::string &message : errors.Messages( ))
		std::printf( "%s\n", message.c_str( ));
}

int main( int argc, char **argv )
{
	config::ErrorList errors;
	CWeaponTemplates set;
	const auto none = []( const std::string &, std::string & ) { return false; };
	const auto file = []( const std::string &name, std::string &text )
	{
		text = R"({ "max_clip": 20, "fire": { "damage": [3, 5] } })";
		return name == "templates/weapons/cs/usp.json";
	};

	// the built-in descriptions must be free of errors, with and without multiplayer
	const char *const names[] = { "weapon_9mmhandgun", "weapon_357", "weapon_9mmAR", "weapon_shotgun", "weapon_crossbow", "weapon_hornetgun", "weapon_handgrenade", "weapon_rpg",
		"weapon_crowbar", "weapon_eagle", "weapon_m249", "weapon_sniperrifle", "weapon_pipewrench", "weapon_knife", "weapon_shockrifle", "weapon_sporelauncher", "weapon_uzi",
		"weapon_melee", "weapon_pistol", "weapon_pistol2", "weapon_smg", "weapon_smg2", "weapon_rifle", "weapon_rifle2", "weapon_shotgun2", "weapon_sniperrifle2", "weapon_throwable" };
	for( const bool multiplayer : { true, false } )
	{
		for( const char *name : names )
		{
			assert( WeaponTemplate_Base( name ));
			set.AddBase( name, multiplayer, WeaponTemplate_Base, errors );
			assert( set.Find( name ) && set.Find( name )->fire[0].type != weapon_fire_t::NONE && !set.Find( name )->viewModel.empty( ));
			assert( set.Find( name )->ignored.empty( ));
		}
		if( multiplayer )
			assert( set.Find( "weapon_shotgun" )->fire[0].bullets == 4 && set.Find( "weapon_357" )->zoomFov == 40 );
	}
	Print( errors );
	assert( errors.Empty( ));

	const weapon_template_t *glock = set.Find( "weapon_9mmhandgun" );
	assert( glock->maxClip == 17 && glock->fire[0].cycle == 0.3f && glock->fire[1].cycle == 0.2f && Near( glock->fire[1].spread.rules[0].x, 0.1f ));
	assert( glock->idle[0][1].empty() && glock->idle[1][1].empty() && glock->idle[1][0].size() == 3 );
	assert( glock->reload[0][0].anims[0].anim == 6 && glock->reload[1][1].anims[0].anim == 5 && glock->reload[0][1].duration == 1.5f );
	assert( glock->fire[1].Anims( true )[0] == 4 && glock->fire[1].damage.skill == "plr_9mm_bullet" );
	const weapon_template_t *mp5 = set.Find( "weapon_9mmAR" );
	assert( mp5->fire[1].projectile == "grenade" && mp5->fire[1].shellModel.empty() && !mp5->fire[0].shellModel.empty() && mp5->fire[1].secondaryAmmo );
	assert( set.Find( "weapon_m249" )->fire[0].spread.rules.size() == 3 && set.Find( "weapon_m249" )->ammoToBody.size() == 9 );
	const std::vector<weapon_offset_t> &phases = set.Find( "weapon_hornetgun" )->fire[1].firePhases;
	assert( phases.size() == 8 && Near( phases[0].up, 8.0f ) && Near( phases[0].side, 0.0f ) && Near( phases[1].up, 8.0f ) && Near( phases[1].side, 8.0f ) && Near( phases[2].up, 0.0f ));

	// appearance and ammo only: the code of the weapon stays in charge
	set.Clear();
	assert( set.Read( R"({
		"weapon_357": { "view_model": "models/v_x.mdl", "max_clip": 8, "priority": 3 },
		"WEAPON_9mmAR": "cs/usp",
		"weapon_9mmhandgun": {
			"fire": { "semiauto": true, "anims": [9], "spread": { "inaccuracy": 0.2, "divisor": 200, "max_inaccuracy": 0.9, "spread": [ { "conditions": { "in_air": true }, "base": 0.1, "factor": 0.5 }, { "factor": 0.05 } ] },
				"kickback": [ { "conditions": { "moving": true }, "kickback": { "vertical": 1, "lateral": 0.5, "vertical_max": 5 } }, { "kickback": 2 } ], "damage": { "damage": "plr_x", "type": ["bullet", "burn"] } },
			"alt_fire": { "anims": [10], "damage": 7 },
			"deploy": null, "reload_empty": null, "zoom": { "fov": 40, "fade": { "color": [1, 2, 3], "fade_time": 0.5 } }, "tool": {}
		} })", "test", false, file, WeaponTemplate_Base, errors ));
	Print( errors );
	assert( errors.Empty( ));
	const weapon_template_t *python = set.Find( "weapon_357" );
	assert( !python->behavior && python->fields == ( weapon_template_t::FIELD_VIEW_MODEL | weapon_template_t::FIELD_MAX_CLIP | weapon_template_t::FIELD_PRIORITY ));
	assert( python->maxClip == 8 && python->viewModel == "models/v_x.mdl" && python->ammo == "357" );
	assert( set.Find( "weapon_9mmar" )->behavior && set.Find( "weapon_9mmar" )->maxClip == 20 && set.Find( "weapon_9mmar" )->fire[0].damage.value.max == 5.0f );
	glock = set.Find( "weapon_9mmhandgun" );
	assert( glock->behavior && glock->fire[0].semiauto && !glock->fire[1].semiauto && glock->fire[0].damage.type == ( 2 | 8 ) && glock->fire[0].damage.skill == "plr_x" );
	assert( glock->fire[0].Anims( true )[0] == 4 && glock->fire[1].Anims( true )[0] == 10 );
	assert( glock->fire[1].damage.skill.empty() && glock->fire[1].damage.value.min == 7.0f );
	assert( glock->deploy[0][0].anim == -1 && glock->reload[0][1].anims[0].anim == 6 );
	assert( glock->zoomFov == 40 && glock->zoomFadeColor[2] == 3 && glock->ignored.count( "weapon_9mmhandgun.tool" ));
	const weapon_spread_t &spread = glock->fire[0].spread;
	assert( spread.type == weapon_spread_t::QUBIC && spread.rules.size() == 2 && spread.rules[0].condition.inAir == 1 && Near( spread.rules[1].y, 0.05f ));
	assert( Near( spread.NextInaccuracy( 0.2f, 2, 0.1f ), 0.24f ) && Near( spread.NextInaccuracy( 0.2f, 20, 0.1f ), 0.9f ));
	assert( glock->fire[0].kicks.size() == 2 && glock->fire[0].kicks[0].condition.moving == 0.0f && glock->fire[0].kicks[1].lateral == 2.0f );

	weapon_spread_t recovering;
	recovering.type = weapon_spread_t::RECOVERING;
	recovering.recovery = 0.325f;
	recovering.factor = 0.3f;
	recovering.inaccuracy = 0.1f;
	assert( recovering.max == 1.0f && Near( recovering.NextInaccuracy( 0.1f, 1, -1.0f ), 0.1f ) && Near( recovering.NextInaccuracy( 0.2f, 1, 0.125f ), 0.26f ) && Near( recovering.NextInaccuracy( 0.2f, 1, 10.0f ), 0.1f ));

	// from scratch: models stay, the attacks don't
	set.Clear();
	assert( set.Read( R"({ "weapon_shotgun": { "from_scratch": true, "fire": { "type": "melee" } } })", "test", false, none, WeaponTemplate_Base, errors ));
	const weapon_template_t *scratch = set.Find( "weapon_shotgun" );
	assert( errors.Empty() && scratch->viewModel == "models/v_shotgun.mdl" && scratch->ammo.empty() && scratch->maxClip == -1 && !scratch->manualReload && scratch->fire[0].bullets == 1 );
	assert( scratch->secondary == weapon_template_t::SECONDARY_DISABLED && scratch->idle[0][0].size() == 3 );

	// mistakes: every one is reported once, the rest of the weapon stays usable
	set.Clear();
	assert( set.Read( R"({ "weapon_9mmhandgun": { "max_clip": "x", "fire": { "cycle_time": true, "colour": 3, "anims": ["a"], "spread": "wide", "damage": { "type": "water" }, "sound": { "channel": "nowhere" }, "ammo_per_fire": 2 } },
		"weapon_357": "missing", "weapon_rpg": 5 })", "bad", false, none, WeaponTemplate_Base, errors ));
	Print( errors );
	assert( errors.Messages().size() == 9 && set.Templates().size() == 1 && set.Find( "weapon_9mmhandgun" )->fire[1].ammoPerFire == 2 );
	errors.Clear();
	assert( !set.Read( "[1]", "bad", false, none, WeaponTemplate_Base, errors ) && !set.Read( "{", "bad", false, none, WeaponTemplate_Base, errors ));

	int failed = 0;
	for( int i = 1; i < argc; i++ )
	{
		std::ifstream input( argv[i], std::ios::binary );
		const std::string text{ std::istreambuf_iterator<char>( input ), {} };
		errors.Clear();
		set.Clear();
		assert( set.Read( R"({ "weapon_9mmhandgun": "x" })", "list", false, [&]( const std::string &, std::string &result ) { result = text; return true; }, WeaponTemplate_Base, errors ));
		std::printf( "%s:", argv[i] );
		if( const weapon_template_t *weapon = set.Find( "weapon_9mmhandgun" ))
		{
			for( const std::string &key : weapon->ignored )
				std::printf( " (%s)", key.c_str( ));
		}
		std::printf( "\n" );
		Print( errors );
		failed += !errors.Empty();
	}
	std::printf( "ok, %d files with errors\n", failed );
	return 0;
}
