/*
foliage_capture_fp.glsl - draws a model into the texture of its impostor
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

uniform sampler2D	u_ColorMap;

varying vec2	var_TexDiffuse;
varying vec3	var_Normal;

void main( void )
{
	vec4 color = texture( u_ColorMap, var_TexDiffuse );	// stays in the space of the texture
#if defined( FOLIAGE_MASKED )
	if( color.a < 0.5 )
		discard;
#endif
#if defined( FOLIAGE_NORMALS )
	color.rgb = normalize( var_Normal ) * 0.5 + 0.5;
#endif
	gl_FragColor = vec4( color.rgb, 1.0 );
}
