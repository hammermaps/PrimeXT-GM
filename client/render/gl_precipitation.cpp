/*
gl_precipitation.cpp - falling rain and snow, splashes, drops on the camera
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The buffer holds only random numbers. The vertex shader computes the positions from the
time: each layer is a box around the viewer that repeats, what leaves it on one side comes
in on the other. Nothing is simulated or uploaded, and the map of gl_weather_surface.cpp
hides everything that is below a roof.
*/
#include "gl_precipitation.h"
#include "gl_common.h"
#include "const.h"
#include "com_model.h"
#include "ref_params.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "gl_debug.h"
#include "gl_gpu_timer.h"
#include "gl_shader.h"
#include "gl_weather_surface.h"
#include "r_weather.h"
#include <cmath>
#include <random>
#include <vector>

namespace
{
	constexpr int NUM_LAYERS = 3;
	constexpr int NUM_SPLASHES = 3000;
	constexpr float PERIOD = 64.0f;		// all movements repeat after this time, same value in precipitation_vp.glsl
	constexpr float FULL_DRIPS = 1000.0f;		// drips per second for the full amount
	constexpr float FADE_TIME = 2.0f;
	constexpr float SPLASH_BOX = 900.0f;
	constexpr float LENS_WET_TIME = 3.0f, LENS_DRY_TIME = 6.0f;

	struct Layer
	{
		float	width, height;
		int	count;
		float	alpha;
	};

	// close ones are sharp, the far ones close the gaps
	const Layer g_rain_layers[NUM_LAYERS] = {{ 500.0f, 500.0f, 3000, 0.5f }, { 1400.0f, 900.0f, 7000, 0.45f }, { 3200.0f, 1400.0f, 8000, 0.35f }};
	const Layer g_snow_layers[NUM_LAYERS] = {{ 400.0f, 300.0f, 4000, 1.0f }, { 1100.0f, 700.0f, 12000, 0.95f }, { 2600.0f, 1200.0f, 12000, 0.9f }};

	struct precip_vert_t
	{
		float	seed[4];	// place in the box, number of the corner
		float	random[4];
	};

	struct PrecipState
	{
		rain_params_t	params = {};
		bool	snow = false;
		float	amount = 0.0f, target = 0.0f;
		float	height = 0.0f;
		double	last_time = 0.0;
		float	time = 0.0f;
		Vector2D	wind = Vector2D( 0.0f, 0.0f );
		double	offset[2] = {};		// way of the wind
		Vector	last_origin = g_vecZero, velocity = g_vecZero;
		bool	has_origin = false;
		float	lens = 0.0f, lens_params[4] = {};
	};

	cvar_t *r_weather_particles, *r_weather_lens;
	PrecipState g_precip;
	GLuint g_vao, g_vbo;
	word g_shaders[2][2][2];	// [snow][splash][sky]

	float Amount( const rain_params_t &params )
	{
		return sqrtf( bound( 0.0f, params.dripsPerSecond / FULL_DRIPS, 1.0f ));
	}

	int BufferSize( void )
	{
		int most = NUM_SPLASHES;
		for( int i = 0; i < NUM_LAYERS; ++i )
			most = Q_max( most, Q_max( g_rain_layers[i].count, g_snow_layers[i].count ));
		return most;
	}

