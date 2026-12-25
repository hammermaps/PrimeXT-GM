/*
 * Switches for the behaviour of the game, read from features/featureful_server.cfg.
 * Names and meaning are those of halflife-featureful. Without the file the defaults apply.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

struct game_features_t
{
	int	player_maxhealth = 100;
	int	player_maxarmor = 100;
	bool	suit_sentences = true;			// messages of the suit, except the logon
	bool	nosuit_allow_healthcharger = false;	// health chargers work without the suit
	int	scientist_random_heads = 4;		// heads to choose from if the map sets none
	bool	doors_blocked_recheck = false;		// a door goes on if it destroyed what blocked it
	bool	doors_blocked_fade_corpses = false;	// corpses that block a door disappear
	bool	opfor_grunts_dislike_civilians = false;	// military allies attack scientists and guards
	bool	racex_dislike_alien_military = true;
	bool	racex_dislike_gargs = true;
	bool	racex_dislike_alien_monsters = false;
	bool	monsters_eat_for_health = true;		// corpses heal the monsters that eat them
	bool	blackops_classify = false;		// assassins are of the class of the black ops, not of the military
	bool	medic_drop_healthkit = false;		// a dead medic leaves a health kit if it has enough medicine
	int	handle_tiny_creatures = 0;		// that block a door: 0 nothing special, 1 crush, 2 ignore
};

extern game_features_t g_features;

void GameFeatures_Init( void );				// reads the file and registers the command "game_features"
void GameFeatures_ReportErrors( entvars_t *pevPlayer );	// tells the player if configuration files have errors
