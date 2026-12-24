/*
scene_grass_vp.glsl - vertex uber shader for grass meshes
Copyright (C) 2015 Uncle Mike

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "const.h"
#include "mathlib.h"
#include "grassdata.h"
#if defined( APPLY_WEATHER )
#include "weather_surface.h"
#endif

attribute vec4		attr_Position;
attribute vec4		attr_Normal;
attribute vec4		attr_LightColor;
attribute vec4		attr_LightVecs;
attribute vec4		attr_LightStyles;

uniform mat4		u_ModelMatrix;
#if defined( PER_DRAW_LIGHTSTYLES )
uniform vec4		u_LightStyles;	// styles that a vertex can't index
#define LIGHTSTYLE_VALUE( n )	u_LightStyles[n]
#else
uniform float		u_LightStyleValues[MAX_LIGHTSTYLES];
#define LIGHTSTYLE_VALUE( n )	u_LightStyleValues[int( attr_LightStyles[n] )]
#endif
uniform vec4		u_GrassParams;
uniform vec3		u_ViewOrigin;
uniform float		u_RealTime;
	
varying vec2		var_TexDiffuse;
#if defined( APPLY_WEATHER )
varying vec2	var_Weather;
#endif
varying vec3		var_FrontLight;
varying vec3		var_BackLight;
varying vec3		var_Position;

vec3 ApplyLightStyleGrass( float scale, float packedLight, float packedDelux, vec3 N )
{
	vec3	lightmap = UnpackVector( packedLight );
	float	factor = 1.0;

#if defined( HAS_DELUXEMAP )
	vec3 deluxmap = UnpackVector( packedDelux );
	vec3 L = normalize(( deluxmap - 0.5 ) * 2.0 ); // get lightvector
	factor = max( dot( N, L ), GRASS_FLATSHADE );
#endif

#if defined( HAS_DELUXEMAP ) && defined( LIGHTVEC_DEBUG )
	return (deluxmap + N) * scale;
#else
	return lightmap * factor * scale;
#endif
}

void main( void )
{
#if defined( APPLY_FADE_DIST )
	float dist = distance( u_ViewOrigin, ( u_ModelMatrix * vec4( attr_Position.xyz, 1.0 )).xyz );
	float scale = GetGrassScale( attr_Normal.w, dist, u_GrassParams );
#else
	float dist = GRASS_ANIM_DIST + 1.0;	// disable animation
	float scale = 1.0;			// keep constant size
#endif
	int vertexNum = int( mod( attr_Normal.w, 16.0 ));
	int vertexID = vertexNum - 4 * ( vertexNum / 4 ); // equal to gl_VertexID & 3
	vec4 position = vec4( attr_Position.xyz + normalize( attr_Normal.xyz ) * ( attr_Position.w * scale ), 1.0 );	// in object space

	if( bool( dist < GRASS_ANIM_DIST ) && bool( vertexID == 1 || vertexID == 2 ))
	{
		position.x += sin( position.z + u_RealTime * 0.5 );
		position.y += cos( position.z + u_RealTime * 0.5 );
	}

	vec4 worldpos = u_ModelMatrix * position;
	gl_Position = gl_ModelViewProjectionMatrix * worldpos;
	var_TexDiffuse = GetTexCoordsForVertex( vertexNum );
	gl_ClipVertex = gl_ModelViewMatrix * worldpos;
#if defined( APPLY_WEATHER )
	// the snow lies on the tips
	var_Weather = WeatherPlant( worldpos.xyz, u_ViewOrigin );
	var_Weather.y *= bool( vertexID == 1 || vertexID == 2 ) ? 0.95 : 0.35;
#endif
	var_Position = worldpos.xyz;
	
#if !defined( LIGHTING_FULLBRIGHT )
	vec3 N = GetNormalForVertex( vertexNum );
	var_FrontLight = var_BackLight = vec3( 0.0 );

#if defined( APPLY_STYLE0 )
	scale = LIGHTSTYLE_VALUE( 0 );
	var_FrontLight += ApplyLightStyleGrass( scale, attr_LightColor.x, attr_LightVecs.x, N );
	var_BackLight += ApplyLightStyleGrass( scale, attr_LightColor.x, attr_LightVecs.x, -N );
#endif

#if defined( APPLY_STYLE1 )
	scale = LIGHTSTYLE_VALUE( 1 );
	var_FrontLight += ApplyLightStyleGrass( scale, attr_LightColor.y, attr_LightVecs.y, N );
	var_BackLight += ApplyLightStyleGrass( scale, attr_LightColor.y, attr_LightVecs.y, -N );
#endif

#if defined( APPLY_STYLE2 )
	scale = LIGHTSTYLE_VALUE( 2 );
	var_FrontLight += ApplyLightStyleGrass( scale, attr_LightColor.z, attr_LightVecs.z, N );
	var_BackLight += ApplyLightStyleGrass( scale, attr_LightColor.z, attr_LightVecs.z, -N );
#endif

#if defined( APPLY_STYLE3 )
	scale = LIGHTSTYLE_VALUE( 3 );
	var_FrontLight += ApplyLightStyleGrass( scale, attr_LightColor.w, attr_LightVecs.w, N );
	var_BackLight += ApplyLightStyleGrass( scale, attr_LightColor.w, attr_LightVecs.w, -N );
#endif
	// convert values back to normal range and clamp it
	var_FrontLight = min(( var_FrontLight * LIGHTMAP_SHIFT ), 1.0 );
	var_BackLight = min(( var_BackLight * LIGHTMAP_SHIFT ), 1.0 );

#if defined( LIGHTVEC_DEBUG )
	var_FrontLight = ( normalize( var_FrontLight ) + 1.0 ) * 0.5;
	var_BackLight = ( normalize( var_BackLight ) + 1.0 ) * 0.5;
#endif
#endif//LIGHTING_FULLBRIGHT
}