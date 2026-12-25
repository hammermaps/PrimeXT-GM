/*
hud_config_test.cpp - regression test of the readers for the texts, the journal and the inventory of the HUD
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/*
g++ -std=c++17 -fsanitize=address -Iclient -Igame_shared -Ibuild/vcpkg_installed/x64-linux/include tests/hud_config_test.cpp \
	client/hud_config.cpp game_shared/config_file.cpp -o hud_config_test
./hud_config_test [folder with messages.en.json, journal.json and sprites/hud_inventory.json]
*/

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "hud_config.h"

static bool ReadFile( const std::string &path, std::string &text )
{
	std::ifstream file( path, std::ios::binary );
	text.assign( std::istreambuf_iterator<char>( file ), {} );
	return (bool)file;
}

static void TestMessages()
{
	config::ErrorList errors;
	CMessageTexts texts;
	const auto readFile = []( const std::string &path, std::string &text ) { text = "from " + path; return path != "missing.txt"; };
	assert( texts.Read( R"({ "A": "one", "B": { "file": "b.txt" }, "C": { "file": "missing.txt" } })", "m.json", errors, readFile ));
	assert( errors.Messages().size() == 1 && !texts.Find( "C" ));
	assert( *texts.Find( "a" ) == "one" && *texts.Find( "B" ) == "from b.txt" );

	// a translation with a part of the texts, a wrong file changes nothing
	assert( texts.Read( R"({ "a": "eins" })", "m.json", errors, readFile ));
	assert( !texts.Read( R"({ "B": 5 })", "m.json", errors, readFile ));
	assert( *texts.Find( "A" ) == "eins" && *texts.Find( "B" ) == "from b.txt" );
}

static void TestJournal()
{
	config::ErrorList errors;
	journal_config_t journal;
	assert( journal.Read( R"({
		"sections": {
			"second": { "header": "H", "notification": "N", "notification_right": "R", "sound": true },
			"first": { "sound": "a.wav", "show_inventory": true, "always_show": true },
			"silent": { "sound": false }
		},
		"geometry": { "width": 0.5 },
		"render": { "text_color": "#FF8000", "frame_color": [1, 2, 3], "background_color": "wrong", "frame_additive": true }
	})", "journal.json", errors ));
	assert( errors.Messages().size() == 1 );
	assert( journal.sections.size() == 3 && journal.sections[0].name == "second" );	// order of the file
	assert( journal.sections[0].sound == "misc/talk.wav" && journal.sections[1].sound == "a.wav" && journal.sections[2].sound.empty( ));
	assert( journal.sections[1].showInventory && journal.sections[1].alwaysShow && !journal.sections[0].alwaysShow );
	assert( journal.width == 0.5f && journal.height == 0.7f && journal.frameAdditive );
	assert( journal.textColor->rgb[1] == 128 && journal.frameColor->rgb[2] == 3 && !journal.notificationColor && journal.background.rgb[0] == 0 );
	assert( !journal.Read( R"({ "geometry": { "width": 0 } })", "journal.json", errors ));
}

static void TestInventory()
{
	config::ErrorList errors;
	CInventoryLooks looks;
	assert( looks.Find( "item_antidote" )->showCountWhenOne && !looks.Find( "key" ));
	assert( looks.Read( R"({
		"sprite_alpha": 100,
		"items": {
			"key": { "sprite": "item_key", "color": [255, 0, 0], "position": "bottom", "show_in_history": false },
			"map": { "sprite": null }, "book": {}
		},
		"special_items": { "item_antidote": { "position": "hide" } }
	})", "i.json", errors ));
	assert( errors.Empty() && looks.SpriteAlpha() == 100 && looks.TextAlpha() == 225 );
	const inventory_look_t *key = looks.Find( "KEY" );
	assert( key->sprite == "item_key" && key->color->rgb[0] == 255 && key->place == inventory_place_t::Bottom && !key->showInHistory && key->showInJournal );
	assert( looks.Find( "map" )->sprite == "map" && looks.Find( "book" )->sprite == "book" );
	assert( looks.Find( "item_antidote" )->place == inventory_place_t::Hide && looks.Find( "item_antidote" )->showCountWhenOne );
	assert( !looks.Read( R"({ "items": { "key": { "position": "middle" } } })", "i.json", errors ));
	looks.Clear();
	assert( !looks.Find( "key" ) && looks.SpriteAlpha() == 175 );
}

int main( int argc, char **argv )
{
	TestMessages();
	TestJournal();
	TestInventory();
	if( argc > 1 )
	{
		const std::string folder = std::string( argv[1] ) + "/";
		config::ErrorList errors;
		CMessageTexts texts;
		journal_config_t journal;
		CInventoryLooks looks;
		std::string text;
		assert( ReadFile( folder + "messages.en.json", text ) && texts.Read( text, "messages.en.json", errors, [&]( const std::string &path, std::string &result ) { return ReadFile( folder + path, result ); }));
		assert( ReadFile( folder + "journal.json", text ) && journal.Read( text, "journal.json", errors ));
		assert( ReadFile( folder + "sprites/hud_inventory.json", text ) && looks.Read( text, "hud_inventory.json", errors ));
		for( const std::string &message : errors.Messages( ))
			std::printf( "%s\n", message.c_str( ));
		assert( errors.Empty( ));
	}
	std::puts( "hud_config_test: ok" );
	return 0;
}
