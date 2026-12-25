/*
gl_sky_clouds.cpp - drifting clouds in front of the sky picture
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The idea comes from the sky rooms of Spirit of Half-Life, where a scrolling
brush passes by. Here the clouds are part of the sky shader, need no room in the
map and follow the weather.
*/

#include "hud.h"
#include "utils.h"
#include "gl_local.h"
#include "gl_sky_clouds.h"
#include "gl_weather_surface.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

namespace
{
	constexpr int NOISE_SIZE = 512;
	constexpr float START_TIME = 2.0f;	// no fading while the map comes up
	constexpr float WEATHER_FADE = 12.0f;	// seconds for the clouds of rain and snow

	cvar_t *r_sky_clouds, *r_sky_clouds_coverage;

	struct Look
	{
		float coverage = 0.0f, darkness = 0.5f, overcast = 0.0f, brightness = 1.0f;
		float speed = 1.0f, yaw = 0.0f, scale = 1.0f, horizon = 3.0f, lightning = 0.0f;
		Vector tint = Vector( 1.0f, 1.0f, 1.0f );
	};

	struct Clouds
	{
		sky_clouds_t map = {};		// of env_clouds, active = false: the weather decides
		Look now;
		sky_clouds_state_t state = {};
		double last_time = 0.0, start_time = 0.0;
		bool started = false;
		double next_flash = 0.0, flash_time = -10.0;
		std::string texture_name;
		TextureHandle custom;
	} g_clouds;

	TextureHandle g_noise;

	float Hash( int x, int y, int seed )
	{
		unsigned h = x * 374761393u + y * 668265263u + seed * 2246822519u;
		h = ( h ^ ( h >> 13 )) * 1274126177u;
		return (( h ^ ( h >> 16 )) & 0xffffff ) / float( 0xffffff );
	}

	float Value( float x, float y, int period, int seed )
	{
		const int ix = int( x ), iy = int( y );
		float fx = x - ix, fy = y - iy;
		fx = fx * fx * ( 3.0f - 2.0f * fx );
		fy = fy * fy * ( 3.0f - 2.0f * fy );
		const int x0 = ix % period, x1 = ( ix + 1 ) % period, y0 = iy % period, y1 = ( iy + 1 ) % period;
		const float a = Hash( x0, y0, seed ) + ( Hash( x1, y0, seed ) - Hash( x0, y0, seed )) * fx;
		const float b = Hash( x0, y1, seed ) + ( Hash( x1, y1, seed ) - Hash( x0, y1, seed )) * fx;
		return a + ( b - a ) * fy;
	}

	// Noise that repeats without a seam. The values are spread evenly, so that a
	// coverage of 0.5 really hides half of the sky.
	void CreateNoise( void )
	{
		std::vector<float> values( NOISE_SIZE * NOISE_SIZE );
		for( int y = 0; y < NOISE_SIZE; y++ )
		{
			for( int x = 0; x < NOISE_SIZE; x++ )
			{
				float sum = 0.0f, weight = 0.5f;
				for( int octave = 0, period = 4; octave < 7; octave++, period *= 2, weight *= 0.55f )
					sum += weight * Value( x * period / float( NOISE_SIZE ), y * period / float( NOISE_SIZE ), period, octave );
				values[y * NOISE_SIZE + x] = sum;
			}
		}

		std::vector<int> order( values.size( ));
		std::iota( order.begin(), order.end(), 0 );
		std::sort( order.begin(), order.end(), [&]( int a, int b ) { return values[a] < values[b]; } );

		std::vector<byte> pixels( values.size() * 4, 255 );
		for( size_t rank = 0; rank < order.size(); rank++ )
		{
			const byte v = byte( rank * 256 / order.size( ));
			byte *p = &pixels[order[rank] * 4];
			p[0] = p[1] = p[2] = v;
		}
		g_noise = CREATE_TEXTURE( "*skyclouds", NOISE_SIZE, NOISE_SIZE, pixels.data(), 0 );
	}

	Look WeatherLook( void )
	{
		float amount = 0.0f;
		bool snow = false;
		R_WeatherSky( amount, snow );

		Look look;
		if( amount <= 0.0f )
			return look;
		const float appears = Q_min( amount * 4.0f, 1.0f );
		if( snow )
		{
			look.coverage = ( 0.6f + 0.4f * amount ) * appears;
			look.darkness = 0.25f;
			look.overcast = 0.8f * amount;
			look.brightness = 1.25f;
			look.tint = Vector( 0.9f, 0.93f, 1.0f );
			look.speed = 0.4f;
		}
		else
		{
			look.coverage = ( 0.55f + 0.45f * amount ) * appears;
			look.darkness = 0.5f + 0.4f * amount;
			look.overcast = 0.85f * amount;
			look.brightness = 0.85f;
			look.tint = Vector( 0.6f, 0.64f, 0.72f );
			look.speed = 1.0f + 1.5f * amount;
		}
		return look;
	}

	Look MapLook( const sky_clouds_t &map )
	{
		Look look;
		look.coverage = map.coverage;
		look.darkness = map.darkness;
		look.overcast = map.overcast;
		look.brightness = map.brightness;
		look.speed = map.speed;
		look.yaw = map.yaw;
		look.scale = map.scale;
		look.horizon = map.horizon;
		look.lightning = map.lightning;
		look.tint = map.tint;
		return look;
	}

	float Approach( float value, float target, float step )
	{
		return value < target ? Q_min( value + step, target ) : Q_max( value - step, target );
	}
}

