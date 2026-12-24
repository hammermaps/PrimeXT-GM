/*
light_group.h - several omni lights in a single pass
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef LIGHT_GROUP_H
#define LIGHT_GROUP_H

// include after lightmodel.h and shadow_omni.h, LIGHT_COUNT is 2 - 4
uniform vec3		u_LightDiffuse[LIGHT_COUNT];
uniform vec4		u_LightOrigin[LIGHT_COUNT];
uniform vec4		u_ShadowParams[LIGHT_COUNT];
uniform vec3		u_ViewOrigin;

#if defined( APPLY_SHADOW )
float LightGroupShadow( samplerCubeShadow shadowMap, const in int i, const in vec3 worldPos, float weight )
{
	if( weight > 0.0 )
		weight *= ShadowOmni( shadowMap, worldPos - u_LightOrigin[i].xyz, u_ShadowParams[i] );
	return weight;
}
#endif

// attenuation and shadow of each light, zero for unused components
vec4 LightGroupWeights( const in vec3 worldPos )
{
	vec4 weights = vec4( 0.0 );

	for( int i = 0; i < LIGHT_COUNT; i++ )
		weights[i] = LightAttenuation( u_LightOrigin[i].xyz - worldPos, u_LightOrigin[i].w );

#if defined( APPLY_SHADOW )
	weights.x = LightGroupShadow( u_ShadowMap0, 0, worldPos, weights.x );
	weights.y = LightGroupShadow( u_ShadowMap1, 1, worldPos, weights.y );
#if LIGHT_COUNT > 2
	weights.z = LightGroupShadow( u_ShadowMap2, 2, worldPos, weights.z );
#endif
#if LIGHT_COUNT > 3
	weights.w = LightGroupShadow( u_ShadowMap3, 3, worldPos, weights.w );
#endif
#endif
	return weights;
}

LightingData LightGroupLighting( const in vec4 weights, const in vec3 worldPos, vec3 N, vec3 V, vec3 albedo, MaterialData mat )
{
	LightingData sum = LightingData( vec3( 0.0 ), vec3( 0.0 ));
	float roughness = ComputeRoughness( N, mat );

	for( int i = 0; i < LIGHT_COUNT; i++ )
	{
		if( weights[i] <= 0.0 )
			continue;

		vec3 L = normalize( u_LightOrigin[i].xyz - worldPos );
		vec3 light = u_LightDiffuse[i] * DLIGHT_SCALE * weights[i];
		LightingData lighting = ComputeLighting( N, V, L, albedo, light, mat, roughness );
		sum.diffuse += lighting.diffuse;
		sum.specular += lighting.specular;
	}
	return sum;
}

#endif//LIGHT_GROUP_H
