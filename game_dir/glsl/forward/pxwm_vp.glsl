/*
pxwm_vp.glsl - PXWM static world vertex program
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

attribute vec3 attr_Position;
attribute vec3 attr_Normal;
attribute vec4 attr_TexCoord0; // diffuse uv.xy + lightmap uv.zw

uniform mat4 u_ModelMatrix;

centroid varying vec2 var_TexDiffuse;
centroid varying vec2 var_TexLight;
varying vec3 var_WorldPos;
varying vec3 var_WorldNormal;

void main( void )
{
	var_TexDiffuse = attr_TexCoord0.xy;
	var_TexLight = attr_TexCoord0.zw;
	vec4 worldPos = u_ModelMatrix * vec4( attr_Position, 1.0 );
	var_WorldPos = worldPos.xyz;
	var_WorldNormal = mat3( u_ModelMatrix ) * attr_Normal;
	gl_Position = gl_ModelViewProjectionMatrix * worldPos;
}
