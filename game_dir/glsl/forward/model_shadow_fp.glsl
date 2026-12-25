/*
model_shadow_fp.glsl - shadows of moving objects in the light of the map
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "const.h"
#include "mathlib.h"

#define SHADOW_SAMPLES	12

uniform sampler2D	u_DepthMap;
uniform sampler2DShadow	u_ShadowMap;
uniform float		u_zFar;
uniform vec2		u_ScreenSizeInv;
uniform vec3		u_ViewOrigin;
uniform vec4		u_ModelShadow[6];	// see DrawVolume in gl_model_shadows.cpp

varying vec3	var_Ray;

void main( void )
{
	vec3 center = u_ModelShadow[0].xyz;
	float radius = u_ModelShadow[0].w;
	vec3 lightDir = u_ModelShadow[3].xyz;
	float shadowLength = u_ModelShadow[3].w;

	float sceneDepth = linearizeDepth( u_zFar, texture( u_DepthMap, gl_FragCoord.xy * u_ScreenSizeInv ).r );
	vec3 position = u_ViewOrigin + var_Ray * ( sceneDepth / dot( var_Ray, u_ModelShadow[4].xyz ));
	vec3 normal = cross( dFdx( position ), dFdy( position ));

	vec3 offset = position - center;
	vec2 coord = vec2( dot( offset, u_ModelShadow[1].xyz ), dot( offset, u_ModelShadow[2].xyz )) / radius;
	float along = -dot( offset, lightDir );	// distance behind the center of the object
	if( abs( coord.x ) > 1.0 || abs( coord.y ) > 1.0 || along < -radius || along > shadowLength )
		discard;

	// the farther away, the softer
	float blur = ( 1.0 + 0.05 * max( along + radius * 0.5, 0.0 )) / radius;
	float depth = min(( along - 1.5 ) / radius * 0.5 + 0.5, 0.9999 );
	float rotation = 6.2831853 * fract( 52.9829189 * fract( dot( gl_FragCoord.xy, vec2( 0.06711056, 0.00583715 ))));
	float size = u_ModelShadow[4].w;
	float texel = u_ModelShadow[5].w;
	vec2 tile = vec2( u_ModelShadow[1].w, u_ModelShadow[2].w );
	float lit = 0.0;
	for( int i = 0; i < SHADOW_SAMPLES; i++ )
	{
		float angle = float( i ) * 2.399963 + rotation;
		vec2 tap = coord + vec2( cos( angle ), sin( angle )) * sqrt(( float( i ) + 0.5 ) / float( SHADOW_SAMPLES )) * blur;
		tap = clamp(( tap * 0.5 + 0.5 ) * size, vec2( texel ), vec2( size - texel ));
		lit += texture( u_ShadowMap, vec3( tile + tap, depth ));
	}
	float shadow = 1.0 - lit / float( SHADOW_SAMPLES );
	if( shadow <= 0.0 )
		discard;

	// the direct light is missing, but only where it would arrive
	normal *= dot( normal, var_Ray ) > 0.0 ? -1.0 : 1.0;
	float facing = dot( normal, lightDir ) / max( length( normal ), 0.000001 );
	float direct = u_ModelShadow[5].x * max( facing, 0.0 );
	// close to the object a part of the light from all sides is blocked too
	float contact = 0.6 * exp( -max( along - radius * 0.5, 0.0 ) / 48.0 ) * smoothstep( 0.0, 0.2, facing );
	float part = ( direct + u_ModelShadow[5].y * contact ) / ( direct + u_ModelShadow[5].y );
	part *= shadow * u_ModelShadow[5].z * ( 1.0 - smoothstep( shadowLength - 16.0, shadowLength, along ));

	gl_FragColor = vec4( vec3( 1.0 - part ), 1.0 );
}
