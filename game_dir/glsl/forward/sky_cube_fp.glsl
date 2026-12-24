/*
sky_cube_fp.glsl - converts the sides of a sky into a cubemap
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#if defined( SKY_CUBE_EDGES )
#define EDGE_WIDTH	0.12	// part of the side that is changed, 1 reaches the middle
#define EDGE_TAPS	6		// the difference is averaged along the edge, single pixels must not leave streaks

uniform samplerCube	u_ColorMap;
uniform vec2		u_ScreenSizeInv;

varying vec3	var_TexCoord;	// direction, the longest component is -1 or 1

// half of the difference between both sides of an edge, fades out towards the middle
vec3 EdgeOffset( const in vec3 dir, const in vec3 across, const in vec3 along )
{
	float pos = dot( dir, across );
	float fade = 1.0 - ( 1.0 - abs( pos )) / EDGE_WIDTH;
	if( fade <= 0.0 )
		return vec3( 0.0 );

	float texel = u_ScreenSizeInv.x;	// half of a texel, a side is 2 units wide
	vec3 edge = dir - across * pos;
	vec3 inside = across * sign( pos ) * ( 1.0 - texel );
	vec3 outside = across * sign( pos ) * ( 1.0 + texel );
	vec3 sum = vec3( 0.0 );
	float weights = 0.0;

	for( int i = -EDGE_TAPS; i <= EDGE_TAPS; i++ )
	{
		float limit = 1.0 - texel;
		float place = clamp( dot( edge, along ) + float( i ) * 0.02, -limit, limit );
		vec3 point = edge + along * ( place - dot( edge, along ));
		vec3 diff = textureCube( u_ColorMap, point + outside ).rgb - textureCube( u_ColorMap, point + inside ).rgb;
		// a large difference is another object and not another brightness
		float weight = exp( -80.0 * dot( diff, diff )) + 0.0001;
		sum += diff * weight;
		weights += weight;
	}
	return sum * ( 0.5 / weights ) * fade * fade * ( 3.0 - 2.0 * fade );
}

void main( void )
{
	vec3 dir = var_TexCoord;
	vec3 color = textureCube( u_ColorMap, dir ).rgb;
	vec3 size = abs( dir );
	vec3 x = vec3( 1.0, 0.0, 0.0 ), y = vec3( 0.0, 1.0, 0.0 ), z = vec3( 0.0, 0.0, 1.0 );

	if( size.x > size.y && size.x > size.z )
		color += EdgeOffset( dir, y, z ) + EdgeOffset( dir, z, y );
	else if( size.y > size.z )
		color += EdgeOffset( dir, x, z ) + EdgeOffset( dir, z, x );
	else
		color += EdgeOffset( dir, x, y ) + EdgeOffset( dir, y, x );
	gl_FragColor = vec4( color, 1.0 );
}
#else
uniform sampler2D	u_ColorMap;

varying vec3	var_TexCoord;

void main( void )
{
	gl_FragColor = vec4( texture2D( u_ColorMap, var_TexCoord.xy ).rgb, 1.0 );
}
#endif
