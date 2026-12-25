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
#include "gl_world.h"
#include "gl_weather_surface.h"
#include "r_weather.h"
#include "fx_flags.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <random>
#include <vector>

namespace
{
	constexpr int NUM_LAYERS = 3;
	constexpr int NUM_SPLASHES = 3000;
	constexpr float PERIOD = 64.0f;		// all movements repeat after this time, same value in precipitation_vp.glsl
	constexpr float SNOW_SPEED = 75.0f;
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

	constexpr int MAX_LAMPS = 8;			// same value in precipitation_vp.glsl
	constexpr float LAMP_RANGE = 1600.0f;
	constexpr float LAMP_CLUSTER = 128.0f;	// light textures consist of many small lights
	constexpr float LAMP_SCALE = 0.5f * 264.0f / 128.0f;	// output scale of the light compiler, normal light style
	constexpr int LAMP_CHECKS = 4;		// in each frame

	struct Lamp
	{
		Vector	origin = g_vecZero, color = g_vecZero, direction = g_vecZero;
		float	inv_radius = 0.0f, cone = -2.0f;
		int	style = 0;
		int	count = 0;
		signed char	outside = -1;	// not known yet
	};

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
	std::vector<Lamp> g_lamps;	// of the map
	bool g_has_lamps;
	float g_lamp_values[MAX_LAMPS * 3][4];
	int g_num_lamps;
	word g_shaders[2][2][2][2];	// [snow][splash][sky][volume]

	constexpr float VOLUME_MOVE_TIME = 0.12f;	// a little more than the time between two messages
	constexpr float VOLUME_FADE_TIME = 1.0f;
	constexpr float VOLUME_DROPS = 3.0f;		// the drops are smaller than the sprites of the original

	struct Volume
	{
		precip_volume_t	params = {};
		Vector	from = g_vecZero;		// center before the last movement
		double	moved = 0.0, begin = 0.0, end = 0.0;	// end is set as soon as it is turned off
	};
	std::map<int, Volume> g_volumes;
	float g_volume_values[4][4];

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

