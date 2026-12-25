/*
 * Skill values by name ("sk_<name>1" to "sk_<name>3" for easy, medium and hard), changeable in skill.cfg.
 * For new entities. The older ones are read into gSkillData.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

void SkillValues_Init( void );			// registers the cvars with their usual values
bool SkillValue_Exists( const char *name );	// also those of gSkillData, with or without "sk_"
float SkillValue( const char *name );		// for the current skill level
