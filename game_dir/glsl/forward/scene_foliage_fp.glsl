/*
scene_foliage_fp.glsl - trees and bushes with the light of the map
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "const.h"
#include "mathlib.h"
#include "texfetch.h"
#include "fog.h"
#include "foliage.h"

uniform vec4	u_FogParams;

varying vec3	var_AmbientUp;
varying vec3	var_AmbientDown;
varying vec3	var_DiffuseLight;
varying vec3	var_LightDir;

void main( void )
{
	FoliageFade();
	vec4 albedo = colormap2D( u_ColorMap, var_TexDiffuse );
	FoliageAlphaTest( albedo.a );
#if defined( APPLY_WEATHER )
	albedo.rgb = FoliageWeather( albedo.rgb, FoliageNormal( ));
#endif

	vec3 light = vec3( 1.0 );
#if !defined( LIGHTING_FULLBRIGHT )
	vec3 N = FoliageNormal();
	light = mix( var_AmbientDown, var_AmbientUp, N.z * 0.5 + 0.5 );
	light += var_DiffuseLight * FoliageDiffuse( N, var_LightDir );
#endif

#if defined( LIGHTMAP_DEBUG )
	vec3 result = light;
#else
	vec3 result = albedo.rgb * light;
#endif
#if defined( APPLY_FOG_EXP )
	result = CalculateFog( result, u_FogParams, gl_FragCoord.z / gl_FragCoord.w );
#endif
	gl_FragColor = vec4( result, 1.0 );
}
