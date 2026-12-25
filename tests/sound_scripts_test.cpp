// Standalone (rapidjson from vcpkg):
// g++ -std=c++17 -fsanitize=address,undefined -Ibuild/vcpkg_installed/x64-linux/include tests/sound_scripts_test.cpp game_shared/sound_scripts.cpp game_shared/config_file.cpp -o sound_scripts_test && ./sound_scripts_test [json files]
#include "../game_shared/sound_scripts.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
	const sound_script_default_t PAIN = { "Test.Pain", 2, { "a/1.wav", "a/2.wav" }, { 95, 104 } };

	void TestDefaults()
	{
		CSoundScripts scripts;
		assert( !scripts.Find( "Test.Pain" ));
		const sound_script_t *pain = scripts.Define( PAIN );
		assert( pain && pain->waves.size() == 2 && pain->channel == 2 && pain->pitch.min == 95 && pain->pitch.max == 104 );
		assert( pain->volume.min == 1.0f && pain->attenuation == 0.8f );
		assert( scripts.Find( "test.PAIN" ) == pain && scripts.Define( PAIN ) == pain );
	}

	void TestFile()
	{
		CSoundScripts scripts;
		config::ErrorList errors;
		assert( scripts.Read( R"({
			"test.pain": { "waves": ["b/1.wav"], "pitch": [80, 90] }, // comment
			"Other.Pain": { "volume": "0.5,0.75", "attenuation": "idle", "channel": "static" },
			"Silent": { "waves": [] },
			"Unused": { "pitch": { "min": 90, "max": 95 }, "attenuation": 1.5 },
		})", "a.json", errors ) && errors.Empty( ));

		// a script of the file is not complete before the code has defined it
		assert( !scripts.Find( "Test.Pain" ));
		const sound_script_t *pain = scripts.Define( PAIN );
		assert( pain->waves.size() == 1 && pain->waves[0] == "b/1.wav" && pain->pitch.max == 90 && pain->channel == 2 );

		// derived: own values, then those of the base in the file, then the default
		const sound_script_t *other = scripts.Define( "Other.Pain", PAIN );
		assert( other != pain && other->waves[0] == "b/1.wav" && other->pitch.min == 80 );
		assert( other->volume.min == 0.5f && other->volume.max == 0.75f && other->attenuation == 2.0f && other->channel == 6 );

		assert( scripts.Define( "Silent", PAIN )->waves.empty( ));

		int fromFile = 0, used = 0;
		scripts.ForEach( [&]( const std::string &, const sound_script_t &, bool file, bool defined ) { fromFile += file; used += defined; } );
		assert( fromFile == 4 && used == 3 );
		scripts.Clear();
		assert( !scripts.Find( "Test.Pain" ));
	}

	void TestErrors()
	{
		const char *broken[] =
		{
			R"([])", R"({ "A": 1 })", R"({ "A": { "wave": [] } })", R"({ "A": { "channel": "foo" } })", R"({ "A": { "waves": [1] } })",
			R"({ "A": { "volume": [1] } })", R"({ "A": { "volume": { "min": 1 } } })", R"({ "A": { "attenuation": -1 } })", R"({ "A": )",
		};
		for( const char *text : broken )
		{
			CSoundScripts scripts;
			config::ErrorList errors;
			assert( !scripts.Read( text, "a.json", errors ) && errors.Messages().size() == 1 );
			assert( scripts.Define( PAIN )->waves.size() == 2 );
		}

		// one wrong value keeps the others
		const char *wrong[] = { "\"volume\": 2", "\"pitch\": \"abc\"", "\"pitch\": \"90,\"", "\"pitch\": [110, 90]", "\"pitch\": 0", "\"attenuation\": \"foo\"" };
		for( const char *value : wrong )
		{
			CSoundScripts scripts;
			config::ErrorList errors;
			assert( scripts.Read( std::string( "{ \"Test.Pain\": { \"channel\": \"body\", " ) + value + " } }", "a.json", errors ));
			assert( errors.Messages().size() == 1 && errors.Messages()[0].find( "Test.Pain" ) != std::string::npos );
			const sound_script_t *pain = scripts.Define( PAIN );
			assert( pain->channel == 4 && pain->volume.max == 1.0f && pain->pitch.min == 95 && pain->attenuation == 0.8f );
		}
	}
}

int main( int argc, char **argv )
{
	TestDefaults();
	TestFile();
	TestErrors();

	for( int i = 1; i < argc; i++ )
	{
		std::ifstream file( argv[i], std::ios::binary );
		const std::string text(( std::istreambuf_iterator<char>( file )), std::istreambuf_iterator<char>( ));
		CSoundScripts scripts;
		config::ErrorList errors;
		const bool success = scripts.Read( text, argv[i], errors );
		int count = 0;
		scripts.ForEach( [&]( const std::string &, const sound_script_t &, bool, bool ) { count++; } );
		std::cout << argv[i] << ": " << ( success ? "ok, " : "failed, " ) << count << " scripts\n";
		for( const std::string &message : errors.Messages( ))
			std::cout << "  " << message << "\n";
	}
	std::cout << "sound_scripts_test: ok\n";
}
