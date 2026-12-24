/*
light_foliage_fp.glsl - dynamic light on trees and bushes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "const.h"
#include "mathlib.h"
#include "texfetch.h"
#include "lightmodel.h"
#include "foliage.h"

#if defined( APPLY_SHADOW )
#if defined( LIGHT_SPOT )
#include "shadow_spot.h"
#elif defined( LIGHT_OMNI )
#include "shadow_omni.h"
#elif defined( LIGHT_PROJ )
#include "shadow_proj.h"
#endif
#endif

#include "fog.h"
uniform vec4	u_FogParams;
uniform sampler2D	u_ProjectMap;
uniform vec4	u_LightDir;
uniform vec3	u_LightDiffuse;
uniform vec4	u_LightOrigin;
uniform vec4	u_ShadowParams;

varying vec3	var_LightVec;

#if defined( LIGHT_SPOT )
varying vec4	var_ProjCoord;
#endif

#if defined( LIGHT_SPOT ) || defined( LIGHT_PROJ )
varying vec4	var_ShadowCoord;
#endif

void main( void )
{
	FoliageFade();
	vec3 light = u_LightDiffuse * DLIGHT_SCALE;

#if defined( LIGHT_PROJ )
	vec3 L = normalize( u_LightDir.xyz );
#else
	vec3 L = normalize( var_LightVec );
	light *= LightAttenuation( var_LightVec, u_LightOrigin.w );
#endif

#if defined( LIGHT_SPOT )
	float fov = u_LightDir.w * FOV_MULT * ( M_PI / 180.0 );
	if( dot( normalize( u_LightDir.xyz ), L ) < cos( fov + fov ))
		discard;
#endif

	vec4 albedo = colormap2D( u_ColorMap, var_TexDiffuse );
	FoliageAlphaTest( albedo.a );
#if defined( APPLY_WEATHER )
	albedo.rgb = FoliageWeather( albedo.rgb, FoliageNormal( ));
#endif
	light *= FoliageDiffuse( FoliageNormal(), L );
	if( dot( light, light ) <= 0.0 )
		discard;

#if defined( LIGHT_SPOT )
	light *= textureProj( u_ProjectMap, var_ProjCoord ).rgb;
#endif

#if defined( APPLY_SHADOW )
#if defined( LIGHT_SPOT )
	light *= ShadowSpot( var_ShadowCoord, u_ShadowParams.xy );
#elif defined( LIGHT_OMNI )
	light *= ShadowOmni( u_ShadowMap, -var_LightVec, u_ShadowParams );
#elif defined( LIGHT_PROJ )
	light *= ShadowProj( var_ShadowCoord.xyz );
#endif
#endif

#if defined( LIGHTMAP_DEBUG )
	gl_FragColor = vec4( light, 1.0 );
#else
	gl_FragColor = vec4( albedo.rgb * light, 1.0 );
#endif

#if defined( APPLY_FOG_EXP )
	gl_FragColor.rgb *= FogVisibility( u_FogParams, gl_FragCoord.z / gl_FragCoord.w );
#endif
}
