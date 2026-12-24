/*
sky_cube_vp.glsl - converts the sides of a sky into a cubemap
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

varying vec3	var_TexCoord;

void main( void )
{
	gl_Position = gl_Vertex;
	var_TexCoord = gl_MultiTexCoord0.xyz;
}
