/*
pxwm_fp.glsl - PXWM static world fragment program
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

uniform sampler2D u_ColorMap;
uniform sampler2D u_LightMap;
uniform samplerCube u_EnvMap;
uniform vec4 u_LightOrigin;
uniform vec3 u_LightDiffuse;
uniform vec3 u_ViewOrigin;
uniform float u_RenderAlpha;
uniform float u_ReflectScale;
uniform vec4 u_RenderColor;

centroid varying vec2 var_TexDiffuse;
centroid varying vec2 var_TexLight;
varying vec3 var_WorldPos;
varying vec3 var_WorldNormal;

void main( void )
{
	vec4 albedo = texture2D( u_ColorMap, var_TexDiffuse );
	// GoldSrc masked textures use palette index 255 (stored as alpha 0 by
	// the PXWM WAD loader). Alpha-test them so grates/glass cutouts don't
	// render as solid colour-keyed quads.
	if( albedo.a < 0.5 )
		discard;
	vec3 lm = texture2D( u_LightMap, var_TexLight ).rgb;
	// Mirrors the software reference mix: a small ambient term keeps unlit
	// backfaces readable, while the baked LMAP page supplies the static light.
	vec3 lit = albedo.rgb * u_RenderColor.rgb * ( vec3( 0.35 ) + lm * 0.65 );

	vec3 N = normalize( var_WorldNormal );
	vec3 V = normalize( u_ViewOrigin - var_WorldPos );
	vec3 R = reflect( -V, N );
	vec3 env = textureCube( u_EnvMap, R ).rgb;
	lit = mix( lit, env, clamp( u_ReflectScale, 0.0, 1.0 ));

	// PrimeXT dynamic light (env_dynlight / engine dlight), one nearest
	// active point/spot light is forwarded per batch. u_LightOrigin.w is 1/radius.
	vec3 lightVec = u_LightOrigin.xyz - var_WorldPos;
	float lightDist = length( lightVec );
	if( lightDist > 1e-6 && u_LightOrigin.w > 0.0 )
	{
		float atten = clamp( 1.0 - lightDist * u_LightOrigin.w, 0.0, 1.0 );
		float ndotl = max( dot( N, lightVec / lightDist ), 0.0 );
		lit += albedo.rgb * u_RenderColor.rgb * u_LightDiffuse * atten * ndotl * 1.5;
	}

	gl_FragColor = vec4( lit, albedo.a * u_RenderAlpha );
}
