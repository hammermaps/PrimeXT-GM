/*
precipitation_fp.glsl - falling rain and snow, splashes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

varying vec2	var_TexCoord;
varying vec4	var_Color;
varying vec2	var_Random;

void main( void )
{
	float shape;
#if defined( PRECIP_SPLASH )
	if( var_Random.y < 0.5 )
	{
		float radius = length( var_TexCoord );
		shape = smoothstep( 0.55, 0.8, radius ) * ( 1.0 - smoothstep( 0.8, 1.0, radius ));
	}
	else
	{
		// four drops on their way up and down
		vec2 point = vec2( var_TexCoord.x, var_TexCoord.y * 0.5 + 0.5 );
		shape = 0.0;
		for( int i = 0; i < 4; i++ )
		{
			float seed = fract( var_Random.y * 7.31 + float( i ) * 0.618 );
			float side = fract( seed * 17.3 ) * 2.0 - 1.0;
			vec2 drop = vec2( side * var_Random.x * 0.9,
				4.0 * var_Random.x * ( 1.0 - var_Random.x ) * ( 0.15 + 0.75 * seed * seed ));
			shape += 1.0 - smoothstep( 0.02, 0.09, length( point - drop ));
		}
		shape = min( shape, 1.0 );
	}
#elif defined( PRECIP_SNOW )
	// no two flakes have the same outline
	float angle = atan( var_TexCoord.y, var_TexCoord.x );
	float outline = 0.92 + 0.05 * sin( angle * 3.0 + var_Random.x * 20.0 ) + 0.03 * sin( angle * 5.0 + var_Random.y * 20.0 );
	shape = 1.0 - smoothstep( 0.1, 1.0, length( var_TexCoord ) / outline );
#else
	shape = ( 1.0 - var_TexCoord.x * var_TexCoord.x ) * ( 1.0 - var_TexCoord.y * var_TexCoord.y );
#endif
	float alpha = var_Color.a * shape;
	if( alpha <= 0.002 )
		discard;
	gl_FragColor = vec4( var_Color.rgb, alpha );
}
