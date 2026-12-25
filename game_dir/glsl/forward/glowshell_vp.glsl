/*
glowshell_vp.glsl - glowing shell around a model (kRenderFxGlowShell)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "const.h"
#include "matrix.h"
#include "mathlib.h"
#include "skinning.h"
#include "tnbasis.h"

attribute vec3	attr_Position;

uniform vec4	u_RenderColor;	// a: distance from the model in units
uniform vec3	u_ViewOrigin;

varying vec3	var_Position;
varying vec3	var_Normal;
varying vec3	var_ViewDir;

void main( void )
{
	mat4 boneMatrix = ComputeSkinningMatrix();
	vec4 worldpos = boneMatrix * vec4( attr_Position, 1.0 );
	mat3 tbn = ComputeTBN( boneMatrix );

	var_Normal = normalize( tbn[2] );
	worldpos.xyz += var_Normal * u_RenderColor.a;

	gl_Position = gl_ModelViewProjectionMatrix * worldpos;
	gl_ClipVertex = gl_ModelViewMatrix * worldpos;

	var_Position = attr_Position;	// the pattern stays on the model
	var_ViewDir = u_ViewOrigin - worldpos.xyz;
}
