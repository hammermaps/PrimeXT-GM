/*
depth_foliage_vp.glsl - shadows of trees and bushes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "foliage.h"

varying vec2	var_TexDiffuse;

void main( void )
{
	gl_Position = gl_ModelViewProjectionMatrix * vec4( FoliagePosition( var_TexDiffuse ), 1.0 );
}
