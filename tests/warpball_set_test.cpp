/*
warpball_set_test.cpp - regression test of the teleport effect templates
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

g++ -std=c++17 -fsanitize=address -Igame_shared -Ibuild/vcpkg_installed/x64-linux/include tests/warpball_set_test.cpp \
	game_shared/warpball_set.cpp game_shared/visual_set.cpp game_shared/sound_scripts.cpp game_shared/config_file.cpp -o warpball_set_test
./warpball_set_test [more files to read without errors]
*/

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "warpball_set.h"

int main( int argc, char **argv )
{
	config::ErrorList errors;
	CWarpballSet set;

	assert( set.Read( R"({
		"entity_mappings": { "auto": { "monster_a": "big", "default": "base" }, "broken": { "monster_a": "nothing" } },
		"templates": {
			"big": { "inherits": "base", "sprite1": { "scale": 2.5 }, "beam": { "color": [1, 2, 3] }, "shake": { "radius": 512, "amplitude": 6 }, "sound2": null },
			"base": { "sprite2": null, "beam_count": [3, 4], "light": { "color": [77, 210, 130] }, "spawn_delay": 0.4, "position": { "vertical_shift": 42 },
				"sound1": { "pitch": 95, "attenuation": "idle" }, "ai_sound": { "type": "danger" } },
			"plain": {}
		} })", "test", errors ));
	assert( errors.Messages().size() == 2 );	// "nothing" does not exist, no default

	const warpball_t *big = set.Find( "auto", "monster_a" );
	assert( big && big == set.Find( "big", "" ));
	assert( big->sprites[0].scale.min == 2.5f && big->sprites[0].model == "sprites/Fexplo1.spr" && big->sprites[0].color[1] == 210 );
	assert( big->sprites[1].model.empty() && big->sounds[1].sample.empty() && big->sounds[0].pitch.max == 95.0f && big->sounds[0].attenuation == 2.0f );
	assert( big->beam.color[2] == 3 && big->beam.width == 30 && big->beamCount.min == 3.0f && big->beamCount.max == 4.0f );
	assert( big->shake.radius == 512.0f && big->spawnDelay == 0.4f && big->hasShift && big->verticalShift == 42.0f && big->aiSound.type == 32 );
	assert( big->light.Has( VISUAL_COLOR ) && big->light.radius.min == 192.0f );
	assert( set.Find( "auto", "monster_b" ) == set.Find( "base", "" ) && !set.Find( "broken", "monster_a" ) && !set.Find( "none", "monster_a" ));
	assert( !set.Find( "plain", "" )->light.Has( VISUAL_COLOR ) && set.Find( "plain", "" )->shake.radius == 0.0f );

	errors.Clear();
	set.Clear();
	assert( set.Read( R"({ "templates": { "a": { "inherits": "b" }, "b": { "inherits": "a" }, "c": { "inherits": "x" }, "d": { "beam_count": 1000 } } })", "loop", errors ));
	assert( errors.Messages().size() == 3 && set.Templates().size() == 4 );
	assert( !set.Read( R"({ "templates": { "a": { "colour": 1 } } })", "key", errors ));
	assert( !set.Read( R"({})", "empty", errors ));

	for( int i = 1; i < argc; i++ )
	{
		std::ifstream file( argv[i], std::ios::binary );
		const std::string text{ std::istreambuf_iterator<char>( file ), {} };
		errors.Clear();
		set.Clear();
		const bool valid = set.Read( text, argv[i], errors );
		for( const std::string &message : errors.Messages( ))
			std::printf( "%s\n", message.c_str( ));
		assert( valid && errors.Empty( ));
		std::printf( "%s: %zu templates\n", argv[i], set.Templates().size( ));
	}
	std::puts( "warpball_set_test: ok" );
}
