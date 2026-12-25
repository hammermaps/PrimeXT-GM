/*
object_hint_set_test.cpp - regression test of the reader for templates/objecthint.json
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/*
g++ -std=c++17 -fsanitize=address -Igame_shared -Ibuild/vcpkg_installed/x64-linux/include tests/object_hint_set_test.cpp \
	game_shared/object_hint_set.cpp game_shared/config_file.cpp -o object_hint_set_test && ./object_hint_set_test
*/

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include "object_hint_set.h"

int main()
{
	config::ErrorList errors;
	CObjectHintSet set;
	assert( set.Empty( ));
	assert( set.Read( R"({
		"visuals": { "a": { "sprite": "a.spr", "color": "#FF8000", "scale": 2 }, "b": { "sprite": "b.spr" } },
		"templates": {
			"button": { "interaction": { "default": "a", "unusable": null, "locked": "b" }, "distance": 900 },
			"pickup": { "scan": { "default": "b" }, "distance": 256, "vertical_offset": -4 },
			"wrong": { "scan": { "default": "c" } }
		},
		"entity_mapping": { "func_button": "button", "func_door": "missing" },
		"pickup_mapping": { "battery": "pickup" },
		"category_mapping": { "ammo": "pickup" }
	})", "hint.json", errors ));
	assert( errors.Messages().size() == 2 );	// visual "c", template "missing"

	const object_hint_t *button = set.ForClass( "FUNC_BUTTON" );
	assert( button == set.Find( "button" ) && button->interaction.normal.sprite == "a.spr" && button->interaction.normal.color[1] == 128 );
	assert( button->interaction.normal.scale == 2.0f && button->interaction.unusable.sprite.empty() && button->interaction.locked.sprite == "b.spr" );
	assert( !button->scan.Any() && !set.ForClass( "func_door" ));
	const object_hint_t *pickup = set.ForItem( "battery" );
	assert( pickup == set.ForCategory( "ammo" ) && !set.ForCategory( "weapon" ));
	assert( pickup->scan.unusable == pickup->scan.normal && pickup->verticalOffset == -4.0f );
	assert( set.MaxDistance() == 256.0f );	// only what is looked for

	assert( !set.Read( R"({ "visuals": { "a": { "sprite": "a.mdl" } } })", "hint.json", errors ));
	set.Clear();
	assert( set.Empty() && set.MaxDistance() == 0.0f );
	std::puts( "object_hint_set_test: ok" );
	return 0;
}