	void CreateBuffer( void )
	{
		std::mt19937 generator( 1 );
		std::uniform_real_distribution<float> random( 0.0f, 1.0f );
		std::vector<precip_vert_t> verts;
		for( int i = 0; i < BufferSize(); ++i )
		{
			precip_vert_t vert;
			for( float &value : vert.seed ) value = random( generator );
			for( float &value : vert.random ) value = random( generator );
			for( int corner = 0; corner < 4; ++corner )
			{
				vert.seed[3] = float( corner );
				verts.push_back( vert );
			}
		}

		pglGenVertexArrays( 1, &g_vao );
		pglGenBuffersARB( 1, &g_vbo );
		pglBindVertexArray( g_vao );
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, g_vbo );
		pglBufferDataARB( GL_ARRAY_BUFFER_ARB, verts.size() * sizeof( precip_vert_t ), verts.data(), GL_STATIC_DRAW_ARB );
		pglVertexAttribPointerARB( ATTR_INDEX_POSITION, 4, GL_FLOAT, GL_FALSE, sizeof( precip_vert_t ), (void *)offsetof( precip_vert_t, seed ));
		pglEnableVertexAttribArrayARB( ATTR_INDEX_POSITION );
		pglVertexAttribPointerARB( ATTR_INDEX_NORMAL, 4, GL_FLOAT, GL_FALSE, sizeof( precip_vert_t ), (void *)offsetof( precip_vert_t, random ));
		pglEnableVertexAttribArrayARB( ATTR_INDEX_NORMAL );
		pglBindVertexArray( GL_FALSE );
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, 0 );
	}

	word FindShader( bool snow, bool splash, bool sky )
	{
		word &shader = g_shaders[snow][splash][sky];
		static int sequence = -1;
		if( sequence != tr.glsl_valid_sequence )
		{
			sequence = tr.glsl_valid_sequence;
			memset( g_shaders, 0, sizeof( g_shaders ));
		}
		if( !shader )
		{
			char options[MAX_OPTIONS_LENGTH] = "";
			if( snow ) GL_AddShaderDirective( options, "PRECIP_SNOW" );
			if( splash ) GL_AddShaderDirective( options, "PRECIP_SPLASH" );
			if( sky ) GL_AddShaderDirective( options, "WEATHER_SKY" );
			shader = GL_FindShader( "common/precipitation", "common/precipitation", "common/precipitation", options );
		}
		return shader;
	}

	void DrawLayer( const Layer &layer, int count )
	{
		const float *weather = R_WeatherSurfaceParams();
		const float pixel = 2.0f * tanf( DEG2RAD( RI->view.fov_y * 0.5f )) / Q_max( glState.height, 1 );
		const float speed = g_precip.snow ? 75.0f : DRIPSPEED;
		const float values[5][4] =
		{
			{ layer.width, layer.height, layer.alpha, pixel },
			{ float( fmod( g_precip.offset[0], layer.width )), float( fmod( g_precip.offset[1], layer.width )), g_precip.time, g_precip.height },
			{ g_precip.wind.x, g_precip.wind.y, speed, g_precip.amount },
			{ g_precip.velocity.x, g_precip.velocity.y, g_precip.velocity.z, 0.0f },
			{ Q_max( fabsf( g_precip.params.randX ), 12.0f ), Q_max( fabsf( g_precip.params.randY ), 12.0f ), 0.0f, 0.0f },
		};

		glsl_program_t *shader = RI->currentshader;
		for( int i = 0; i < shader->numUniforms; i++ )
		{
			uniform_t *u = &shader->uniforms[i];
			switch( u->type )
			{
			case UT_PRECIPPARAMS:
				u->SetValue( values, 5 );
				break;
			case UT_WEATHERMAP:
				u->SetValue( R_WeatherMap().ToInt( ));
				break;
			case UT_WEATHERSKY:
				u->SetValue( R_SkyCube().ToInt( ));
				break;
			case UT_WEATHERPARAMS:
				u->SetValue( weather[0], weather[1], weather[2], weather[3] );
				break;
			case UT_VIEWORIGIN:
				u->SetValue( GetVieworg().x, GetVieworg().y, GetVieworg().z );
				break;
			case UT_FOGPARAMS:
				u->SetValue( tr.fogColor[0], tr.fogColor[1], tr.fogColor[2], tr.fogDensity );
				break;
			case UT_FOGRANGE:
				u->SetValue( tr.fogStart, tr.fogHeight );
				break;
			default:
				ALERT( at_error, "%s: unhandled uniform %s\n", shader->name, u->name );
				break;
			}
		}
		pglDrawArrays( GL_QUADS, 0, count * 4 );
		r_stats.c_total_tris += count * 2;
		r_stats.num_flushes_total++;
	}

	void UpdateLens( float time, const Vector &forward )
	{
		// only what falls from above hits the glass
		const Vector &origin = tr.cached_vieworigin;
		const bool open = origin.z > R_WeatherHeightAt( origin.x, origin.y ) && origin.z < g_precip.height && tr.waterlevel < 3;
		const float up = bound( 0.0f, ( forward.z - 0.05f ) / 0.6f, 1.0f );
		const float target = open ? g_precip.amount * up * ( g_precip.snow ? 0.5f : 1.0f ) : 0.0f;

		if( target > g_precip.lens )
			g_precip.lens = Q_min( g_precip.lens + time / LENS_WET_TIME, target );
		else g_precip.lens = Q_max( g_precip.lens - time / LENS_DRY_TIME, target );

		const float down = sqrtf( Q_max( 1.0f - forward.z * forward.z, 0.0f )); // they stay where they are on a level glass
		g_precip.lens_params[0] = CVAR_TO_BOOL( r_weather_lens ) ? g_precip.lens : 0.0f;
		g_precip.lens_params[1] = fmodf( g_precip.lens_params[1] + time * 0.35f * down, 1024.0f );
		g_precip.lens_params[2] = g_precip.time;
		g_precip.lens_params[3] = float( glState.width ) / Q_max( glState.height, 1 );
	}
}

