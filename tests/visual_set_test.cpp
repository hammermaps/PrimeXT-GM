// Standalone (rapidjson from vcpkg):
// g++ -std=c++17 -fsanitize=address,undefined -Ibuild/vcpkg_installed/x64-linux/include tests/visual_set_test.cpp game_shared/visual_set.cpp game_shared/config_file.cpp -o visual_set_test && ./visual_set_test [json files]
#include "../game_shared/visual_set.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

int main( int argc, char **argv )
{
	const visual_default_t SPIT = visual_default_t( "Test.Spit" ).Model( "sprites/a.spr" ).Color( 1, 2, 3 ).Scale( 0.5f ).Alpha( { 100, 200 } ).Beam( 10, 20, 30 );

	CVisualSet set;
	config::ErrorList errors;
	assert( set.Read( R"({
		"test.spit": { "sprite": "sprites/b.spr", "color": "#FF8000", "rendermode": "Additive", "noise": 0 }, // comment
		"Beam": { "beamflags": ["Sine", "shadeout"], "wave": "disk", "renderfx": "Constant Glow", "life": "0.5,1", "color": "9 8 7" },
	})", "a.json", errors ) && errors.Empty( ));

	const visual_t *spit = set.Define( SPIT.name, SPIT.visual );
	assert( spit == set.Find( "TEST.SPIT" ) && spit == set.Define( SPIT.name, SPIT.visual ));
	assert( spit->model == "sprites/b.spr" && spit->color[0] == 255 && spit->color[1] == 128 && spit->color[2] == 0 );
	assert( spit->rendermode == 5 && spit->scale.max == 0.5f && spit->alpha.min == 100 && spit->alpha.max == 200 );
	assert( spit->width == 10 && spit->noise == 0 && spit->scrollrate == 30 && !spit->Has( VISUAL_LIFE ));

	const visual_t *beam = set.Find( "beam" );
	assert( beam->beamflags == 0x90 && beam->wave == VISUAL_WAVE_DISK && beam->renderfx == 14 && beam->life.min == 0.5f && beam->color[2] == 7 );
	assert( !set.Find( "nothing" ));

	// wrong values are left out, the others stay
	assert( set.Read( R"({ "Wrong": { "alpha": 300, "scale": 2, "color": "red", "rendermode": "bright" } })", "b.json", errors ));
	assert( errors.Messages().size() == 3 && set.Find( "Wrong" )->defined == VISUAL_SCALE );
	errors.Clear();
	assert( !set.Read( R"({ "Wrong": { "colour": [1, 2, 3] } })", "c.json", errors ) && errors.Messages().size() == 1 );
	errors.Clear();

	for( int i = 1; i < argc; i++ )
	{
		std::ifstream file( argv[i], std::ios::binary );
		const std::string text(( std::istreambuf_iterator<char>( file )), std::istreambuf_iterator<char>( ));
		CVisualSet fromFile;
		const bool success = fromFile.Read( text, argv[i], errors );
		for( const std::string &message : errors.Messages( ))
			std::cerr << message << "\n";
		if( !success || !errors.Empty( ))
			return 1;
	}
	std::cout << "visual_set_test: OK\n";
	return 0;
}
