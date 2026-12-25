/*
glowshell_fp.glsl - glowing shell around a model (kRenderFxGlowShell)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "const.h"
#include "mathlib.h"
#include "fog.h"

uniform vec4	u_RenderColor;
uniform float	u_RealTime;
uniform vec4	u_FogParams;

varying vec3	var_Position;
varying vec3	var_Normal;
varying vec3	var_ViewDir;

// veins of light that wander over the model
float Veins( vec3 p )
{
	p += 1.7 * sin( p.yzx * 0.37 + u_RealTime * vec3( 0.9, 1.3, 0.7 ));
	p += 0.9 * sin( p.zxy * 0.83 - u_RealTime * vec3( 1.1, 0.6, 1.5 ));
	float wave = abs( sin( p.x * 0.45 ) + sin( p.y * 0.5 ) + sin( p.z * 0.4 )) / 3.0;
	return pow( 1.0 - wave, 6.0 );
}

void main( void )
{
	float facing = abs( dot( normalize( var_Normal ), normalize( var_ViewDir )));
	float rim = pow( 1.0 - facing, 2.0 );
	float glow = 0.12 + 0.75 * rim + 0.45 * Veins( var_Position );

	gl_FragColor = vec4( u_RenderColor.rgb * glow, 1.0 );
	gl_FragColor.rgb *= FogVisibility( u_FogParams, gl_FragCoord.z / gl_FragCoord.w );
}
