// Standalone (rapidjson from vcpkg):
// g++ -std=c++17 -fsanitize=address,undefined -Ibuild/vcpkg_installed/x64-linux/include tests/material_set_test.cpp game_shared/material_set.cpp game_shared/config_file.cpp -o material_set_test && ./material_set_test [materials.def [materials.json]]
#include "../game_shared/material_set.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
	const physical_material_t &Material( const CMaterialSet &set, int index )
	{
		assert( index >= 0 );
		return set.Materials()[index];
	}

	void TestBuiltin()
	{
		CMaterialSet set;
		set.Finish();
		assert( Material( set, set.DefaultMaterial( )).name == "default" && set.FindType( 'C' ) == set.DefaultMaterial( ));
		assert( Material( set, set.Find( "LADDER" )).stepTime[0] == 350 && Material( set, set.Find( "wade" )).stepVolume[1] == 0.65f );
		assert( Material( set, set.Find( "flesh" )).stepSounds == Material( set, 0 ).stepSounds );	// taken from the default
		assert( set.Find( "none" ) == -1 && set.FindType( 'Q' ) == -1 && set.FindType( 0 ) == -1 && set.FindTexture( "WALL" ) == -1 );
	}

	void TestDefinitions()
	{
		config::ErrorList errors;
		CMaterialSet set( []( const std::string &sound ) { return sound.find( "missing" ) == std::string::npos; });
		assert( set.ReadDefinitions( R"(
			// comment
			"default" { "impact_decal" "shot" "impact_sound" "a.wav" "missing.wav" "b.wav"
				"step_sound" "s1.wav" "s2.wav" }
			"dirt"
			{
				"type"	"D"
				"impact_parts"	"one" "two"
				"step_sound"	"d1.wav" "d2.wav"	// comment
				"step_volume"	"0.25" "0.55"
				"step_time"	"450"
			}
			"snow" { "base" "dirt" "type" "NO"
				"step_sound" "missing1.wav" "missing2.wav"
				"impact_sparks" "1" "crowbar_volume" "7" }
			"puddle" { "type" "S" }
		)", "test", errors ));
		assert( errors.Empty( ));
		set.Finish();

		assert( Material( set, set.Find( "default" )).impactSounds == std::vector<std::string>({ "a.wav", "b.wav" }));
		assert( set.FindType( 'C' ) == set.Find( "default" ));	// letter of the built-in material stays
		const physical_material_t &dirt = Material( set, set.FindType( 'D' ));
		assert( dirt.parts.size() == 2 && dirt.stepVolume[0] == 0.25f && dirt.stepVolume[1] == 0.55f && dirt.stepTime[0] == 450 && dirt.stepTime[1] == 450 );
		const physical_material_t &snow = Material( set, set.FindType( 'O' ));
		assert( &snow == &Material( set, set.FindType( 'N' )) && snow.stepSounds == dirt.stepSounds && snow.stepVolume[1] == 0.55f );
		assert( snow.impactSparks && snow.crowbarVolume == 1.0f && !dirt.impactSparks );
		assert( set.FindType( 'S' ) == set.Find( "puddle" ) && set.Find( "slosh" ) >= 0 );	// the last one gets the letter
	}

	void TestErrors()
	{
		for( const char *text : { "\"a\" \"b\"", "\"a\" {", "}", "\"a\" { \"step_sound\" \"x\"", "\"a\" { \"unknown\" { } }", "{ }" } )
		{
			config::ErrorList errors;
			CMaterialSet set;
			assert( !set.ReadDefinitions( text, "test", errors ) && !errors.Empty( ));
			set.Finish();
		}
		for( const char *text : { "\"a\" { \"unknown\" \"1\" }", "\"a\" { \"base\" \"none\" }", "\"a\" { \"type\"\n }", "\"0123456789012345678901234567890123456789\" { }" } )
		{
			config::ErrorList errors;
			CMaterialSet set;
			assert( set.ReadDefinitions( text, "test", errors ) && errors.Messages().size() == 1 );
		}
	}

	void TestTextures()
	{
		CMaterialSet set;
		config::ErrorList errors;
		assert( set.ReadDefinitions( "\"metal\" { \"type\" \"M\" }", "test", errors ));

		std::string list = "// comment\r\nM DUCT_FLR01\r\n m  lowercase // comment\nC\n\nXY BAD\nS !WATER\n";
		for( int i = 0; i < 5000; i++ )
			list += "M TEX" + std::to_string( i ) + "\n";
		set.ReadTextureTypes( list );
		assert( set.TextureCount() == 5003 );
		assert( set.FindTexture( "duct_flr01" ) == set.Find( "metal" ) && set.FindTexture( "+0DUCT_FLR01" ) == set.Find( "metal" ));
		assert( set.FindTexture( "{LOWERCASE" ) == set.Find( "metal" ) && set.FindTexture( "!WATER" ) == set.Find( "slosh" ));
		assert( set.FindTexture( "TEX4999" ) == set.Find( "metal" ) && set.FindTexture( "TEX5000" ) == -1 && set.FindTexture( "" ) == -1 );
		set.ReadTextureTypes( "M ABCDEFGHIJKLMNO" );
		assert( set.FindTexture( "ABCDEFGHIJKLXYZ" ) == set.Find( "metal" ));	// 12 characters count
	}

	void TestJson()
	{
		config::ErrorList errors;
		CMaterialSet set;
		assert( set.ReadJson( R"({
			"materials": {
				"L": {
					"step": { "right": ["r1", "r2", "r3"], "left": ["l1"], "walking": { "time": 700, "volume": 0.5 }, "running": { "time": 350 } },
					"hit": { "waves": ["h"], "volume": 0.7, "volume_bar": 0.1, "attenuation": "static", "play_sparks": true, "wallpuff_color": [90, 80, 70] }
				},
				"X": { "hit": { "volume": 0.5 } },
				"S": { "hit": { "allow_wallpuff": false } }
			},
			"ladder_step": { "left": ["ladder"] },
			"default_step_material": "L",
			"slosh_material": "L",
		})", "test", errors ));
		assert( errors.Empty( ));
		set.Finish();

		const physical_material_t &gravel = Material( set, set.FindType( 'L' ));
		assert( gravel.stepSounds == std::vector<std::string>({ "r1", "l1", "r2", "l1", "r3", "l1" }));
		assert( gravel.stepTime[0] == 700 && gravel.stepTime[1] == 350 && gravel.stepVolume[0] == 0.5f && gravel.impactAttenuation == 1.25f );
		assert( gravel.impactSparks && gravel.crowbarVolume == 0.1f && gravel.decal == "shot" );
		assert( Material( set, set.FindType( 'X' )).stepSounds == gravel.stepSounds && Material( set, set.FindType( 'X' )).impactVolume == 0.5f );
		assert( Material( set, set.Find( "ladder" )).stepSounds == std::vector<std::string>({ "ladder", "ladder" }) && Material( set, set.Find( "ladder" )).stepTime[0] == 350 );
		assert( Material( set, set.Find( "slosh" )).stepSounds == gravel.stepSounds );

		for( const char *text : { "{", "[]", R"({ "materials": { "L": { "hit": { "volume": 2 } } } })", R"({ "unknown": 1 })", R"({ "default_material": "AB" })" } )
		{
			config::ErrorList failed;
			CMaterialSet other;
			assert( !other.ReadJson( text, "test", failed ) && !failed.Empty( ));
		}
		for( const char *text : { R"({ "default_material": "Q" })", R"({ "materials": { "LL": {} } })", R"({ "materials": { "L": { "hit": { "attenuation": "far" } } } })" } )
		{
			config::ErrorList failed;
			CMaterialSet other;
			assert( other.ReadJson( text, "test", failed ) && failed.Messages().size() == 1 );
		}
	}

	std::string ReadFile( const char *name )
	{
		std::ifstream file( name, std::ios::binary );
		assert( file );
		return std::string( std::istreambuf_iterator<char>( file ), {} );
	}
}

int main( int argc, char **argv )
{
	TestBuiltin();
	TestDefinitions();
	TestErrors();
	TestTextures();
	TestJson();

	config::ErrorList errors;
	CMaterialSet set;
	if( argc > 1 ) set.ReadDefinitions( ReadFile( argv[1] ), argv[1], errors );
	if( argc > 2 ) set.ReadJson( ReadFile( argv[2] ), argv[2], errors );
	for( const std::string &message : errors.Messages( ))
		std::cerr << message << "\n";
	assert( errors.Empty( ));
	std::cout << "material_set_test: ok, " << set.Materials().size() << " materials\n";
	return 0;
}
