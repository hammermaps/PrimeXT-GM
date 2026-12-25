/*
model_shadow_vp.glsl - shadows of moving objects in the light of the map
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

uniform vec3	u_ViewOrigin;

varying vec3	var_Ray;

void main( void )
{
	var_Ray = gl_Vertex.xyz - u_ViewOrigin;
	gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
