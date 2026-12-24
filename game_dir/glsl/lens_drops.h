/*
lens_drops.h - drops of rain on the camera
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#ifndef LENS_DROPS_H
#define LENS_DROPS_H

uniform vec4	u_LensParams;	// strength, way that the drops ran down, seconds, aspect ratio

vec3 LensHash( vec2 p )
{
	vec3 v = fract( vec3( p.xyx ) * vec3( 0.1031, 0.1030, 0.0973 ));
	v += dot( v, v.yxz + 33.33 );
	return fract(( v.xxy + v.yzz ) * v.zyx );
}

// Drops that stay, dry up and come back at another place. Adds the direction
// from the middle of the drop and how much of the pixel is covered.
void RestingDrops( vec2 p, float scale, float number, inout vec3 drop )
{
	vec2 cells = p * scale + number * 3.7;
	vec2 cell = floor( cells );
	vec3 first = LensHash( cell + number * 19.0 );
	// a whole number of lives in the 64 seconds after which the time starts again
	float lives = floor( 10.0 + 14.0 * first.x );
	float life = u_LensParams.z * lives / 64.0 + first.y;
	float age = fract( life );
	vec3 random = LensHash( cell + first.z * 61.0 + mod( floor( life ), lives ) * 7.0 );

	float radius = ( 0.1 + 0.26 * random.z * random.z );
	radius *= smoothstep( 0.0, 0.03, age ) * ( 1.0 - smoothstep( 0.55, 1.0, age ));
	radius *= smoothstep( 0.0, 0.2, u_LensParams.x - first.z * 0.9 );
	if( radius <= 0.005 )
		return;

	vec2 delta = cells - cell - 0.5 - ( random.xy - 0.5 ) * 0.28;
	float angle = atan( delta.y, delta.x );
	radius *= 1.0 + 0.1 * sin( angle * 2.0 + random.x * 6.0 ) + 0.06 * sin( angle * 3.0 + random.y * 6.0 );
	delta /= radius;
	float mask = 1.0 - smoothstep( 0.3, 1.0, length( delta ));
	if( mask > drop.z )
		drop = vec3( delta, mask );
}

// drops that run down and leave a trail
void RunningDrops( vec2 p, inout vec3 drop )
{
	vec2 cells = p * vec2( 7.0, 1.6 );
	float column = floor( cells.x );
	vec3 random = LensHash( vec2( column, 71.0 ));
	cells.y += u_LensParams.y * ( 0.7 + random.x ) * 1.6 + random.y * 10.0;
	float row = floor( cells.y );
	random = LensHash( vec2( column, row ));
	float strength = smoothstep( 0.0, 0.2, u_LensParams.x - 0.25 - random.z * 0.9 );
	if( strength <= 0.0 )
		return;

	vec2 local = vec2( cells.x - column, cells.y - row );
	float middle = 0.5 + ( random.x - 0.5 ) * 0.4 + 0.06 * sin( p.y * 23.0 + random.y * 6.0 ) + 0.03 * sin( p.y * 51.0 );
	vec2 delta = vec2( local.x - middle, ( local.y - 0.2 ) * 7.0 / 1.6 ) / ( 0.13 * strength );
	delta.y *= delta.y > 0.0 ? 0.7 : 1.0;	// longer at the top
	float mask = 1.0 - smoothstep( 0.3, 1.0, length( delta ));
	if( mask > drop.z )
		drop = vec3( delta, mask );

	float above = local.y - 0.2;
	float across = ( local.x - middle ) / ( 0.06 * strength );
	float trail = smoothstep( 0.0, 0.05, above ) * ( 1.0 - smoothstep( 0.1, 0.7, above )) * ( 1.0 - smoothstep( 0.4, 1.0, abs( across ))) * 0.6;
	if( trail > drop.z )
		drop = vec3( across, 0.0, trail );
}

vec3 SceneThroughDrops( sampler2D sceneMap, vec2 texCoord )
{
	vec2 aspect = vec2( u_LensParams.w, 1.0 );
	vec2 p = texCoord * aspect;
	vec3 drop = vec3( 0.0 );
	RestingDrops( p, 5.0, 1.0, drop );
	RestingDrops( p, 10.0, 2.0, drop );
	RunningDrops( p, drop );

	// a drop is a strong lens, it shows its surroundings upside down
	float inside = min( length( drop.xy ), 1.0 );
	vec2 center = texCoord - drop.xy * drop.z * ( 0.05 + 0.09 * inside * inside ) / aspect;

	// the camera focuses on the distance, so the drops and the film of water are blurred
	float blur = mix( 0.003 * u_LensParams.x, 0.014, drop.z );
	float turn = 6.2831853 * fract( 52.9829189 * fract( dot( gl_FragCoord.xy, vec2( 0.06711056, 0.00583715 ))));
	vec3 color = texture( sceneMap, clamp( center, 0.001, 0.999 )).rgb;
	for( int i = 0; i < 8; i++ )
	{
		float angle = turn + float( i ) * 2.399963;
		vec2 offset = vec2( cos( angle ), sin( angle )) * sqrt(( float( i ) + 0.5 ) / 8.0 ) * blur / aspect;
		color += texture( sceneMap, clamp( center + offset, 0.001, 0.999 )).rgb;
	}
	color /= 9.0;

	// darker at the edge, brighter where the light of the sky comes in
	float edge = drop.z * smoothstep( 0.35, 1.0, inside );
	return color * ( 1.0 - 0.25 * edge + 0.2 * drop.z * smoothstep( 0.2, 0.9, -drop.y ) * ( 1.0 - edge ));
}

#endif // LENS_DROPS_H
