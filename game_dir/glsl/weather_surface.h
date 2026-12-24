/*
weather_surface.h - wet and snowy surfaces
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#ifndef WEATHER_SURFACE_H
#define WEATHER_SURFACE_H

#include "material.h"

#define WET_F0_VALUE	0.05

uniform sampler2D	u_WeatherMap;		// height where rain and snow land, see gl_weather_surface.cpp
uniform vec4		u_WeatherParams;	// wetness, snow, 1 / size of the map, size of a cell

float WeatherHash( vec2 p )
{
	vec3 v = fract( vec3( p.xyx ) * 0.1031 );
	v += dot( v, v.yzx + 33.33 );
	return fract(( v.x + v.y ) * v.z );
}

float WeatherNoise( vec2 p )
{
	vec2 cell = floor( p );
	vec2 f = p - cell;
	f = f * f * ( 3.0 - 2.0 * f );
	return mix( mix( WeatherHash( cell ), WeatherHash( cell + vec2( 1.0, 0.0 )), f.x ),
		mix( WeatherHash( cell + vec2( 0.0, 1.0 )), WeatherHash( cell + vec2( 1.0, 1.0 )), f.x ), f.y );
}

// part of the rain that reaches this point
float WeatherExposure( vec3 position, vec3 normal, vec3 viewOrigin )
{
	// a wall gets what falls in front of it
	vec2 cells = ( position.xy + normal.xy * u_WeatherParams.w ) / u_WeatherParams.w - 0.5;
	vec2 corner = floor( cells );
	vec2 f = cells - corner;
	float texel = u_WeatherParams.w * u_WeatherParams.z;
	vec4 height;
	height.x = texture( u_WeatherMap, ( corner + vec2( 0.5, 0.5 )) * texel ).r;
	height.y = texture( u_WeatherMap, ( corner + vec2( 1.5, 0.5 )) * texel ).r;
	height.z = texture( u_WeatherMap, ( corner + vec2( 0.5, 1.5 )) * texel ).r;
	height.w = texture( u_WeatherMap, ( corner + vec2( 1.5, 1.5 )) * texel ).r;
	vec4 open = smoothstep( vec4( -32.0 ), vec4( -8.0 ), vec4( position.z ) - height );
	float exposure = smoothstep( 0.15, 0.65, mix( mix( open.x, open.y, f.x ), mix( open.z, open.w, f.x ), f.y ));

	// nothing is known far away, most of what is visible there is outside
	vec2 delta = abs( position.xy - viewOrigin.xy ) * u_WeatherParams.z;
	exposure = mix( exposure, 1.0, smoothstep( 0.4, 0.46, max( delta.x, delta.y )));
	return exposure * smoothstep( -0.4, 0.0, normal.z ); // not from below
}

#if defined( WEATHER_SKY )
uniform samplerCube	u_WeatherSky;

// a puddle is always under the open sky
vec3 PuddleReflection( vec3 position, vec3 worldNormal, vec3 viewOrigin )
{
	return ConvertSRGBToLinear( textureCube( u_WeatherSky, reflect( position - viewOrigin, worldNormal )).rgb );
}
#endif

// The normals of the surface and of the flat face are in the same space, the
// result is the strength of the reflection in the wet surface and in puddles.
vec2 ApplyWeather( vec3 position, vec3 worldNormal, vec3 viewOrigin, vec3 flatNormal, inout vec3 albedo, inout vec3 N, inout MaterialData mat )
{
	if( u_WeatherParams.x + u_WeatherParams.y <= 0.0 )
		return vec2( 0.0 );
	float exposure = WeatherExposure( position, worldNormal, viewOrigin );
	if( exposure <= 0.0 )
		return vec2( 0.0 );

	float noise = WeatherNoise( position.xy / 170.0 ) * 0.75 + WeatherNoise( position.xy / 47.0 ) * 0.25;
	float level = smoothstep( 0.9, 0.98, worldNormal.z );
	float wet = u_WeatherParams.x * exposure * mix( 0.6, 1.0, smoothstep( 0.0, 0.7, worldNormal.z ));
	float puddle = level * exposure * smoothstep( 0.0, 0.12, noise - 1.0 + 0.44 * u_WeatherParams.x );

	// water in the pores swallows light, metal has none
	albedo *= mix( 1.0, 0.5, wet * ( 1.0 - mat.metalness ));
	mat.smoothness = mix( mat.smoothness, max( mat.smoothness, 0.75 ), wet );
	mat.smoothness = mix( mat.smoothness, 0.95, puddle );
	N = normalize( mix( N, flatNormal, puddle * 0.9 ));

	float slope = smoothstep( 0.3, 0.8, worldNormal.z );
	float cover = exposure * slope * smoothstep( 0.0, 0.25, u_WeatherParams.y * 1.35 - 0.1 - noise * 0.9 );
	albedo = mix( albedo, vec3( 0.78, 0.82, 0.88 ) * ( 0.92 + 0.08 * noise ), cover );
	mat.smoothness = mix( mat.smoothness, 0.25, cover );
	mat.metalness = mix( mat.metalness, 0.0, cover );
	N = normalize( mix( N, flatNormal, cover * 0.7 ));
	return vec2( wet * 0.35 * ( 1.0 - puddle ), puddle ) * ( 1.0 - cover );
}

// Models have no puddles. The pattern has to move along with the model.
// Returns the strength of the reflection in the wet surface and the part covered with snow.
vec2 ApplyWeatherModel( vec3 position, vec3 worldNormal, vec3 viewOrigin, vec2 pattern, inout vec3 albedo, inout MaterialData mat )
{
	if( u_WeatherParams.x + u_WeatherParams.y <= 0.0 )
		return vec2( 0.0 );
	float exposure = WeatherExposure( position, worldNormal, viewOrigin );
	if( exposure <= 0.0 )
		return vec2( 0.0 );

	float wet = u_WeatherParams.x * exposure * mix( 0.5, 1.0, smoothstep( 0.0, 0.7, worldNormal.z ));
	albedo *= mix( 1.0, 0.6, wet * ( 1.0 - mat.metalness ));
	mat.smoothness = mix( mat.smoothness, max( mat.smoothness, 0.75 ), wet );

	float noise = WeatherNoise( pattern * 24.0 ) * 0.6 + WeatherNoise( pattern * 71.0 ) * 0.4;
	float cover = exposure * smoothstep( 0.2, 0.7, worldNormal.z ) * smoothstep( 0.0, 0.3, u_WeatherParams.y * 1.3 - noise );
	albedo = mix( albedo, vec3( 0.78, 0.82, 0.88 ), cover );
	mat.smoothness = mix( mat.smoothness, 0.25, cover );
	mat.metalness = mix( mat.metalness, 0.0, cover );
	return vec2( wet * 0.35 * ( 1.0 - cover ), cover );
}

// Thin leaves and blades: wetness and snow for a point that isn't below a roof
vec2 WeatherPlant( vec3 position, vec3 viewOrigin )
{
	if( u_WeatherParams.x + u_WeatherParams.y <= 0.0 )
		return vec2( 0.0 );
	return u_WeatherParams.xy * WeatherExposure( position, vec3( 0.0, 0.0, 1.0 ), viewOrigin );
}

vec3 PlantColor( vec3 albedo, float wet, float snow )
{
	return mix( albedo * mix( 1.0, 0.65, wet ), vec3( 0.78, 0.82, 0.88 ), snow );
}

#endif // WEATHER_SURFACE_H
