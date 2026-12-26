/*
particle_fp.glsl - soft, lit and procedural particles
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "mathlib.h"
#include "fog.h"

uniform sampler2D	u_ColorMap;
uniform sampler2D	u_DepthMap;
uniform sampler2D	u_ScreenMap;
uniform vec2	u_ScreenSizeInv;
uniform vec4	u_FogParams;

varying vec4	var_TexCoord;
varying vec2	var_Params;
varying vec4	var_Color;

float Hash( vec2 p )
{
	p = fract( p * vec2( 0.1031, 0.1030 ));
	p += dot( p, p.yx + 33.33 );
	return fract(( p.x + p.y ) * p.x );
}

float Noise( vec2 p )
{
	vec2 i = floor( p );
	vec2 f = fract( p );
	f = f * f * ( 3.0 - 2.0 * f );
	return mix( mix( Hash( i ), Hash( i + vec2( 1.0, 0.0 )), f.x ),
		mix( Hash( i + vec2( 0.0, 1.0 )), Hash( i + vec2( 1.0, 1.0 )), f.x ), f.y );
}

float Fbm( vec2 p )
{
	return Noise( p ) * 0.57 + Noise( p * 2.13 + 7.1 ) * 0.29 + Noise( p * 4.37 + 3.7 ) * 0.14;
}

// distance along the view of a depth value
float Distance( float depth )
{
	return gl_ProjectionMatrix[3][2] / ( depth * 2.0 - 1.0 + gl_ProjectionMatrix[2][2] );
}

void main( void )
{
	float shape = mod( var_Params.x, 8.0 );
	bool additive = var_Params.x >= 7.5;
	float soft = var_Params.y;
	float age = var_TexCoord.z;
	float seed = var_TexCoord.w;
	vec2 uv = var_TexCoord.xy;
	vec2 p = uv * 2.0 - 1.0;
	vec4 color = var_Color;

	if( shape < 0.5 )
	{
		color *= texture2D( u_ColorMap, uv );
	}
	else if( shape < 1.5 )
	{
		// smoke: a cloud with a ragged border which changes while it ages
		float n = Fbm( uv * 3.5 + vec2( seed * 31.0, seed * 17.0 - age * 1.2 ));
		float body = length( p ) + ( n - 0.5 ) * 1.3;
		color.a *= ( 1.0 - smoothstep( 0.3, 1.0, body )) * ( 0.4 + 0.9 * n ) * ( 1.0 - smoothstep( 0.85, 1.0, length( p )));
		color.rgb *= 0.65 + 0.7 * n;
	}
	else if( shape < 2.5 )
	{
		// fire: a flame which burns upwards, hot inside
		float n = Fbm( vec2( uv.x * 4.0 + seed * 23.0, uv.y * 3.0 - age * 5.0 - seed * 9.0 ));
		vec2 flame = vec2( p.x * ( 1.15 + max( p.y, 0.0 )), p.y * 0.85 );
		float heat = saturate( 1.0 - length( flame ) + ( n - 0.55 ) * 1.4 ) * ( 1.0 - smoothstep( 0.8, 1.0, length( p )));
		vec3 ramp = mix( vec3( 0.55, 0.04, 0.0 ), vec3( 1.0, 0.42, 0.04 ), smoothstep( 0.05, 0.4, heat ));
		ramp = mix( ramp, vec3( 1.0, 0.92, 0.6 ), smoothstep( 0.4, 0.85, heat ));
		color.rgb *= ramp;
		color.a *= smoothstep( 0.0, 0.3, heat );
	}
	else if( shape < 3.5 )
	{
		// flash: a glow with a white core
		float glow = saturate( 1.0 - length( p ));
		color.rgb = mix( color.rgb, vec3( 1.0 ), glow * glow ) * 1.5;
		color.a *= glow * glow;
	}
	else
	{
		// shock wave: a ring which shows the picture behind it, pushed outwards
		float radius = length( p );
		float ring = smoothstep( 0.5, 0.82, radius ) * ( 1.0 - smoothstep( 0.82, 1.0, radius ));
		vec2 outwards = vec2( dFdx( radius ), dFdy( radius ));
		outwards *= inversesqrt( max( dot( outwards, outwards ), 1e-12 ));
		float push = ring * var_Color.a * 26.0;
		color.rgb = texture2D( u_ScreenMap, ( gl_FragCoord.xy - outwards * push ) * u_ScreenSizeInv ).rgb * ( 1.0 + 0.25 * ring * var_Color.a );
		color.a = saturate( ring * 2.0 );
	}

	float dist = Distance( gl_FragCoord.z );

	if( soft > 0.0 )
	{
		float scene = Distance( texture2D( u_DepthMap, gl_FragCoord.xy * u_ScreenSizeInv ).r );
		color.a *= saturate(( scene - dist ) / soft ) * saturate(( dist - 4.0 ) / soft );
	}

	if( color.a <= 0.002 )
		discard;

	// the picture behind a shock wave already has its fog
	if( additive )
		color.rgb *= FogVisibility( u_FogParams, dist );
	else if( shape < 3.5 )
		color.rgb = CalculateFog( color.rgb, u_FogParams, dist );

	gl_FragColor = color;
}
