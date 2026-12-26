/*
grapple_target.cpp - what the barnacle grapple can hold
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "grapple_target.h"
#include <string_view>
#include <unordered_map>
#include "entity_templates.h"

static const std::unordered_map<std::string_view, grapple_size_t> g_sizes =
{
	{ "ammo_spore", GRAPPLE_FIXED },
	{ "monster_alien_grunt", GRAPPLE_LARGE },
	{ "monster_alien_slave", GRAPPLE_MEDIUM },
	{ "monster_babycrab", GRAPPLE_SMALL },
	{ "monster_archer", GRAPPLE_SMALL },
	{ "monster_archerfish", GRAPPLE_SMALL },
	{ "monster_barnacle", GRAPPLE_FIXED },
	{ "monster_barney", GRAPPLE_MEDIUM },
	{ "monster_bigmomma", GRAPPLE_LARGE },
	{ "monster_bloater", GRAPPLE_SMALL },
	{ "monster_bullchicken", GRAPPLE_MEDIUM },
	{ "monster_cockroach", GRAPPLE_SMALL },
	{ "monster_flybee", GRAPPLE_MEDIUM },
	{ "monster_gargantua", GRAPPLE_LARGE },
	{ "monster_geneworm", GRAPPLE_FIXED },
	{ "monster_gonome", GRAPPLE_LARGE },
	{ "monster_gman", GRAPPLE_MEDIUM },
	{ "monster_headcrab", GRAPPLE_SMALL },
	{ "monster_houndeye", GRAPPLE_MEDIUM },
	{ "monster_human_assassin", GRAPPLE_MEDIUM },
	{ "monster_human_grunt", GRAPPLE_MEDIUM },
	{ "monster_human_grunt_ally", GRAPPLE_MEDIUM },
	{ "monster_human_medic_ally", GRAPPLE_MEDIUM },
	{ "monster_human_torch_ally", GRAPPLE_MEDIUM },
	{ "monster_hwgrunt", GRAPPLE_MEDIUM },
	{ "monster_ichthyosaur", GRAPPLE_LARGE },
	{ "monster_leech", GRAPPLE_SMALL },
	{ "monster_nihilanth", GRAPPLE_LARGE },
	{ "monster_penguin", GRAPPLE_SMALL },
	{ "monster_pitdrone", GRAPPLE_MEDIUM },
	{ "monster_pitworm", GRAPPLE_LARGE },
	{ "monster_pitworm_up", GRAPPLE_LARGE },
	{ "monster_rat", GRAPPLE_SMALL },
	{ "monster_scientist", GRAPPLE_MEDIUM },
	{ "monster_cleansuit_scientist", GRAPPLE_MEDIUM },
	{ "monster_otis", GRAPPLE_MEDIUM },
	{ "monster_civilian", GRAPPLE_MEDIUM },
	{ "monster_robogrunt", GRAPPLE_MEDIUM },
	{ "monster_babygarg", GRAPPLE_LARGE },
	{ "monster_panthereye", GRAPPLE_MEDIUM },
	{ "monster_panther", GRAPPLE_MEDIUM },
	{ "monster_floater", GRAPPLE_SMALL },
	{ "monster_recruit", GRAPPLE_MEDIUM },
	{ "monster_drillsergeant", GRAPPLE_MEDIUM },
	{ "monster_op4loader", GRAPPLE_FIXED },
	{ "monster_shockroach", GRAPPLE_SMALL },
	{ "monster_shocktrooper", GRAPPLE_LARGE },
	{ "monster_male_assassin", GRAPPLE_MEDIUM },
	{ "monster_alien_tor", GRAPPLE_LARGE },
	{ "monster_kingpin", GRAPPLE_LARGE },
	{ "monster_alien_voltigore", GRAPPLE_LARGE },
	{ "monster_alien_babyvoltigore", GRAPPLE_SMALL },
	{ "monster_sitting_scientist", GRAPPLE_MEDIUM },
	{ "monster_snark", GRAPPLE_SMALL },
	{ "monster_stukabat", GRAPPLE_SMALL },
	{ "monster_tentacle", GRAPPLE_FIXED },
	{ "monster_zombie", GRAPPLE_MEDIUM },
	{ "monster_zombie_barney", GRAPPLE_MEDIUM },
	{ "monster_zombie_soldier", GRAPPLE_MEDIUM },
};

grapple_size_t Grapple_SizeOf( CBaseEntity *entity )
{
	if( entity->IsPlayer( ))
		return GRAPPLE_MEDIUM;
	const int own = EntityTemplates_GrappleSize( entity );
	if( own >= 0 )
		return static_cast<grapple_size_t>( own );
	const auto it = g_sizes.find( entity->GetClassname( ));
	return it != g_sizes.end() ? it->second : GRAPPLE_NOT_A_TARGET;
}
