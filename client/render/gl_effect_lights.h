/*
gl_effect_lights.h - light of glowing sprites, models and beams (scripts/effect_lights.json)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

struct cl_entity_s;

// colors of the lights of the engine (0 - 255) are as bright as env_dlight
static constexpr float ENGINE_LIGHT_SCALE = 2.0f / 255.0f;

bool EffectLights_Enabled( void );
void EffectLights_Init( void );		// registers the commands
void EffectLights_NewMap( void );
void EffectLights_AddEntity( const cl_entity_s *entity );
void EffectLights_AddBeamEntity( const cl_entity_s *beam );
void EffectLights_Update( void );	// puts the most important ones into tr.dlights
