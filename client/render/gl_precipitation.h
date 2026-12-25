/*
gl_precipitation.h - falling rain and snow, splashes, drops on the camera
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "render_api/renderer_types.h"

void R_InitPrecipitation( void );
void R_PrecipitationNewMap( void );
void R_PrecipitationSetup( const rain_params_t &params );
// once per frame, before the scene is drawn. The height is that of env_rain
void R_PrecipitationFrame( float height );
// it needs the map with the heights of gl_weather_surface.h
bool R_HasPrecipitation( void );
// false if the classic sprites have to be drawn
bool R_DrawPrecipitation( void );
void R_SetPrecipVolume( const precip_volume_t &volume );
void R_DrawPrecipVolumes( void );
// strength (0 is none), way that the drops ran down, seconds, aspect ratio
const float *R_LensDropParams( void );
