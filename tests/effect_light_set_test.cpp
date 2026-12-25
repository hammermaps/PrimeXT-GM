/*
effect_light_set_test.cpp - reader of scripts/effect_lights.json and the measured light of sprites
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

g++ -std=c++17 -fsanitize=address -Igame_shared -Ibuild/vcpkg_installed/x64-linux/include tests/effect_light_set_test.cpp \
	game_shared/effect_light_set.cpp game_shared/config_file.cpp -o effect_light_set_test && ./effect_light_set_test game_dir/scripts/effect_lights.json
*/

#include "effect_light_set.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>

static void PutInt( std::vector<unsigned char> &data, int value )
{
	for( int i = 0; i < 4; i++ )
		data.push_back( (unsigned char)( (unsigned int)value >> ( i * 8 )));
}

// 2x2 pixels, frame 0 has one bright pixel, frame 1 four
static std::vector<unsigned char> MakeSprite( int format )
{
	std::vector<unsigned char> data = { 'I', 'D', 'S', 'P' };
	for( int value : { 2, 0, format, 0, 2, 2, 2, 0, 0 } )
		PutInt( data, value );
	data.push_back( 0 );
	data.push_back( 1 );	// 256 colors
	std::vector<unsigned char> palette( 768, 0 );
	palette[3] = 200;		// 1: orange
	palette[4] = 100;
	palette[765] = 0;		// 255: blue
	palette[767] = 255;
	data.insert( data.end(), palette.begin(), palette.end( ));
	for( int bright : { 1, 4 } )
	{
		for( int value : { 0, 0, 0, 2, 2 } )
			PutInt( data, value );
		for( int i = 0; i < 4; i++ )
			data.push_back( i < bright ? 1 : 0 );
	}
	return data;
}

int main( int argc, char **argv )
{
	std::vector<std::string> errors;
	CEffectLightSet set;
	assert( set.Read( R"({
		// comments are allowed
		"entities": { "Sprites/Ball.spr": { "radius": 100, "brightness": 2, "flicker": 0.5, "shadows": true, "color": [255, 0, 51] } },
		"beams": { "sprites/bolt.spr": { "radius": 50 } }
	})", "test", errors ));
	assert( errors.empty( ));

	const effect_light_t *ball = set.ForEntity( "sprites/BALL.spr" );
	assert( ball && ball->radius == 100.0f && ball->brightness == 2.0f && ball->flicker == 0.5f && ball->shadows );
	assert( ball->hasColor && ball->color[0] == 1.0f && ball->color[1] == 0.0f && std::fabs( ball->color[2] - 0.2f ) < 1e-5f );
	assert( !set.ForBeam( "sprites/ball.spr" ) && !set.ForEntity( "sprites/bolt.spr" ));
	const effect_light_t *bolt = set.ForBeam( "sprites/bolt.spr" );
	assert( bolt && !bolt->hasColor && !bolt->shadows && bolt->brightness == 1.0f );

	for( const char *broken : { "{", R"({"entities":{"a":{}}})", R"({"entities":{"a":{"radius":-1}}})", R"({"lamps":{}})", R"({"beams":{"a":{"radius":9,"size":1}}})" } )
	{
		CEffectLightSet other;
		errors.clear();
		assert( !other.Read( broken, "test", errors ) && !errors.empty( ));
	}

	sprite_light_t light;
	const std::vector<unsigned char> sprite = MakeSprite( 1 );
	assert( MeasureSpriteLight( sprite.data(), sprite.size(), light ));
	assert( light.frames.size() == 2 && light.frames[0] == 0.25f && light.frames[1] == 1.0f );
	assert( light.color[0] == 1.0f && std::fabs( light.color[1] - std::pow( 0.5f, 1.5f )) < 1e-5f && light.color[2] == 0.0f );

	const std::vector<unsigned char> alpha = MakeSprite( 2 );	// blue from the last color
	assert( MeasureSpriteLight( alpha.data(), alpha.size(), light ) && light.color[2] == 1.0f && light.color[0] == 0.0f );

	// cut files must neither crash nor be read past their end
	for( size_t size = 0; size < sprite.size(); size++ )
	{
		const std::vector<unsigned char> cut( sprite.begin(), sprite.begin() + size );
		sprite_light_t part;
		MeasureSpriteLight( cut.data(), cut.size(), part );
		assert( part.frames.size() <= 1 );
	}

	for( int i = 1; i < argc; i++ )
	{
		std::ifstream file( argv[i], std::ios::binary );
		const std::string text(( std::istreambuf_iterator<char>( file )), std::istreambuf_iterator<char>( ));
		CEffectLightSet real;
		errors.clear();
		const bool valid = real.Read( text, argv[i], errors );
		for( const std::string &message : errors )
			std::printf( "%s\n", message.c_str( ));
		assert( valid && errors.empty( ));
	}
	std::printf( "effect_light_set_test ok\n" );
	return 0;
}