void R_InitSkyClouds( void )
{
	r_sky_clouds = CVAR_REGISTER( "r_sky_clouds", "1", FCVAR_ARCHIVE );
	r_sky_clouds_coverage = CVAR_REGISTER( "r_sky_clouds_coverage", "-1", 0 );
}

void R_SkyCloudsNewMap( void )
{
	g_clouds = Clouds();
}

void R_SetSkyClouds( const sky_clouds_t &params )
{
	g_clouds.map = params;
	if( params.texture[0] && g_clouds.texture_name != params.texture )
	{
		g_clouds.texture_name = params.texture;
		g_clouds.custom = LOAD_TEXTURE( params.texture, NULL, 0, 0 );
		if( !g_clouds.custom.Initialized( ))
			ALERT( at_warning, "env_clouds: can't load the texture %s\n", params.texture );
	}
	else if( !params.texture[0] )
	{
		g_clouds.texture_name.clear();
		g_clouds.custom = TextureHandle::Null();
	}
}

void R_SkyCloudsFrame( void )
{
	sky_clouds_state_t &state = g_clouds.state;
	if( !g_clouds.started )
	{
		g_clouds.started = true;
		g_clouds.start_time = g_clouds.last_time = tr.time;
	}
	const float time = bound( 0.0f, float( tr.time - g_clouds.last_time ), 1.0f );
	g_clouds.last_time = tr.time;

	const bool enabled = CVAR_TO_BOOL( r_sky_clouds );
	const bool from_map = g_clouds.map.active;
	const Look target = from_map ? MapLook( g_clouds.map ) : WeatherLook();
	const float fade = from_map ? g_clouds.map.fadeTime : WEATHER_FADE;
	const bool snap = tr.time - g_clouds.start_time < START_TIME || fade <= 0.0f;
	const float step = snap ? 1000.0f : time / fade;

	Look &now = g_clouds.now;
	const bool was_clear = now.coverage <= 0.0f;
	// without clouds there is nothing to fade from but the coverage
	if( was_clear || snap )
	{
		const float coverage = now.coverage;
		now = target;
		now.coverage = coverage;
	}
	now.coverage = Approach( now.coverage, target.coverage, step );
	now.overcast = Approach( now.overcast, target.overcast, step );
	if( target.coverage > 0.0f )
	{
		now.darkness = Approach( now.darkness, target.darkness, step );
		now.brightness = Approach( now.brightness, target.brightness, step * 2.0f );
		now.speed = Approach( now.speed, target.speed, step * 4.0f );
		for( int i = 0; i < 3; i++ )
			now.tint[i] = Approach( now.tint[i], target.tint[i], step );
		now.yaw = target.yaw;
		now.scale = target.scale;
		now.horizon = target.horizon;
	}
	now.lightning = target.lightning;

	const float coverage = r_sky_clouds_coverage->value >= 0.0f ? Q_min( r_sky_clouds_coverage->value, 1.0f ) : now.coverage;
	state.coverage = enabled ? coverage : 0.0f;
	state.darkness = now.darkness;
	state.overcast = enabled ? now.overcast : 0.0f;
	state.brightness = now.brightness;
	state.tint = now.tint;
	state.scale = 1.0f / Q_max( now.scale, 0.05f );
	state.horizon = sinf( DEG2RAD( bound( 0.0f, now.horizon, 60.0f )));

	// the near layer is faster and drifts a little to the side
	for( int layer = 0; layer < 2; layer++ )
	{
		const float angle = DEG2RAD( now.yaw + ( layer ? 12.0f : 0.0f ));
		const float distance = time * now.speed * ( layer ? 0.004f : 0.01f );
		state.offset[layer * 2 + 0] = fmodf( state.offset[layer * 2 + 0] - cosf( angle ) * distance, 1.0f );
		state.offset[layer * 2 + 1] = fmodf( state.offset[layer * 2 + 1] - sinf( angle ) * distance, 1.0f );
	}

	state.flash = 0.0f;
	if( !enabled || now.lightning <= 0.0f || state.coverage <= 0.0f )
		return;
	if( tr.time >= g_clouds.next_flash )
	{
		if( g_clouds.next_flash > 0.0 )
		{
			g_clouds.flash_time = tr.time;
			const float angle = RANDOM_FLOAT( 0.0f, float( M_PI ) * 2.0f );
			state.flashDir = Vector( cosf( angle ), sinf( angle ), RANDOM_FLOAT( 0.2f, 0.7f )).Normalize();
		}
		g_clouds.next_flash = tr.time + 60.0f / now.lightning * RANDOM_FLOAT( 0.4f, 1.6f );
	}
	// two strokes, the second one weaker
	const float age = float( tr.time - g_clouds.flash_time );
	if( age >= 0.0f && age < 0.6f )
		state.flash = age < 0.18f ? 1.0f - age / 0.18f : 0.6f * Q_max( 0.0f, 1.0f - fabsf( age - 0.3f ) / 0.12f );
}

const sky_clouds_state_t &R_SkyCloudsState( void )
{
	return g_clouds.state;
}

TextureHandle R_SkyCloudsTexture( void )
{
	if( g_clouds.custom.Initialized( ))
		return g_clouds.custom;
	if( !g_noise.Initialized( ))
		CreateNoise();
	return g_noise;
}

float R_SkyCloudsSunFactor( void )
{
	const float hidden = Q_max( g_clouds.state.overcast, g_clouds.state.coverage * g_clouds.state.coverage );
	return 1.0f - bound( 0.0f, hidden, 1.0f );
}
