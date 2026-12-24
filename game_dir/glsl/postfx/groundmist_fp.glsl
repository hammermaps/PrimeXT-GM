/*
groundmist_fp.glsl - mist above wet ground
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "const.h"
#include "mathlib.h"
#include "weather_surface.h"

#define MIST_STEPS	6
#define MIST_RANGE	3000.0	// must stay inside of the weather map

uniform sampler2D	u_DepthMap;
uniform float		u_zFar;
uniform float		u_RealTime;
uniform vec3		u_ViewOrigin;
uniform vec4		u_MistParams;	// density, height, height of the low ground

varying vec2	var_TexCoord;
varying vec3	var_Ray;
varying vec3	var_MistColor;

float MistDensity( vec3 position )
{
	float ground = texture( u_WeatherMap, position.xy * u_WeatherParams.z ).r;
	float above = position.z - ground;
	float density = exp( -max( above, 0.0 ) / u_MistParams.y );
	density *= smoothstep( -40.0, -8.0, above );		// nothing below a roof
	density *= exp( -max( ground - u_MistParams.z - 32.0, 0.0 ) / 96.0 );	// it lies on low ground, not on roofs
	return density;
}

void main( void )
{
	float sceneDepth = linearizeDepth( u_zFar, texture( u_DepthMap, var_TexCoord ).r );
	float rayLength = length( var_Ray );
	vec3 dir = var_Ray / rayLength;
	float near = 0.0;
	float far = min( sceneDepth * rayLength, MIST_RANGE );

	// only the part of the ray that is close to the ground
	float top = max( u_MistParams.z + 32.0, texture( u_WeatherMap, ( u_ViewOrigin.xy + dir.xy * far ) * u_WeatherParams.z ).r );
	top = min( top, u_MistParams.z + 256.0 ) + u_MistParams.y * 4.0;
	float distToTop = ( top - u_ViewOrigin.z ) / ( abs( dir.z ) < 0.0001 ? 0.0001 : dir.z );
	if( u_ViewOrigin.z > top )
	{
		if( dir.z >= 0.0 ) discard;
		near = distToTop;
	}
	else if( dir.z > 0.0 )
		far = min( far, distToTop );
	if( near >= far )
		discard;

	// a different offset in each pixel hides the small number of steps
	float offset = fract( 52.9829189 * fract( dot( gl_FragCoord.xy, vec2( 0.06711056, 0.00583715 ))));
	float amount = 0.0;
	float previous = 0.0;
	for( int i = 0; i < MIST_STEPS; i++ )
	{
		// shorter steps close to the viewer, or close to the ground if it is seen from above
		float next = ( float( i ) + 1.0 ) / float( MIST_STEPS );
		next = near > 0.0 ? next * ( 2.0 - next ) : next * next;
		vec3 position = u_ViewOrigin + dir * mix( near, far, mix( previous, next, offset ));
		amount += MistDensity( position ) * ( next - previous );
		previous = next;
	}

	vec3 middle = u_ViewOrigin + dir * mix( near, far, 0.35 );
	float drift = 0.65 + 0.7 * WeatherNoise( middle.xy / 260.0 + vec2( u_RealTime * 0.06, u_RealTime * 0.025 ));
	float alpha = 1.0 - exp( -amount * ( far - near ) * u_MistParams.x * drift );
	gl_FragColor = vec4( var_MistColor, min( alpha, 0.8 ));
}
