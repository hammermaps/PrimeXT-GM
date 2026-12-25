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
	{ "nail", { 8, 8, 8 } },
	{ "plr_nail", { 8, 8, 8 } },
	{ "bullsquid_toxicity", { 0, 1, 1 } },	// 1: also spits toxic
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
	{ "zaptrap_sense_radius", { 244, 244, 244 } },
	{ "zaptrap_respawn_time", { 18, 18, 18 } },
	{ "plr_medkitshot", { 10, 10, 10 } },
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
	{ "otis_health", { 0, 0, 0 } },		// 0: as Barney
	{ "cleansuit_scientist_health", { 0, 0, 0 } },	// 0: as the scientist
	{ "barnacle_health", { 25, 25, 25 } },
	{ "islave_zap_rate", { 1, 1, 1.5f } },		// speed of the zap animation
	{ "islave_revival", { 0, 0, 1 } },		// whether Vortigaunts revive their dead
	{ "zombie_barney_health", { 50, 50, 100 } },
	{ "zombie_barney_dmg_one_slash", { 10, 20, 20 } },
	{ "zombie_barney_dmg_both_slash", { 25, 40, 40 } },
	{ "zombie_soldier_health", { 60, 60, 120 } },
	{ "zombie_soldier_dmg_one_slash", { 10, 20, 20 } },
	{ "zombie_soldier_dmg_both_slash", { 25, 40, 40 } },
	{ "gonome_health", { 85, 85, 160 } },
	{ "gonome_dmg_one_slash", { 10, 20, 20 } },
	{ "gonome_dmg_guts", { 10, 10, 15 } },
	{ "gonome_dmg_one_bite", { 7, 14, 14 } },
	{ "gonome_lock_player", { 0, 0, 0 } },		// 1: the player can't move while the gonome bites
	{ "pitdrone_health", { 40, 40, 110 } },
	{ "pitdrone_dmg_bite", { 15, 25, 25 } },	// both claws
	{ "pitdrone_dmg_whip", { 25, 35, 35 } },	// one claw
	{ "pitdrone_dmg_spit", { 10, 10, 15 } },
	{ "shockroach_health", { 10, 10, 20 } },
	{ "shockroach_dmg_bite", { 5, 10, 10 } },
	{ "shockroach_lifespan", { 10, 10, 10 } },	// seconds, less than 0: does not die by itself
	{ "762_bullet", { 35, 35, 40 } },	// sniper rifle of a monster
	{ "357_bullet", { 32, 32, 32 } },	// Desert Eagle of a monster
	{ "556_bullet", { 12, 12, 12 } },		// M249 of a monster
	{ "pitworm_health", { 70, 90, 100 } },	// damage until it flinches
	{ "pitworm_dmg_swipe", { 30, 40, 50 } },
	{ "pitworm_dmg_beam", { 10, 15, 20 } },
	{ "geneworm_health", { 70, 90, 100 } },	// damage for one of four wounds
	{ "geneworm_dmg_spit", { 10, 20, 30 } },
	{ "geneworm_dmg_hit", { 20, 30, 40 } },	// of trigger_geneworm_hit
	{ "hgrunt_ally_health", { 50, 50, 50 } },
	{ "hgrunt_ally_kick", { 10, 10, 5 } },
	{ "hgrunt_ally_pellets", { 5, 5, 3 } },
	{ "hgrunt_ally_gspeed", { 600, 600, 600 } },
	{ "hgrunt_ally_gren_launch_delay", { 6, 6, 6 } },	// seconds
	{ "hgrunt_ally_gren_throw_delay", { 6, 6, 6 } },
	{ "medic_ally_health", { 50, 50, 50 } },
	{ "medic_ally_kick", { 10, 10, 5 } },
	{ "medic_ally_gspeed", { 600, 600, 600 } },
	{ "medic_ally_heal", { 200, 120, 75 } },	// health it can give in its life
	{ "torch_ally_health", { 50, 50, 50 } },
	{ "torch_ally_kick", { 10, 10, 5 } },
	{ "torch_ally_gspeed", { 600, 600, 600 } },
	{ "massassin_health", { 50, 50, 80 } },
	{ "massassin_kick", { 15, 25, 25 } },
	{ "massassin_gspeed", { 400, 600, 800 } },
	{ "shocktrooper_health", { 50, 50, 80 } },
	{ "shocktrooper_health_factor", { 2.5f, 2.5f, 2.5f } },
	{ "shocktrooper_kick", { 5, 10, 10 } },
	{ "shocktrooper_gspeed", { 400, 600, 800 } },
	{ "shocktrooper_maxcharge", { 8, 8, 8 } },	// shots of the shock rifle
	{ "shocktrooper_rchgspeed", { 1, 1, 1 } },	// seconds for a new shot
	{ "voltigore_health", { 320, 320, 450 } },
	{ "voltigore_dmg_punch", { 30, 40, 50 } },
	{ "voltigore_dmg_beam", { 40, 50, 60 } },
	{ "voltigore_dmg_explode", { 40, 50, 60 } },	// while it dies, ten times a second
	{ "babyvoltigore_health", { 60, 60, 120 } },
	{ "babyvoltigore_dmg_punch", { 10, 15, 20 } },
	{ "panthereye_health", { 150, 150, 150 } },
	{ "panthereye_dmg_claw", { 20, 20, 20 } },
	{ "floater_health", { 30, 40, 50 } },
	{ "floater_explode", { 55, 60, 75 } },
	{ "floater_basespeed", { 100, 100, 100 } },
	{ "floater_extraspeed", { 400, 400, 400 } },	// added while it swells
	{ "floater_bloat_time", { 2.1f, 2.1f, 2.1f } },
	{ "floater_bloat_distance", { 128, 128, 128 } },
	{ "civilian_health", { 0, 0, 0 } },	// 0: as the scientist
	{ "rgrunt_explode", { 100, 100, 100 } },
	{ "hwgrunt_health", { 100, 110, 120 } },
	{ "archer_health", { 20, 20, 30 } },
	{ "archer_dmg_bite", { 15, 20, 25 } },
	{ "archer_dmg_zap", { 10, 15, 20 } },
	{ "flybee_health", { 100, 120, 140 } },
	{ "flybee_dmg_kick", { 15, 20, 20 } },
	{ "flybee_dmg_beam", { 35, 40, 40 } },
	{ "flybee_dmg_flyball", { 15, 20, 20 } },
	{ "flybee_maxspeed", { 400, 400, 400 } },
	{ "robocop_health", { 400, 400, 400 } },
	{ "robocop_dmg_mortar", { 100, 140, 170 } },
	{ "robocop_dmg_fist", { 50, 60, 80 } },
	{ "robocop_sw_radius", { 450, 450, 450 } },
	{ "kingpin_health", { 400, 500, 600 } },
	{ "kingpin_plasma_blast", { 45, 55, 65 } },
	{ "kingpin_melee", { 30, 35, 40 } },
	{ "kingpin_shield", { 200, 250, 300 } },
	{ "kingpin_lightning", { 22, 26, 26 } },
	{ "tor_health", { 600, 700, 800 } },
	{ "tor_punch", { 40, 50, 55 } },
	{ "tor_energybeam", { 2, 3, 3 } },
	{ "tor_sonicblast", { 15, 15, 15 } },
	{ "tor_lift_speed_ground", { 200, 200, 200 } },
	{ "tor_lift_speed", { 120, 120, 120 } },
	{ "stuka_health", { 30, 50, 70 } },
	{ "stuka_dmg_slash", { 15, 20, 25 } },
	{ "stuka_dmg_bomb", { 10, 20, 35 } },
	{ "babygargantua_health", { 400, 500, 600 } },
	{ "babygargantua_dmg_slash", { 10, 25, 25 } },
	{ "babygargantua_dmg_fire", { 2, 3, 3 } },
	{ "babygargantua_dmg_stomp", { 40, 50, 50 } },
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
