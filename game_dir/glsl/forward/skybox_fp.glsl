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