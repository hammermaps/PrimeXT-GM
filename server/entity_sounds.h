/*
 * Sounds of entities by name, see game_shared/sound_scripts.h. The file sound/soundscripts.json can change them.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "sound_scripts.h"

// shared by several entities
extern const sound_script_default_t SOUND_ITEM_PICKUP;
extern const sound_script_default_t SOUND_NPC_9MM;
extern const sound_script_default_t SOUND_NPC_SHOTGUN;
extern const sound_script_default_t SOUND_NPC_GRENADE_LAUNCH;
extern const sound_script_default_t SOUND_NPC_RELOAD;
extern const sound_script_default_t SOUND_NPC_9MM_SINGLE;
extern const sound_script_default_t SOUND_NPC_SNIPER;
extern const sound_script_default_t SOUND_NPC_CRASH;
extern const sound_script_default_t SOUND_NPC_SPIT_TOUCH;
extern const sound_script_default_t SOUND_NPC_SPIT_HIT;
extern const sound_script_default_t SOUND_NPC_ATTACK_HIT;
extern const sound_script_default_t SOUND_NPC_ATTACK_MISS;

void SoundScripts_Init( void );		// registers the command "dump_soundscripts"
void SoundScripts_Load( void );		// for every map, before the first entity precaches its sounds
bool SoundScripts_Read( std::string_view text, std::string_view fileName, config::ErrorList &errors );	// more of them from another file
void SoundScripts_PrecacheCommon( void );
const config::ErrorList &SoundScripts_Errors( void );
