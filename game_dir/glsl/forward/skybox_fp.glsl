/*
skybox_fp.glsl - draw sun & skycolor
Copyright (C) 2014 Uncle Mike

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
#include "texfetch.h"
#include "fog.h"

#if defined( SKYBOX_CUBEMAP )
uniform samplerCube		u_ColorMap;	// all sides, filtered across the edges
#else
uniform sampler2D		u_ColorMap;
#endif

uniform vec3		u_LightDir;
uniform vec3		u_LightDiffuse;
uniform vec3		u_ViewOrigin;
uniform vec4		u_FogParams;

// drifting clouds, see gl_sky_clouds.cpp
uniform sampler2D	u_CloudMap;
uniform vec4		u_CloudParams;	// coverage, darkness, overcast, 1 / size
uniform vec4		u_CloudOffset;	// near layer, far layer
uniform vec4		u_CloudColor;	// tint, start above the horizon
uniform vec4		u_CloudFlash;	// direction, strength

vec3 ApplyClouds( vec3 sky, vec3 dir )
{
	// the light of the sky far above, free of mountains on the horizon
#if defined( SKYBOX_CUBEMAP )
	vec3 above = ConvertSRGBToLinear( textureCube( u_ColorMap, vec3( dir.xy * 0.4, 1.0 )).rgb );
#else
	vec3 above = sky;
#endif
	float light = dot( above, vec3( 0.2126, 0.7152, 0.0722 )) * 1.2 + 0.05;
	float visible = smoothstep( u_CloudColor.w, u_CloudColor.w + 0.2, dir.z );

	// an overcast sky is grey, also down to the horizon
	float low = smoothstep( -0.05, 0.25, dir.z );
	sky = mix( sky, u_CloudColor.rgb * light, u_CloudParams.z * low );

	// project onto a flat dome, closer together towards the horizon
	vec2 dome = dir.xy / ( max( dir.z, 0.0 ) + 0.18 ) * u_CloudParams.w;
	float near = texture2D( u_CloudMap, dome * 0.22 + u_CloudOffset.xy ).r;
	float far = texture2D( u_CloudMap, dome * 0.53 + u_CloudOffset.zw ).r;
	float density = near + ( far - 0.5 ) * 0.45;
	float border = 1.0 - u_CloudParams.x * 1.25;
	float cloud = smoothstep( border, border + 0.45, density ) * visible * step( 0.001, u_CloudParams.x );
	float thick = smoothstep( border + 0.15, border + 0.9, density );

	vec3 color = u_CloudColor.rgb * light * mix( 1.35, 1.0 - 0.45 * u_CloudParams.y, thick );
	sky = mix( sky, color, cloud * 0.95 );

	// lightning lights up the clouds from behind
	float toward = max( dot( dir, u_CloudFlash.xyz ), 0.0 );
	sky += vec3( 0.55, 0.62, 0.85 ) * u_CloudFlash.w * ( 0.03 + pow( toward, 10.0 ) * 0.45 ) * ( 0.15 + cloud );
	return sky;
}

varying vec4		var_Vertex;
varying vec2		var_TexCoord;

void main()
{
#if defined( SKYBOX_CUBEMAP )
	vec3 sky_color = ConvertSRGBToLinear( textureCube( u_ColorMap, var_Vertex.xyz - u_ViewOrigin ).rgb );
#else
	vec3 sky_color = colormap2D( u_ColorMap, var_TexCoord ).rgb;
#endif
	vec3 eye = normalize( u_ViewOrigin - var_Vertex.xyz );
	vec3 sun = normalize( -u_LightDir );
		
	float day_factor = max( sun.z, 0.0 ) + 0.1;
	float dotv = max( -dot( eye, sun ), 0.0 );
	vec3 sun_color = vec3( u_LightDiffuse * 3.0);

	// Sun flare with a soft halo and glow so it fades in/out while rotating
	// instead of popping as a hard-edged disc. Keep the core small, widen the
	// falloff progressively and fade smoothly below the horizon.
	float sun_core = pow( dotv, 1536.0 );
	float sun_halo = pow( dotv, 96.0 ) * 0.35;
	float sun_glow = pow( dotv, 12.0 ) * 0.12;
	float sun_factor = clamp( sun_core + sun_halo + sun_glow, 0.0, 1.0 );
	sun_factor *= smoothstep( -0.5, 0.05, sun.z );
#ifdef SKYBOX_DAYTIME
	sky_color *= day_factor;
#endif
	if( u_CloudParams.x > 0.0 || u_CloudParams.z > 0.0 )
		sky_color = ApplyClouds( sky_color, -eye );

	vec3 diffuse = sky_color + sun_color * sun_factor;

	if( u_FogRange.y > 0.0 )
	{
		diffuse = CalculateSkyFog( diffuse, u_FogParams, -eye );
	}
	else if( bool( u_FogParams.w != 0.0 ))
	{
		float fogFactor = saturate( exp2(( -u_FogParams.w * 0.5 ) * ( gl_FragCoord.z / gl_FragCoord.w )));
		diffuse.rgb = mix( u_FogParams.xyz, diffuse.rgb, fogFactor );
	}

	gl_FragColor = vec4(diffuse, 1.0);
}