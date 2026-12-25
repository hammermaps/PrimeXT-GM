/*
gl_sky_clouds.h - drifting clouds in front of the sky picture
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "render_api/renderer_types.h"
#include "texture_handle.h"

struct sky_clouds_state_t
{
	float	coverage;	// share of the sky behind clouds, 0 = nothing to draw
	float	darkness;	// how much darker the thick parts are
	float	overcast;	// how much the sky picture turns grey
	float	brightness;
	Vector	tint;
	float	offset[4];	// scroll of the near and the far layer
	float	scale;		// size of the clouds
	float	horizon;	// height above the horizon where they start, z of the direction
	float	flash;		// lightning, 0 to 1
	Vector	flashDir;
};

void R_InitSkyClouds( void );
void R_SkyCloudsNewMap( void );
void R_SetSkyClouds( const sky_clouds_t &params );
// once per frame, before the sky is drawn
void R_SkyCloudsFrame( void );
const sky_clouds_state_t &R_SkyCloudsState( void );
TextureHandle R_SkyCloudsTexture( void );
// how much of the sun is left behind the clouds, 0 to 1
float R_SkyCloudsSunFactor( void );