void R_InitPrecipitation( void )
{
	r_weather_particles = CVAR_REGISTER( "r_weather_particles", "1", FCVAR_ARCHIVE );
	r_weather_lens = CVAR_REGISTER( "r_weather_lens", "1", FCVAR_ARCHIVE );
}

void R_PrecipitationNewMap( void )
{
	g_precip = PrecipState();
}

void R_PrecipitationSetup( const rain_params_t &params )
{
	const bool first = g_precip.params.distFromPlayer == 0.0f;
	const bool snow = params.weatherMode == MODE_SNOW;
	g_precip.params = params;
	g_precip.target = Amount( params );
	if( first || snow != g_precip.snow )
		g_precip.amount = first ? g_precip.target : 0.0f;
	g_precip.snow = snow;
}

bool R_HasPrecipitation( void )
{
	return r_weather_particles->value > 0.0f && ( g_precip.amount > 0.0f || g_precip.target > 0.0f || g_precip.lens > 0.0f );
}

void R_PrecipitationFrame( float height )
{
	g_precip.height = height;
	const float time = g_precip.last_time > 0.0 ? bound( 0.0f, float( tr.time - g_precip.last_time ), 0.25f ) : 0.0f;
	g_precip.last_time = tr.time;
	if( time <= 0.0f )
		return;

	if( g_precip.target > g_precip.amount )
		g_precip.amount = Q_min( g_precip.amount + time / FADE_TIME, g_precip.target );
	else g_precip.amount = Q_max( g_precip.amount - time / FADE_TIME, g_precip.target );
	g_precip.time = fmodf( g_precip.time + time, PERIOD );

	// gusts, a sum of waves that never repeats noticeably
	const float t = float( fmod( tr.time, 10000.0 ));
	const float gust = 1.0f + 0.35f * sinf( t * 0.37f ) * sinf( t * 0.113f + 1.0f ) + 0.15f * sinf( t * 1.31f );
	g_precip.wind = Vector2D( g_precip.params.windX * gust, g_precip.params.windY * gust );
	g_precip.offset[0] += g_precip.wind.x * time;
	g_precip.offset[1] += g_precip.wind.y * time;

	const Vector way = tr.cached_vieworigin - g_precip.last_origin;
	const bool jumped = !g_precip.has_origin || way.Length() > 100.0f;
	const Vector velocity = jumped ? g_vecZero : way * ( 1.0f / time );
	g_precip.velocity += ( velocity - g_precip.velocity ) * Q_min( time * 10.0f, 1.0f );
	g_precip.last_origin = tr.cached_vieworigin;
	g_precip.has_origin = true;

	UpdateLens( time, GetVForward( ));
}

bool R_DrawPrecipitation( void )
{
	if( !R_WeatherMapReady() || r_weather_particles->value <= 0.0f )
		return false;
	if( !RP_NORMALPASS() || g_precip.amount <= 0.0f || tr.waterlevel >= 3 )
		return true;

	CGpuTimerScope gpuTimer( "weather" );
	if( !g_vao )
		CreateBuffer();

	const bool sky = R_SkyCube().Initialized();
	const float density = bound( 0.0f, r_weather_particles->value, 1.0f ) * g_precip.amount;

	GL_Blend( GL_TRUE );
	pglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	GL_DepthMask( GL_FALSE );
	GL_DepthTest( GL_TRUE );
	GL_AlphaTest( GL_FALSE );
	GL_Cull( GL_NONE );
	pglBindVertexArray( g_vao );

	const word shader = FindShader( g_precip.snow, false, sky );
	if( shader > 0 )
	{
		GL_BindShader( &glsl_programs[shader] );
		for( const Layer &layer : g_precip.snow ? g_snow_layers : g_rain_layers )
			DrawLayer( layer, int( layer.count * density ));
	}
	if( !g_precip.snow )
	{
		const word splash = FindShader( false, true, sky );
		if( splash > 0 )
		{
			GL_BindShader( &glsl_programs[splash] );
			DrawLayer( { SPLASH_BOX, SPLASH_BOX, NUM_SPLASHES, 0.6f }, int( NUM_SPLASHES * density ));
		}
	}

	pglBindVertexArray( GL_FALSE );
	GL_CleanupAllTextureUnits();
	GL_BindShader( NULL );
	GL_Cull( GL_FRONT );
	GL_Blend( GL_FALSE );
	GL_DepthMask( GL_TRUE );
	return true;
}

const float *R_LensDropParams( void )
{
	return g_precip.lens_params;
}
