/*
renderer_types.h - data types and constants shared between client and renderer
Copyright (C) 2026 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#ifndef RENDERER_TYPES_H
#define RENDERER_TYPES_H
#include "mathlib.h"

// rain message data
typedef struct rain_params_s
{
	int	dripsPerSecond;
	float	distFromPlayer;
	float	windX, windY;
	float	randX, randY;
	int	weatherMode;	// 0 - snow, 1 - rain
	float	globalHeight;
} rain_params_t;

// fog of env_fog, it replaces that of the map
typedef struct fog_params_s
{
	bool	active;
	bool	sky;		// covers the sky, too
	Vector	color;		// sRGB, 0 - 1
	float	density;		// half of the light is lost after 1 / density units
	float	start, height;	// like fog_start and fog_height of the map
	float	fadeTime;
} fog_params_t;

// rain or snow in a box
typedef struct precip_volume_s
{
	int		key;		// entity
	int		flags;		// PRECIP_VOL_*
	Vector	center, size;
	float	dripsPerSecond;
	Vector	color;		// 0 - 1
	float	alpha;
	Vector	splashColor;	// 0 - 1
	float	flakeScale, speedScale;	// 1 = usual
} precip_volume_t;

// clouds of env_clouds, see gl_sky_clouds.cpp
typedef struct
{
	bool	active;		// false: the clouds of the weather, if there is any
	float	coverage, darkness, overcast, brightness;	// 0 - 1, brightness up to 3
	float	speed, yaw, scale;	// 1 = usual
	float	horizon;	// degrees above the horizon where they start
	float	lightning;	// flashes per minute
	float	fadeTime;	// seconds
	Vector	tint;		// 0 - 1
	char	texture[64];	// picture that repeats, empty = the built-in one
} sky_clouds_t;

// light types
#define LIGHT_SPOT	0	// standard projection light
#define LIGHT_OMNI	1	// omnidirectional light
#define LIGHT_DIRECTIONAL	2	// parallel light (sun light)

// dlight flags
#define DLF_NOSHADOWS	BIT( 0 )
#define DLF_VANILLA		BIT( 9 )

#endif//RENDERER_TYPES_H
