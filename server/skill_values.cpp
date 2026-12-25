/*
 * Skill values by name, see skill_values.h
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "skill.h"
#include "skill_values.h"
#include <list>
#include <string>

struct skill_default_t
{
	const char	*name;
	float		values[3];
};

static const skill_default_t g_skillDefaults[] =
{
	{ "op4mortar", { 200, 200, 200 } },
	{ "plr_spore", { 50, 50, 50 } },
	{ "plr_spore_direct", { 50, 50, 50 } },
	{ "plr_shockroachs", { 10, 10, 10 } },
	{ "plr_shockroachm", { 15, 15, 15 } },
	{ "shockroach", { 10, 10, 10 } },
	{ "plr_eagle", { 34, 34, 34 } },
	{ "plr_uzi", { 5, 5, 5 } },
	{ "plr_556_bullet", { 15, 15, 15 } },		// M249
	{ "plr_762_bullet", { 100, 100, 100 } },	// sniper rifle
	{ "plr_grapple", { 25, 25, 25 } },
	{ "plr_shockroach_discharge_factor", { 100, 100, 100 } },	// damage for each shot that is left, under water
	{ "penguin_health", { 2, 2, 2 } },
	{ "penguin_dmg_bite", { 10, 10, 10 } },
	{ "penguin_dmg_pop", { 100, 100, 100 } },
	{ "penguin_add_dmg_pop", { 100, 100, 100 } },	// after each bite
	{ "penguin_max_dmg_pop", { 500, 500, 500 } },
	{ "plr_knife", { 10, 10, 10 } },
	{ "plr_knife_stab_base", { 20, 20, 20 } },	// secondary attack
	{ "plr_knife_stab_factor", { 10, 10, 10 } },	// more damage for each second
	{ "plr_knife_stab_max", { 100, 100, 100 } },
	{ "plr_pipewrench", { 20, 20, 20 } },
	{ "plr_pipewrench_wind_base", { 25, 25, 25 } },
	{ "plr_pipewrench_wind_factor", { 20, 20, 20 } },
	{ "plr_pipewrench_wind_max", { 150, 150, 150 } },
	{ "plr_displacer_self", { 5, 5, 5 } },
	{ "plr_displacer_other", { 250, 250, 250 } },
	{ "plr_displacer_radius", { 300, 300, 300 } },
	{ "displacer_beam_dmg", { 25, 25, 25 } },
	{ "displacer_beam_radius", { 15, 15, 15 } },
	{ "antidote_time", { 10, 10, 10 } },		// seconds without poison and nerve gas after an antidote was used
	{ "antirad_time", { 10, 10, 10 } },		// the same for radiation
	{ "adrenaline_health", { 25, 25, 25 } },	// health after the revival
	{ "adrenaline_duration", { 3, 3, 3 } },		// seconds in which it prevents further deaths
	{ "adrenaline_deathsaves", { 1, 1, 1 } },	// number of them
	{ "healthcharger_rate", { 1, 1, 1 } },		// health in 0.1 seconds
	{ "suitcharger_rate", { 1, 1, 1 } },		// the same for armor
	{ "eyescanner_sentence_delay", { 0, 0, 0 } },	// seconds between the sound and the sentence
};

static std::string CvarName( const char *name, int level )
{
	return std::string( Q_strnicmp( name, "sk_", 3 ) ? "sk_" : "" ) + name + std::to_string( level );
}

void SkillValues_Init( void )
{
	struct storage_t
	{
		std::string	name, value;
		cvar_t		cvar;
	};
	static std::list<storage_t> storage;	// the engine keeps the pointers

	for( const skill_default_t &skill : g_skillDefaults )
	{
		for( int i = 0; i < 3; i++ )
		{
			storage.push_back( { CvarName( skill.name, i + 1 ), va( "%g", skill.values[i] ), {} } );
			storage_t &entry = storage.back();
			entry.cvar.name = (char *)entry.name.c_str();
			entry.cvar.string = (char *)entry.value.c_str();
			CVAR_REGISTER( &entry.cvar );
		}
	}
}

bool SkillValue_Exists( const char *name )
{
	return CVAR_GET_POINTER( CvarName( name, 1 ).c_str( )) != NULL;
}

float SkillValue( const char *name )
{
	const int level = bound( 1, gSkillData.iSkillLevel, 3 );
	return CVAR_GET_FLOAT( CvarName( name, level ).c_str( ));
}
