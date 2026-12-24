/*
groundmist_vp.glsl - mist above wet ground
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "mathlib.h"

varying vec2	var_TexCoord;
varying vec3	var_Ray;		// the depth of the view is 1
varying vec3	var_MistColor;

#if defined( WEATHER_SKY )
uniform samplerCube	u_WeatherSky;
#endif

void main( void )
{
	var_TexCoord = gl_MultiTexCoord0.xy;
	var_Ray = gl_Normal;
	gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;

	var_MistColor = vec3( 0.25 );
#if defined( WEATHER_SKY )
	// mist has the brightness of the sky, but not much of its color
	vec3 sky = vec3( 0.0 );
	for( int i = 0; i < 24; i++ )
	{
		float angle = float( i ) * 2.399963;
		sky += ConvertSRGBToLinear( textureLod( u_WeatherSky, vec3( cos( angle ), sin( angle ), 0.1 + float( i ) * 0.05 ), 0.0 ).rgb );
	}
	sky /= 24.0;
	var_MistColor = mix( vec3( GetLuminance( sky )), sky, 0.25 );
#endif
}
