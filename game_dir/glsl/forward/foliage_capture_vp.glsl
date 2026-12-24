/*
foliage_capture_vp.glsl - draws a model into the texture of its impostor
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

attribute vec3	attr_Position;
attribute vec3	attr_Normal;
attribute vec2	attr_TexCoord0;

varying vec2	var_TexDiffuse;
varying vec3	var_Normal;

void main( void )
{
	gl_Position = gl_ModelViewProjectionMatrix * vec4( attr_Position, 1.0 );
	var_TexDiffuse = attr_TexCoord0;
	var_Normal = attr_Normal;
}
