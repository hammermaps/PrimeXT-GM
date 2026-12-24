/*
foliage.h - instanced trees and bushes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef FOLIAGE_H
#define FOLIAGE_H

// must match FOLIAGE_VIEWS and FOLIAGE_VIEW_COLUMNS in gl_foliage.cpp
#define FOLIAGE_VIEWS		16.0
#define FOLIAGE_VIEW_COLUMNS	8.0

#if defined( APPLY_WEATHER )
#include "weather_surface.h"
varying vec2	var_Weather;	// wetness, snow
#endif

#if defined( GLSL_SHADER_VERTEX )
attribute vec3	attr_Position;
attribute vec3	attr_Normal;
attribute vec2	attr_TexCoord0;
attribute vec4	attr_LightNums0;	// per instance: origin, scale
attribute vec4	attr_LightNums1;	// per instance: cosine and sine of the yaw, fade, phase of the wind

uniform vec3	u_ViewOrigin;
uniform float	u_RealTime;

vec3 FoliageRotate( const in vec3 v )
{
	return vec3( v.x * attr_LightNums1.x - v.y * attr_LightNums1.y, v.x * attr_LightNums1.y + v.y * attr_LightNums1.x, v.z );
}

// The impostor is a quad in the xz plane that turns to the viewer. Its texture holds
// the model from FOLIAGE_VIEWS directions, the nearest one is taken.
vec3 FoliagePosition( out vec2 texCoord )
{
	vec3 position;
	texCoord = attr_TexCoord0;

#if defined( FOLIAGE_IMPOSTOR )
	vec2 dir = u_ViewOrigin.xy - attr_LightNums0.xy;
	dir = ( dot( dir, dir ) > 0.01 ) ? normalize( dir ) : vec2( 1.0, 0.0 );
	position = vec3( -dir.y * attr_Position.x, dir.x * attr_Position.x, attr_Position.z );

	vec2 local = vec2( dir.x * attr_LightNums1.x + dir.y * attr_LightNums1.y, dir.y * attr_LightNums1.x - dir.x * attr_LightNums1.y );
	float view = mod( floor( atan( local.y, local.x ) / 6.2831853 * FOLIAGE_VIEWS + 0.5 ) + FOLIAGE_VIEWS, FOLIAGE_VIEWS );
	texCoord += vec2( mod( view, FOLIAGE_VIEW_COLUMNS ), floor( view / FOLIAGE_VIEW_COLUMNS ));
	texCoord /= vec2( FOLIAGE_VIEW_COLUMNS, FOLIAGE_VIEWS / FOLIAGE_VIEW_COLUMNS );
#else
	position = FoliageRotate( attr_Position );
#endif

#if !defined( FOLIAGE_SHADOW )	// kept shadow maps don't move
	vec2 sway = sin( vec2( 1.3, 1.1 ) * u_RealTime + attr_LightNums1.w + vec2( 0.0, 1.7 ));
	position.xy += sway * 0.01 * max( attr_Position.z, 0.0 );
#endif
	return position * attr_LightNums0.w + attr_LightNums0.xyz;
}
#endif//GLSL_SHADER_VERTEX

#if defined( GLSL_SHADER_FRAGMENT )
uniform sampler2D	u_ColorMap;
#if defined( FOLIAGE_IMPOSTOR )
uniform sampler2D	u_NormalMap;
#endif

varying vec2	var_TexDiffuse;
varying vec3	var_Normal;
varying vec3	var_Instance;	// cosine and sine of the yaw, fade

// Two levels of detail share the pixels while they change: the coming one gets the
// share "fade", the other one has the negative value and takes the rest.
void FoliageFade( void )
{
#if defined( FOLIAGE_FADE )
	float noise = fract( 52.9829189 * fract( dot( floor( gl_FragCoord.xy ), vec2( 0.06711056, 0.00583715 ))));
	if(( var_Instance.z > 0.0 ) ? noise >= var_Instance.z : noise < -var_Instance.z )
		discard;
#endif
}

void FoliageAlphaTest( float alpha )
{
#if defined( FOLIAGE_MASKED )
	// thin leaves would vanish in the small mipmaps
	vec2 size = var_TexDiffuse * vec2( textureSize( u_ColorMap, 0 ));
	vec2 dx = dFdx( size ), dy = dFdy( size );
	float level = max( 0.0, 0.5 * log2( max( dot( dx, dx ), dot( dy, dy ))));
	if( alpha * ( 1.0 + level * 0.25 ) < 0.5 )
		discard;
#endif
}

vec3 FoliageNormal( void )
{
#if defined( FOLIAGE_IMPOSTOR )
	vec3 n = texture( u_NormalMap, var_TexDiffuse ).xyz * 2.0 - 1.0;
	n = vec3( n.x * var_Instance.x - n.y * var_Instance.y, n.x * var_Instance.y + n.y * var_Instance.x, n.z );
	return normalize( n + vec3( 0.0, 0.0, 0.001 ));
#else
	return normalize( var_Normal );
#endif
}

#if defined( APPLY_WEATHER )
vec3 FoliageWeather( const in vec3 albedo, const in vec3 N )
{
	float snow = smoothstep( 0.0, 0.7, N.z );
#if defined( FOLIAGE_MASKED )
	snow = 0.3 + 0.7 * smoothstep( -0.3, 0.6, N.z );	// it lies on the edges of leaves, too
#endif
	return PlantColor( albedo, var_Weather.x, var_Weather.y * snow );
}
#endif

// leaves let a part of the light through
float FoliageDiffuse( const in vec3 N, const in vec3 L )
{
#if defined( FOLIAGE_MASKED )
	return clamp( dot( N, L ) * 0.5 + 0.5, 0.0, 1.0 );
#else
	return clamp( dot( N, L ), 0.0, 1.0 );
#endif
}
#endif//GLSL_SHADER_FRAGMENT

#endif//FOLIAGE_H
