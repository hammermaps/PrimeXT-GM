// Standalone (rapidjson from vcpkg):
// g++ -std=c++17 -fsanitize=address,undefined -Ibuild/vcpkg_installed/x64-linux/include tests/caption_file_test.cpp client/caption_file.cpp game_shared/config_file.cpp -o caption_file_test && ./caption_file_test [profiles captions]
#include "../client/caption_file.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

static std::string ReadFile( const char *name )
{
	std::ifstream file( name, std::ios::binary );
	assert( file );
	return std::string( std::istreambuf_iterator<char>( file ), {} );
}

int main( int argc, char **argv )
{
	config::ErrorList errors;
	CCaptionFile file;
	file.ReadProfiles( "\xEF\xBB\xBF// comment\r\nsc 225 224 223\r\nba 0 115 255 // blue\r\n\r\n", "profiles", errors );
	file.ReadCaptions( "/ comment\nBA_ONE ba Hello, Mr. Freeman.\r\nSC_TWO !15 ^3.5 sc  Gr\xC3\xBC\xC3\x9F" "e 2  mal \n"
		"SC_OLD 2 sc Old delay\nhg 1 2 3\ngman/gman_mumble1.wav hg ...", "captions", errors );
	assert( errors.Empty() && file.Count() == 4 );
	assert( file.Find( "ba_one" )->text == "Hello, Mr. Freeman." && file.Find( "BA_ONE" )->color.g == 115 );
	const caption_t *two = file.Find( "SC_TWO" );
	assert( two->duration == 15.0f && two->delay == 3.5f && two->text == "Gr\xC3\xBC\xC3\x9F" "e 2  mal" && two->color.r == 225 );
	assert( file.Find( "SC_OLD" )->delay == 2.0f && file.Find( "GMAN/gman_mumble1.wav" )->color.b == 3 && !file.Find( "NONE" ) && !file.Find( "" ));

	// translation
	file.ReadCaptions( "BA_ONE ba Hallo.", "german", errors );
	assert( errors.Empty() && file.Count() == 4 && file.Find( "BA_ONE" )->text == "Hallo." );

	for( const char *text : { "NAME", "NAME text", "NAME sc", "NAME !5", "NAME ! sc x", "sc 1 2", "sc 1 2 300", "NAME zz unknown profile" } )
	{
		config::ErrorList failed;
		file.ReadCaptions( text, "test", failed );
		assert( failed.Messages().size() == 1 );
	}
	for( const char *text : { "SC 1 2 3", "sc", "sc 1 2 3 4", "sc a b c" } )
	{
		config::ErrorList failed;
		file.ReadProfiles( text, "test", failed );
		assert( failed.Messages().size() == 1 );
	}
	file.Clear();
	assert( file.Count() == 0 );

	if( argc > 2 )
	{
		file.ReadProfiles( ReadFile( argv[1] ), argv[1], errors );
		file.ReadCaptions( ReadFile( argv[2] ), argv[2], errors );
	}
	for( const std::string &message : errors.Messages( ))
		std::cerr << message << "\n";
	std::cout << "caption_file_test: ok, " << file.Count() << " captions\n";
	return 0;
}
