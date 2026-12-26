/*
generic_vp.glsl - generic vertex program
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

varying vec4	var_Vertex;
varying vec3 	var_Normal;
varying vec2	var_TexCoord;

#if defined( NIGHT_VISION )
uniform sampler2D	u_ScreenMap;
varying float		var_NightGain;

// Bright surroundings turn the amplifier of the night vision down. The same for
// the whole picture, so the corners of the quad are enough.
float NightGain( void )
{
	float sum = 0.0;
	for( int x = 0; x < 3; x++ )
	{
		for( int y = 0; y < 3; y++ )
		{
			vec2 point = vec2( 0.3, 0.3 ) + vec2( x, y ) * 0.2;
			float light = dot( textureLod( u_ScreenMap, point, 0.0 ).rgb, vec3( 0.2126, 0.7152, 0.0722 ));
			sum += light * (( x == 1 && y == 1 ) ? 4.0 : 1.0 );
		}
	}
	return max( 7.0 / ( 1.0 + 9.0 * max( sum / 12.0 - 0.06, 0.0 )), 2.5 );
}
#endif

void main( void )
{
#if defined( NIGHT_VISION )
	var_NightGain = NightGain();
#endif
	var_Vertex = gl_Vertex;

	var_Normal = gl_Normal;

	var_TexCoord = gl_MultiTexCoord0.xy;

	gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}