/*
inventory_set_test.cpp - regression test of the reader for templates/inventory.json
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

g++ -std=c++17 -fsanitize=address -Igame_shared -Ibuild/vcpkg_installed/x64-linux/include tests/inventory_set_test.cpp \
	game_shared/inventory_set.cpp game_shared/config_file.cpp -o inventory_set_test
./inventory_set_test [more files to read without errors]
*/

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "inventory_set.h"

int main( int argc, char **argv )
{
	config::ErrorList errors;
	CInventorySet set;

	assert( set.Read( R"({
		"items": {
			"key": { "max_count": 1 },
			"cell": { "max_count": 5, "pickup_template": { "own_visual": { "model": "models/w_battery.mdl" } } },
			"card": { "pickup_template": "red_card" }
		},
		"special_items": { "item_antidote": { "max_count": 3 } } })", "test", errors ));
	assert( errors.Empty() && set.Items().size() == 3 );
	assert( set.Find( "key" )->maxCount == 1 && set.Find( "key" )->pickupTemplate.empty( ));
	assert( set.Find( "cell" )->maxCount == 5 && set.Find( "cell" )->pickupTemplate == "cell##pickup_template" );
	assert( set.Find( "card" )->maxCount == 0 && set.Find( "card" )->pickupTemplate == "red_card" );
	assert( !set.Find( "Key" ) && !set.Find( "" ));
	assert( set.SpecialLimit( "item_antidote" ) == 3 && set.SpecialLimit( "item_adrenaline" ) == 0 );

	rapidjson::Document templates;
	assert( config::ParseJson( templates, set.OwnTemplates(), nullptr, "templates", errors ));
	assert( templates.MemberCount() == 1 && templates["cell##pickup_template"]["own_visual"].HasMember( "model" ));

	set.Clear();
	assert( set.Read( "{}", "empty", errors ) && errors.Empty() && set.OwnTemplates().empty( ));
	assert( !set.Read( R"({ "items": { "a": { "max_count": -1 } } })", "negative", errors ));
	assert( !set.Read( R"({ "items": { "a": { "maxcount": 1 } } })", "key", errors ));
	assert( !set.Read( R"({ "special_items": { "item_battery": { "max_count": 1 } } })", "special", errors ));

	for( int i = 1; i < argc; i++ )
	{
		std::ifstream file( argv[i], std::ios::binary );
		const std::string text(( std::istreambuf_iterator<char>( file )), std::istreambuf_iterator<char>( ));
		errors.Clear();
		set.Clear();
		assert( set.Read( text, argv[i], errors ) && errors.Empty( ));
	}
	puts( "inventory_set_test: ok" );
	return 0;
}
