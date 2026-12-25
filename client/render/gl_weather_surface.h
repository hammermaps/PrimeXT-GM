/*
gl_weather_surface.h - wet and snowy surfaces
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#pragma once

#include "render_api/renderer_types.h"
#include "texture_handle.h"

void R_InitWeatherSurfaces( void );
// reads env_rain of the new map
void R_WeatherSurfacesNewMap( void );
void R_WeatherSurfacesSetup( const rain_params_t &params );
// once per frame, before the scene is drawn
void R_WeatherSurfacesFrame( void );
// the map has weather, its surfaces need the shaders for it
bool R_HasWeatherSurfaces( void );
TextureHandle R_WeatherMap( void );
// the map exists and has been measured close to the player
bool R_WeatherMapReady( void );
// height where rain and snow land, very high if it is not known
float R_WeatherHeightAt( float x, float y );

// Is the eye of the current view in water, slime or lava? Not the same as the water level of
// the player: a camera can be somewhere else.
bool R_ViewInLiquid( void );
// strength of the rain or snow of the whole map, 0 to 1, for the sky
void R_WeatherSky( float &amount, bool &snow );
// traces if rain falls close to a lamp, the housing around it doesn't matter
bool R_WeatherReaches( const Vector &origin );
// wetness, snow, 1 / size of the map, size of a cell
const float *R_WeatherSurfaceParams( void );
// density (0 is none), height, height of the low ground around the player
const float *R_GroundMistParams( void );