	word FindShader( bool snow, bool splash, bool sky, bool volume = false )
	{
		word &shader = g_shaders[snow][splash][sky][volume];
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
			if( volume ) GL_AddShaderDirective( options, "PRECIP_VOLUME" );
			shader = GL_FindShader( "common/precipitation", "common/precipitation", "common/precipitation", options );
		}
		return shader;
	}

	// Lights of the map that are close together become one
	void CollectLamps( void )
	{
		g_has_lamps = true;
		std::map<std::tuple<int, int, int, int, int>, Lamp> clusters;
		for( int i = 0; i < world->numworldlights; ++i )
		{
			const mworldlight_t &light = world->worldlights[i];
			if( light.emittype == emit_ignored || light.emittype == emit_skylight )
				continue;

			const bool has_radius = light.falloff == falloff_quake && light.emittype != emit_surface;
			float scale = LAMP_SCALE;
			if( !has_radius )
			{
				const float fade = Q_max( light.fade, 0.01f );
				if( light.falloff == falloff_inverse )
					scale *= 128.0f * 200.0f / fade;	// right at a distance of 200 units
				else if( light.falloff == falloff_inverse2 || light.falloff == falloff_inverse2a )
					scale *= 128.0f * 128.0f / ( fade * fade );
				else scale /= fade * fade;
			}
			const int side = light.emittype == emit_point ? 0 : 1 + int( floorf( light.normal.x + 0.5f )) + 3 * int( floorf( light.normal.y + 0.5f )) + 9 * int( floorf( light.normal.z + 0.5f )) + 13;
			Lamp &lamp = clusters[std::make_tuple( int( floorf( light.origin.x / LAMP_CLUSTER )), int( floorf( light.origin.y / LAMP_CLUSTER )),
				int( floorf( light.origin.z / LAMP_CLUSTER )), light.style, side + ( has_radius ? 64 : 0 ))];
			lamp.origin += light.origin + light.normal * 3.0f;
			lamp.color += light.intensity * scale;
			lamp.direction -= light.normal;
			lamp.style = light.style;
			if( light.emittype == emit_surface )
				lamp.cone = 0.0f;
			else if( light.emittype == emit_spotlight )
				lamp.cone = light.stopdot2;
			if( has_radius )
				lamp.inv_radius = Q_max( light.fade, 0.01f ) / Q_max( light.radius, 1.0f );
			lamp.count++;
		}
		for( auto &it : clusters )
		{
			Lamp &lamp = it.second;
			lamp.origin = lamp.origin * ( 1.0f / lamp.count );
			lamp.direction = lamp.direction.Normalize();
			g_lamps.push_back( lamp );
		}
	}

	// the brightest lamps around the viewer
	void SelectLamps( void )
	{
		struct Choice { float score; Lamp lamp; };
		static std::vector<Choice> choices;
		choices.clear();
		const Vector &viewer = tr.cached_vieworigin;

		auto add = [&]( const Lamp &lamp )
		{
			// lamps far away matter for what is around them
			const float distance = Q_max(( lamp.origin - viewer ).Length() * 0.5f, 64.0f );
			const float strength = lamp.inv_radius > 0.0f ? Q_max( 1.0f - distance * lamp.inv_radius, 0.0f ) : 1.0f / ( distance * distance );
			const float score = lamp.color.MaxCoord() * strength;
			if( score > 0.002f )
				choices.push_back( { score, lamp } );
		};

		if( !g_has_lamps )
			CollectLamps();
		int checks = LAMP_CHECKS;
		for( Lamp &lamp : g_lamps )
		{
			if( lamp.outside == 0 || ( lamp.origin - viewer ).Length() > LAMP_RANGE )
				continue;
			if( lamp.outside < 0 )
			{
				if( checks-- <= 0 )
					continue;
				lamp.outside = R_WeatherReaches( lamp.origin );
				if( !lamp.outside )
					continue;
			}
			Lamp shown = lamp;
			shown.color *= tr.lightstyle[lamp.style] / 264.0f;	// 264 is the normal brightness
			add( shown );
		}

		for( CDynLight &light : tr.dlights )
		{
			if( light.Expired() || light.type == LIGHT_DIRECTIONAL )
				continue;
			if(( light.origin - viewer ).Length() > LAMP_RANGE + light.radius )
				continue;
			Lamp lamp;
			lamp.origin = light.origin;
			lamp.color = light.RenderColor() * 1.5f;	// DLIGHT_SCALE
			lamp.inv_radius = 1.0f / light.radius;
			if( light.type == LIGHT_SPOT )
			{
				lamp.direction = light.frustum.GetPlane( FRUSTUM_FAR )->normal.Normalize();
				lamp.cone = cosf( DEG2RAD( light.fov * 0.5f ));
			}
			else if( !R_WeatherReaches( light.origin ))
				continue;
			add( lamp );
		}

		std::sort( choices.begin(), choices.end(), []( const Choice &a, const Choice &b ) { return a.score > b.score; } );
		g_num_lamps = Q_min( int( choices.size( )), MAX_LAMPS );
		// a lamp is faint when it enters or leaves the list
		const float limit = int( choices.size( )) > MAX_LAMPS ? choices[MAX_LAMPS].score : 0.0f;
		for( int i = 0; i < g_num_lamps; ++i )
		{
			const Lamp &lamp = choices[i].lamp;
			const Vector color = lamp.color * ( 1.0f - limit / choices[i].score );
			const float values[3][4] = {{ lamp.origin.x, lamp.origin.y, lamp.origin.z, lamp.inv_radius }, { color.x, color.y, color.z, 0.0f },
				{ lamp.direction.x, lamp.direction.y, lamp.direction.z, lamp.cone }};
			memcpy( g_lamp_values[i * 3], values, sizeof( values ));
		}
	}

	Vector VolumeCenter( const Volume &volume )
	{
		const float part = bound( 0.0f, float( tr.time - volume.moved ) / VOLUME_MOVE_TIME, 1.0f );
		return volume.from + ( volume.params.center - volume.from ) * part;
	}

	void BeginDrawing( void )
	{
		GL_Blend( GL_TRUE );
		pglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		GL_DepthMask( GL_FALSE );
		GL_DepthTest( GL_TRUE );
		GL_AlphaTest( GL_FALSE );
		GL_Cull( GL_NONE );
		pglBindVertexArray( g_vao );
	}

	void EndDrawing( void )
	{
		pglBindVertexArray( GL_FALSE );
		GL_CleanupAllTextureUnits();
		GL_BindShader( NULL );
		GL_Cull( GL_FRONT );
		GL_Blend( GL_FALSE );
		GL_DepthMask( GL_TRUE );
	}

	void DrawLayer( const Layer &layer, int count, bool snow, float time )
	{
		const float *weather = R_WeatherSurfaceParams();
		const float pixel = 2.0f * tanf( DEG2RAD( RI->view.fov_y * 0.5f )) / Q_max( glState.height, 1 );
		const float speed = snow ? SNOW_SPEED : DRIPSPEED;
		const float values[5][4] =
		{
			{ layer.width, layer.height, layer.alpha, pixel },
			{ float( fmod( g_precip.offset[0], layer.width )), float( fmod( g_precip.offset[1], layer.width )), time, g_precip.height },
			{ g_precip.wind.x, g_precip.wind.y, speed, g_precip.amount },
			{ g_precip.velocity.x, g_precip.velocity.y, g_precip.velocity.z, 0.0f },
			{ Q_max( fabsf( g_precip.params.randX ), 12.0f ), Q_max( fabsf( g_precip.params.randY ), 12.0f ), float( g_num_lamps ), 0.0f },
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
			case UT_PRECIPLIGHTS:
				u->SetValue( g_lamp_values, MAX_LAMPS * 3 );
				break;
			case UT_PRECIPVOLUME:
				u->SetValue( g_volume_values, 4 );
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
	g_volumes.clear();
	g_lamps.clear();
	g_has_lamps = false;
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
	SelectLamps();

	const bool sky = R_SkyCube().Initialized();
	const float density = bound( 0.0f, r_weather_particles->value, 1.0f ) * g_precip.amount;

	BeginDrawing();

	const word shader = FindShader( g_precip.snow, false, sky );
	if( shader > 0 )
	{
		GL_BindShader( &glsl_programs[shader] );
		for( const Layer &layer : g_precip.snow ? g_snow_layers : g_rain_layers )
			DrawLayer( layer, int( layer.count * density ), g_precip.snow, g_precip.time );
	}
	if( !g_precip.snow )
	{
		const word splash = FindShader( false, true, sky );
		if( splash > 0 )
		{
			GL_BindShader( &glsl_programs[splash] );
			DrawLayer( { SPLASH_BOX, SPLASH_BOX, NUM_SPLASHES, 0.6f }, int( NUM_SPLASHES * density ), false, g_precip.time );
		}
	}

	EndDrawing();
	return true;
}

void R_SetPrecipVolume( const precip_volume_t &params )
{
	auto it = g_volumes.find( params.key );
	if( !FBitSet( params.flags, PRECIP_VOL_ACTIVE ))
	{
		if( it != g_volumes.end() && it->second.end == 0.0 )
			it->second.end = tr.time;
		return;
	}

	if( FBitSet( params.flags, PRECIP_VOL_MOVED ))
	{
		if( it == g_volumes.end( ))
			return;
		Volume &volume = it->second;
		volume.from = VolumeCenter( volume );
		volume.moved = tr.time;
		volume.params.center = params.center;
		volume.params.size = params.size;
		return;
	}

	Volume &volume = g_volumes[params.key];
	volume = Volume();
	volume.params = params;
	volume.from = params.center;
	volume.begin = tr.time;
}

// Rain and snow in a box. Without the map of the heights, they end at the bottom of it.
void R_DrawPrecipVolumes( void )
{
	if( g_volumes.empty() || r_weather_particles->value <= 0.0f || !RP_NORMALPASS() || tr.waterlevel >= 3 )
		return;

	CGpuTimerScope gpuTimer( "weather" );
	if( !g_vao )
		CreateBuffer();
	if( R_WeatherMapReady( ))
		SelectLamps();
	else g_num_lamps = 0;

	const bool sky = R_SkyCube().Initialized();
	const float time = float( fmod( tr.time, PERIOD ));
	BeginDrawing();

	for( auto it = g_volumes.begin(); it != g_volumes.end( ); )
	{
		const Volume &volume = it->second;
		const precip_volume_t &params = volume.params;
		float amount = bound( 0.0f, float( tr.time - volume.begin ) / VOLUME_FADE_TIME, 1.0f );
		if( volume.end > 0.0 )
		{
			amount *= 1.0f - float( tr.time - volume.end ) / VOLUME_FADE_TIME;
			if( amount <= 0.0f )
			{
				it = g_volumes.erase( it );
				continue;
			}
		}
		++it;

		const Vector center = VolumeCenter( volume );
		const Vector mins = center - params.size * 0.5f, maxs = center + params.size * 0.5f;
		if( params.size.x < 1.0f || params.size.y < 1.0f || params.size.z < 1.0f || R_CullBox( mins, maxs ))
			continue;

		const bool snow = FBitSet( params.flags, PRECIP_VOL_SNOW );
		const bool colored = params.color.MaxCoord() > 0.0f;
		const bool splashColored = params.splashColor.MaxCoord() > 0.0f;
		const Vector splashColor = splashColored ? params.splashColor : Vector( 1.0f, 1.0f, 1.0f );
		const float speedScale = params.speedScale > 0.0f ? params.speedScale : 1.0f;
		const float values[4][4] =
		{
			{ mins.x, mins.y, mins.z, FBitSet( params.flags, PRECIP_VOL_ROUND ) ? 1.0f : 0.0f },
			{ params.size.x, params.size.y, params.size.z, speedScale },
			{ colored ? params.color.x : 1.0f, colored ? params.color.y : 1.0f, colored ? params.color.z : 1.0f, params.alpha > 0.0f ? params.alpha : 1.0f },
			{ splashColor.x, splashColor.y, splashColor.z, snow && params.flakeScale > 0.0f ? params.flakeScale : 1.0f },
		};
		memcpy( g_volume_values, values, sizeof( values ));

		// as many as are in the air at the same time
		const float speed = ( snow ? SNOW_SPEED : DRIPSPEED ) * speedScale;
		const float density = bound( 0.0f, r_weather_particles->value, 1.0f ) * amount * VOLUME_DROPS;
		const int count = bound( 1, int( params.dripsPerSecond * params.size.z / speed * density ), BufferSize( ));
		const Layer layer = { params.size.x, params.size.z, 0, 0.9f };

		const word shader = FindShader( snow, false, sky, true );
		if( shader > 0 )
		{
			GL_BindShader( &glsl_programs[shader] );
			DrawLayer( layer, count, snow, time );
		}
		const word splash = FBitSet( params.flags, PRECIP_VOL_NO_SPLASHES ) ? 0 : FindShader( false, true, sky, true );
		if( splash > 0 )
		{
			// each of them is there for less than half a second
			GL_BindShader( &glsl_programs[splash] );
			DrawLayer( layer, bound( 1, int( params.dripsPerSecond * 0.4f * density ), NUM_SPLASHES ), false, time );
		}
	}
	EndDrawing();
}

const float *R_LensDropParams( void )
{
	return g_precip.lens_params;
}
