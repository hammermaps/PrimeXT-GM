/*
precipitation_vp.glsl - falling rain and snow, splashes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "mathlib.h"
#include "fog.h"

#define PERIOD	64.0	// same value in gl_precipitation.cpp

attribute vec4	attr_Position;	// place in the box, number of the corner
attribute vec4	attr_Normal;	// random numbers

uniform vec4	u_PrecipParams[5];	// see DrawLayer in gl_precipitation.cpp
uniform vec4	u_PrecipLights[24];	// origin and 1 / radius, color, direction to the light and cosine of the cone
uniform sampler2D	u_WeatherMap;
uniform vec4	u_WeatherParams;
uniform vec3	u_ViewOrigin;
uniform vec4	u_FogParams;

#if defined( PRECIP_VOLUME )
// corner and 1 if it is round, size and speed, color and alpha, splash color and flake size
uniform vec4	u_PrecipVolume[4];
#endif

#if defined( WEATHER_SKY )
uniform samplerCube	u_WeatherSky;
#endif

varying vec2	var_TexCoord;
varying vec4	var_Color;
varying vec2	var_Random;	// or age and kind of a splash

vec3 AmbientColor( void )
{
#if defined( WEATHER_SKY )
	// a drop shows nearly the whole sky at once
	vec3 sky = vec3( 0.0 );
	for( int i = 0; i < 5; i++ )
	{
		float angle = float( i ) * 1.2566;
		sky += ConvertSRGBToLinear( textureLod( u_WeatherSky, vec3( cos( angle ), sin( angle ), 0.25 + float( i ) * 0.15 ), 0.0 ).rgb );
	}
	sky /= 5.0;
	return mix( vec3( GetLuminance( sky )), sky, 0.4 );
#else
	return vec3( 0.25 );
#endif
}

// lamps make the drops around them visible
vec3 LampColor( vec3 position )
{
	vec3 color = vec3( 0.0 );
	int count = int( u_PrecipParams[4].z );
	for( int i = 0; i < count; i++ )
	{
		vec4 origin = u_PrecipLights[i * 3];
		vec4 cone = u_PrecipLights[i * 3 + 2];
		vec3 toLight = origin.xyz - position;
		float dist = max( length( toLight ), 1.0 );
		vec3 dir = toLight / dist;
		// lights with a radius fade out there, the others with the square of the distance
		float strength = origin.w > 0.0 ? max( 1.0 - dist * origin.w, 0.0 ) : 1.0 / ( dist * dist );
		if( cone.w > -1.0 )
			strength *= smoothstep( cone.w, min( cone.w + 0.15, 1.0 ), dot( cone.xyz, dir ));
		// a drop bends most of the light only a little
		float forward = max( dot( dir, normalize( position - u_ViewOrigin )), 0.0 );
		color += min( u_PrecipLights[i * 3 + 1].rgb * strength, vec3( 4.0 )) * ( 1.0 + 1.5 * forward * forward * forward );
	}
	return color;
}

float LandingHeight( vec2 position )
{
	return textureLod( u_WeatherMap, position * u_WeatherParams.z, 0.0 ).r;
}

// brings a place into the box around the viewer
vec3 Wrap( vec3 position, vec3 size )
{
#if defined( PRECIP_VOLUME )
	return u_PrecipVolume[0].xyz + mod( position, size );
#endif
	return u_ViewOrigin + mod( position - u_ViewOrigin + size * 0.5, size ) - size * 0.5;
}

// the nearest speed that crosses the box a whole number of times in the period
float Fit( float speed, float size )
{
	return floor( speed * PERIOD / size + 0.5 ) * size / PERIOD;
}

// 0 outside of the volume, it has soft borders
float VolumeAlpha( vec3 position )
{
#if defined( PRECIP_VOLUME )
	vec2 place = abs(( position.xy - u_PrecipVolume[0].xy ) / u_PrecipVolume[1].xy * 2.0 - 1.0 );
	float border = u_PrecipVolume[0].w > 0.0 ? length( place ) : max( place.x, place.y );
	return u_PrecipVolume[2].a * ( 1.0 - smoothstep( 0.94, 1.0, border ));
#else
	return 1.0;
#endif
}

void main( void )
{
#if defined( PRECIP_VOLUME )
	vec3 size = u_PrecipVolume[1].xyz;
#else
	vec3 size = vec3( u_PrecipParams[0].xx, u_PrecipParams[0].y );
#endif
	float pixel = u_PrecipParams[0].w;
	float time = u_PrecipParams[1].z;
	float side = ( attr_Position.w == 1.0 || attr_Position.w == 2.0 ) ? 1.0 : -1.0;
	float end = attr_Position.w >= 2.0 ? 1.0 : -1.0;
	vec4 random = attr_Normal;
	float alpha = u_PrecipParams[0].z;
	vec3 position;

	var_TexCoord = vec2( side, end );
	gl_Position = vec4( 2.0, 2.0, 2.0, 1.0 ); // nothing is drawn
	var_Color = vec4( 0.0 );
	var_Random = random.zw;

#if defined( PRECIP_SPLASH )
	float turns = floor( 110.0 + 60.0 * random.x );
	float age = time * turns / PERIOD + random.y;
	float number = floor( age );
	age -= number;
	number = mod( number, turns );
	vec2 place = fract( attr_Position.xy + vec2( 0.7548777, 0.5698403 ) * number );
	position = Wrap( vec3( place * size.xy, 0.0 ), size );
#if defined( PRECIP_VOLUME )
	float ground = u_PrecipVolume[0].z;
#else
	float ground = LandingHeight( position.xy );

	// the height belongs to a whole cell, so only level places are right
	float cell = u_WeatherParams.w;
	vec4 around = vec4( LandingHeight( position.xy + vec2( cell, 0.0 )), LandingHeight( position.xy - vec2( cell, 0.0 )),
		LandingHeight( position.xy + vec2( 0.0, cell )), LandingHeight( position.xy - vec2( 0.0, cell )));
	vec4 difference = abs( around - ground );
	if( max( max( difference.x, difference.y ), max( difference.z, difference.w )) > 1.0 || ground > u_PrecipParams[1].w )
		return;
#endif

	position.z = ground;
	vec3 toViewer = u_ViewOrigin - position;
	float dist = length( toViewer );
#if defined( PRECIP_VOLUME )
	alpha *= VolumeAlpha( position );
#else
	alpha *= 1.0 - smoothstep( 0.25, 0.5, dist / size.x );
#endif
	if( alpha <= 0.0 )
		return;

	float strength = 0.6 + 0.8 * random.z;
	if( random.w < 0.5 )
	{
		// ring on the ground
		float radius = ( 0.4 + 3.2 * age ) * strength;
		position += vec3( side * radius, end * radius, 0.4 );
		alpha *= 0.4 * ( 1.0 - age );
		var_Random = vec2( age, 0.0 );
	}
	else
	{
		// small drops that jump up
		vec3 right = normalize( vec3( -toViewer.y, toViewer.x, 0.0001 ));
		position += right * side * 3.5 * strength + vec3( 0.0, 0.0, ( end * 0.5 + 0.5 ) * 5.0 * strength );
		alpha *= smoothstep( 1.0, 0.7, age );
		var_Random = vec2( age, 1.0 + random.x * 8.0 );
	}
#else
	vec3 drift = vec3(( random.yz * 2.0 - 1.0 ) * u_PrecipParams[4].xy, 0.0 );
	drift.xy = vec2( Fit( drift.x, size.x ), Fit( drift.y, size.y ));
	float fall = u_PrecipParams[2].z * ( 0.75 + 0.5 * random.x );
#if defined( PRECIP_VOLUME )
	fall *= u_PrecipVolume[1].w;
#endif
	float speed = Fit( fall, size.z );
	vec3 velocity = vec3( u_PrecipParams[2].xy + drift.xy, -speed );

#if defined( PRECIP_VOLUME )
	velocity.xy = drift.xy;	// no wind, most of them would leave the volume
	position = attr_Position.xyz * size + vec3( drift.xy * time, -speed * time );
#else
	position = attr_Position.xyz * size + vec3( u_PrecipParams[1].xy + drift.xy * time, -speed * time );
#endif
#if defined( PRECIP_SNOW )
	// flakes sail from side to side
	vec2 swing = floor( vec2( 6.0 ) + 14.0 * random.zw ) * 6.2831853 / PERIOD;
	vec2 phase = swing * time + random.wx * 6.2831853;
	position.xy += sin( phase ) * 14.0;
	velocity.xy += cos( phase ) * swing * 14.0;
#endif
	position = Wrap( position, size );
#if !defined( PRECIP_VOLUME )
	if( position.z > u_PrecipParams[1].w || position.z < LandingHeight( position.xy ))
		return;
#endif

	vec3 toDrop = position - u_ViewOrigin;
	float dist = length( toDrop );
#if defined( PRECIP_VOLUME )
	alpha *= VolumeAlpha( position );
	if( alpha <= 0.0 )
		return;
#else
	vec2 border = abs( toDrop.xy ) / size.xy;
	alpha *= 1.0 - smoothstep( 0.3, 0.5, max( max( border.x, border.y ), abs( toDrop.z ) / size.z ));
#endif

	// the eye sees the way of a drop during a short time
	vec3 relative = velocity - u_PrecipParams[3].xyz;
#if defined( PRECIP_SNOW )
	float width = 0.25 + 0.55 * random.x * random.x;
#if defined( PRECIP_VOLUME )
	width *= u_PrecipVolume[3].w;
#endif
	vec3 along = relative * 0.004;
	alpha *= smoothstep( 8.0, 40.0, dist );
#else
	float width = 0.08 + 0.14 * random.x;
	vec3 along = relative * 0.011;
	alpha *= smoothstep( 15.0, 60.0, dist );
#endif
	// what is thinner than a pixel gets fainter instead
	float shown = max( width, dist * pixel * 0.7 );
	alpha *= max( width / shown, 0.12 );

	vec3 viewDir = toDrop / max( dist, 0.001 );
	along -= viewDir * dot( along, viewDir );	// only what is seen from the side
	float len = length( along );
	vec3 direction = len > 0.0001 ? along / len : normalize( cross( viewDir, vec3( 0.31, 0.95, 0.05 )));
	vec3 right = cross( direction, viewDir );
	position += direction * end * ( len + shown ) + right * side * shown;

	// showers move through the picture
	float shower = sin( position.x * 0.006 + time * 0.3927 ) * sin( position.y * 0.0047 + time * 0.2945 );
	alpha *= 0.8 + 0.3 * shower;
#endif

	alpha *= FogVisibility( u_FogParams, length( position - u_ViewOrigin ));
#if defined( PRECIP_SNOW )
	vec3 light = AmbientColor() + LampColor( position );
	var_Color = vec4( mix( vec3( GetLuminance( light )), light, 0.4 ) * 1.4, alpha );
#else
	var_Color = vec4( AmbientColor() * 1.15 + LampColor( position ), alpha );
#endif
#if defined( PRECIP_VOLUME )
#if defined( PRECIP_SPLASH )
	var_Color.rgb *= u_PrecipVolume[3].rgb;
#else
	var_Color.rgb *= u_PrecipVolume[2].rgb;
#endif
#endif
	gl_Position = gl_ModelViewProjectionMatrix * vec4( position, 1.0 );
}
