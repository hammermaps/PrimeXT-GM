/*
depth_foliage_fp.glsl - shadows of trees and bushes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "foliage.h"

void main( void )
{
#if defined( FOLIAGE_MASKED )
	FoliageAlphaTest( texture( u_ColorMap, var_TexDiffuse ).a );
#endif
	gl_FragColor = vec4( 1.0 );
}
