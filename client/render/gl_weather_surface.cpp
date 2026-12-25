/*
gl_weather_surface.cpp - wet and snowy surfaces
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

A grid around the player holds the height at which rain and snow land, measured with
the same traces as the drops. A surface below this height is sheltered. The grid wraps
around: moving only replaces the cells that leave it.
*/
#include "gl_weather_surface.h"
#include "gl_common.h"
#include "const.h"
#include "com_model.h"
#include "ref_params.h"
#include "pm_defs.h"
#include "event_api.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "r_weather.h"
#include "gl_precipitation.h"
#include "gl_foliage.h"
#include <stringlib.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_map>
#include <string>
#include <vector>

namespace
{
	constexpr int GRID_SIZE = 256;
	constexpr int GRID_MASK = GRID_SIZE - 1;
	constexpr float CELL_SIZE = 32.0f;
	constexpr float SHELTERED = 1e6f;
	constexpr float SKY_HEIGHT = 16384.0f;	// same value in env_weather.cpp
	constexpr int REBUILD_STEP = 4;			// cells that the player moves until new ones are searched
	constexpr int REFRESH_RADIUS = 24;		// cells around the player that are measured again, roofs may move
	constexpr int REFRESH_COUNT = 8;		// in each frame
	constexpr double TRACE_TIME = 0.0005;		// seconds in each frame
	constexpr double FIRST_TRACE_TIME = 0.05;	// the same for the first frame of a map
	constexpr double UPLOAD_INTERVAL = 0.1;
	constexpr float FULL_DRIPS = 1000.0f;		// drips per second that make everything wet
	constexpr float MIST_DENSITY = 0.0009f;	// for each unit on the ground
	constexpr float MIST_HEIGHT = 40.0f;
	constexpr float MIST_RISE_TIME = 20.0f, MIST_FALL_TIME = 60.0f;
	constexpr float START_TIME = 5.0f;		// weather that begins this early was there before

	struct Cell
	{
		int	x, y;
		bool	known;
	};

	struct StaticModel	// env_static
	{
		std::string	model;
		Vector	origin = g_vecZero, angles = g_vecZero, scale = g_vecZero;
		int	body = 0;
		bool	drop = false;
	};

	struct WeatherState
	{
		bool	present = false;
		bool	snow_mode = false;
		float	height = 0.0f;
		bool	from_sky = false;	// it falls from every sky, height is far above the map
		float	wet = 0.0f, snow = 0.0f;
		float	wet_target = 0.0f, snow_target = 0.0f;
		double	map_start = 0.0, last_time = 0.0, last_upload = 0.0;
		bool	started = false;
		bool	dirty = false;
		bool	has_sky = false;
		int	center[2] = { 0, 0 };
		bool	has_center = false;
		size_t	next_pending = 0;
		int	refresh = 0;
		float	mist = 0.0f, mist_target = 0.0f, mist_scale = 1.0f;
		float	ground = 0.0f;
		bool	has_ground = false;
		double	last_ground = 0.0;
		float	params[4] = {};
		float	mist_params[4] = {};
	};

	cvar_t *r_weather_surfaces, *r_weather_wet, *r_weather_snow, *r_weather_wet_time, *r_weather_dry_time, *r_weather_mist;
	WeatherState g_weather;
	TextureHandle g_map;
	std::vector<Cell> g_cells;
	std::vector<float> g_heights;
	std::vector<std::pair<int, int>> g_pending;
	std::vector<float> g_ground_heights;
	std::vector<StaticModel> g_static_models;	// not measured yet
	std::unordered_map<uint64_t, float> g_model_heights;	// highest point of the models in a cell

	double Now( void )
	{
		using namespace std::chrono;
		return duration<double>( steady_clock::now().time_since_epoch( )).count();
	}

	size_t CellIndex( int x, int y )
	{
		return size_t( y & GRID_MASK ) * GRID_SIZE + ( x & GRID_MASK );
	}

	uint64_t ModelCell( int x, int y )
	{
		return uint64_t( uint32_t( x )) << 32 | uint32_t( y );
	}

	float ModelHeight( int x, int y )
	{
		const auto it = g_model_heights.find( ModelCell( x, y ));
		return it != g_model_heights.end() ? it->second : -SHELTERED;
	}

	// The trace doesn't know the shape of models, so their triangles are measured once.
	void MeasureStaticModels( void )
	{
		for( const StaticModel &model : g_static_models )
		{
			std::vector<Vector> triangles;
			if( !R_StudioModelTriangles( model.model.c_str(), model.body, triangles ))
				continue;

			Vector origin = model.origin;
			if( model.drop )
			{
				Vector start = origin + Vector( 0.0f, 0.0f, 1.0f ), end = origin - Vector( 0.0f, 0.0f, 256.0f );
				pmtrace_t trace;
				gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
				gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_STUDIO_IGNORE, -1, &trace );
				if( !trace.startsolid && trace.fraction < 1.0f )
					origin.z = trace.endpos.z;
			}
			const matrix3x4 transform( origin, model.angles, model.scale );
			for( Vector &point : triangles )
				point = transform.VectorTransform( point );

			for( size_t i = 0; i + 2 < triangles.size(); i += 3 )
			{
				const Vector &a = triangles[i], &b = triangles[i+1], &c = triangles[i+2];
				const float area = ( b.x - a.x ) * ( c.y - a.y ) - ( b.y - a.y ) * ( c.x - a.x );
				if( fabs( area ) < 0.01f )
					continue;	// a wall
				// centers of the cells below the triangle
				const int x0 = int( std::ceil( Q_min( a.x, Q_min( b.x, c.x )) / CELL_SIZE - 0.5f )), x1 = int( std::floor( Q_max( a.x, Q_max( b.x, c.x )) / CELL_SIZE - 0.5f ));
				const int y0 = int( std::ceil( Q_min( a.y, Q_min( b.y, c.y )) / CELL_SIZE - 0.5f )), y1 = int( std::floor( Q_max( a.y, Q_max( b.y, c.y )) / CELL_SIZE - 0.5f ));
				for( int y = y0; y <= y1; ++y )
				{
					for( int x = x0; x <= x1; ++x )
					{
						const float px = ( x + 0.5f ) * CELL_SIZE, py = ( y + 0.5f ) * CELL_SIZE;
						const float u = (( px - a.x ) * ( c.y - a.y ) - ( py - a.y ) * ( c.x - a.x )) / area;
						const float v = (( b.x - a.x ) * ( py - a.y ) - ( b.y - a.y ) * ( px - a.x )) / area;
						if( u < -0.001f || v < -0.001f || u + v > 1.001f )
							continue;
						const float z = a.z + ( b.z - a.z ) * u + ( c.z - a.z ) * v;
						if( z > g_weather.height )
							continue;	// above the clouds
						float &height = g_model_heights.emplace( ModelCell( x, y ), z ).first->second;
						height = Q_max( height, z );
					}
				}
			}
		}
		g_static_models.clear();
	}

	// straight up
	bool SeesSky( const Vector &origin )
	{
		pmtrace_t trace;
		Vector start = origin, end( origin.x, origin.y, SKY_HEIGHT );
		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_STUDIO_IGNORE, -1, &trace );
		return !trace.startsolid && ( trace.fraction >= 1.0f || POINT_CONTENTS( trace.endpos ) == CONTENTS_SKY );
	}

	// height of the water above a point on the ground, or that of the ground. The water entity
	// is not asked: it is not found for a point on the floor of a pool.
	float WaterSurface( const Vector &ground )
	{
		Vector point = ground + Vector( 0.0f, 0.0f, 1.0f );
		if( POINT_CONTENTS( point ) != CONTENTS_WATER )
			return ground.z;

		float below = point.z;
		for( int i = 0; i < 256 && POINT_CONTENTS( point ) == CONTENTS_WATER; i++ )
		{
			below = point.z;
			point.z += 16.0f;
		}

		float above = point.z;
		while( above - below > 0.25f )
		{
			point.z = ( above + below ) * 0.5f;
			if( POINT_CONTENTS( point ) == CONTENTS_WATER )
				below = point.z;
			else above = point.z;
		}
		return above;
	}

	void MeasureCell( int x, int y )
	{
		Vector start(( x + 0.5f ) * CELL_SIZE, ( y + 0.5f ) * CELL_SIZE, g_weather.height );
		Vector end( start.x, start.y, -32768.0f );
		pmtrace_t trace;

		gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
		gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_STUDIO_IGNORE, -1, &trace );
		float height = trace.endpos.z;
		if( trace.allsolid || ( trace.startsolid && !g_weather.from_sky ))
			height = SHELTERED;
		else if( trace.startsolid && !SeesSky( trace.endpos + Vector( 0.0f, 0.0f, 1.0f )))
			height = SHELTERED;	// a room below a roof
		// it lands on the water, not on the ground below
		if( height < SHELTERED )
			height = WaterSurface( Vector( start.x, start.y, height ));

		height = Q_max( height, ModelHeight( x, y ));

		const size_t index = CellIndex( x, y );
		g_cells[index] = { x, y, true };
		if( g_heights[index] != height )
		{
			g_heights[index] = height;
			g_weather.dirty = true;
		}
	}

	void FindMissingCells( void )
	{
		g_pending.clear();
		g_weather.next_pending = 0;
		for( int dy = -GRID_SIZE / 2; dy < GRID_SIZE / 2; ++dy )
		{
			for( int dx = -GRID_SIZE / 2; dx < GRID_SIZE / 2; ++dx )
			{
				const int x = g_weather.center[0] + dx, y = g_weather.center[1] + dy;
				const Cell &cell = g_cells[CellIndex( x, y )];
				if( !cell.known || cell.x != x || cell.y != y )
					g_pending.emplace_back( x, y );
			}
		}
		auto distance = []( const std::pair<int, int> &c )
		{
			const int dx = c.first - g_weather.center[0], dy = c.second - g_weather.center[1];
			return dx * dx + dy * dy;
		};
		std::sort( g_pending.begin(), g_pending.end(), [&]( const std::pair<int, int> &a, const std::pair<int, int> &b ) { return distance( a ) < distance( b ); });
	}

	void UpdateGrid( void )
	{
		const Vector &origin = tr.cached_vieworigin;
		const int x = int( std::floor( origin.x / CELL_SIZE )), y = int( std::floor( origin.y / CELL_SIZE ));
		const bool first = !g_weather.has_center;
		if( !g_static_models.empty( ))
			MeasureStaticModels();

		if( first || abs( x - g_weather.center[0] ) >= REBUILD_STEP || abs( y - g_weather.center[1] ) >= REBUILD_STEP )
		{
			g_weather.center[0] = x;
			g_weather.center[1] = y;
			g_weather.has_center = true;
			FindMissingCells();
		}

		const double end = Now() + ( first ? FIRST_TRACE_TIME : TRACE_TIME );
		while( g_weather.next_pending < g_pending.size() && Now() < end )
		{
			for( int i = 0; i < 16 && g_weather.next_pending < g_pending.size(); ++i )
			{
				const std::pair<int, int> &cell = g_pending[g_weather.next_pending++];
				MeasureCell( cell.first, cell.second );
			}
		}
		if( g_weather.next_pending >= g_pending.size( ))
		{
			const int width = REFRESH_RADIUS * 2;
			for( int i = 0; i < REFRESH_COUNT; ++i )
			{
				const int n = g_weather.refresh++ % ( width * width );
				MeasureCell( g_weather.center[0] + n % width - REFRESH_RADIUS, g_weather.center[1] + n / width - REFRESH_RADIUS );
			}
		}

		const double now = Now();
		if( g_weather.dirty && ( first || now - g_weather.last_upload > UPLOAD_INTERVAL ))
		{
			GL_Bind( GL_TEXTURE0, g_map );
			pglTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, GRID_SIZE, GRID_SIZE, GL_RED, GL_FLOAT, g_heights.data( ));
			g_weather.dirty = false;
			g_weather.last_upload = now;
		}
	}

	// mist lies in the low parts of the surroundings
	void UpdateGround( float time )
	{
		constexpr int RADIUS = 40;
		const double now = Now();
		static float target;
		if( !g_weather.has_ground || now - g_weather.last_ground > 0.5 )
		{
			g_weather.last_ground = now;
			g_ground_heights.clear();
			for( int dy = -RADIUS; dy <= RADIUS; dy += 2 )
			{
				for( int dx = -RADIUS; dx <= RADIUS; dx += 2 )
				{
					const float height = g_heights[CellIndex( g_weather.center[0] + dx, g_weather.center[1] + dy )];
					if( height < SHELTERED )
						g_ground_heights.push_back( height );
				}
			}
			if( g_ground_heights.size() < 16 )
				return;
			const auto low = g_ground_heights.begin() + g_ground_heights.size() / 4;
			std::nth_element( g_ground_heights.begin(), low, g_ground_heights.end( ));
			target = *low;
			if( !g_weather.has_ground )
				g_weather.ground = target;
			g_weather.has_ground = true;
		}
		g_weather.ground += ( target - g_weather.ground ) * Q_min( time * 0.5f, 1.0f );
	}

	void CreateMap( void )
	{
		if( !g_map.Initialized( ))
		{
			const std::vector<byte> pixels( GRID_SIZE * GRID_SIZE * 4 );
			g_map = CREATE_TEXTURE( "*weathermap", GRID_SIZE, GRID_SIZE, pixels.data(), TF_NOMIPMAP | TF_NEAREST );
		}
		GL_Bind( GL_TEXTURE0, g_map );
		pglTexImage2D( GL_TEXTURE_2D, 0, GL_R32F, GRID_SIZE, GRID_SIZE, 0, GL_RED, GL_FLOAT, g_heights.data( ));
		pglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
		pglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
	}

	float g_sky_amount = 0.0f;
	bool g_sky_snow = false;

	float Approach( float value, float target, float step )
	{
		return value < target ? Q_min( value + step, target ) : Q_max( value - step, target );
	}
}

void R_InitWeatherSurfaces( void )
{
	r_weather_surfaces = CVAR_REGISTER( "r_weather_surfaces", "1", FCVAR_ARCHIVE );
	r_weather_wet = CVAR_REGISTER( "r_weather_wet", "-1", 0 );
	r_weather_snow = CVAR_REGISTER( "r_weather_snow", "-1", 0 );
	r_weather_mist = CVAR_REGISTER( "r_weather_mist", "1", FCVAR_ARCHIVE );
	r_weather_wet_time = CVAR_REGISTER( "r_weather_wet_time", "30", 0 );
	r_weather_dry_time = CVAR_REGISTER( "r_weather_dry_time", "120", 0 );
	R_InitPrecipitation();
}

void R_WeatherSurfacesNewMap( void )
{
	g_weather = WeatherState();
	g_sky_amount = 0.0f;
	R_PrecipitationNewMap();
	g_pending.clear();
	g_static_models.clear();
	g_model_heights.clear();
	g_cells.assign( GRID_SIZE * GRID_SIZE, Cell{ 0, 0, false } );
	g_heights.assign( GRID_SIZE * GRID_SIZE, SHELTERED );

	char key[1024], value[1024];
	char *data = worldmodel->entities;
	while( data && ( data = COM_ParseFile( data, key )) != NULL )
	{
		if( key[0] != '{' )
			break;

		bool rain = false, snow_mode = false, is_static = false, allows_rain = false, local = false, from_sky = false;
		int intensity = 0;
		StaticModel model;
		float scale = 1.0f;
		float height = 0.0f, wet = 0.0f, snow = 0.0f, mist = 1.0f;
		while(( data = COM_ParseFile( data, key )) != NULL && key[0] != '}' )
		{
			if(( data = COM_ParseFile( data, value )) == NULL )
				break;
			allows_rain |= !Q_strncmp( key, "m_", 2 );
			if( !Q_strcmp( key, "classname" ))
			{
				snow_mode |= !Q_strcmp( value, "env_snow" );
				rain = snow_mode || !Q_strcmp( value, "env_rain" );
				is_static = !Q_strcmp( value, "env_static" );
			}
			else if( !Q_strcmp( key, "model" ))
				model.model = value;
			else if( !Q_strcmp( key, "angles" ))
				model.angles = Q_atov( value );
			else if( !Q_strcmp( key, "angle" ))
				model.angles = Vector( 0.0f, Q_atof( value ), 0.0f );
			else if( !Q_strcmp( key, "scale" ))
				scale = Q_atof( value );
			else if( !Q_strcmp( key, "xform" ))
				model.scale = Q_atov( value );
			else if( !Q_strcmp( key, "body" ))
				model.body = Q_max( Q_atoi( value ), 0 );
			else if( !Q_strcmp( key, "spawnflags" ))
			{
				model.drop = FBitSet( Q_atoi( value ), 2 );	// SF_STATIC_DROPTOFLOOR
				local = FBitSet( Q_atoi( value ), 8 );	// SF_WEATHER_LOCALIZED
			}
			else if( !Q_strcmp( key, "origin" ))
			{
				Vector origin = g_vecZero;
				sscanf( value, "%f %f %f", &origin.x, &origin.y, &origin.z );
				height = origin.z;
				model.origin = origin;
			}
			else if( !Q_strcmp( key, "intensity" ))
				intensity = Q_atoi( value );
			else if( !Q_strcmp( key, "m_iMode" ))
				snow_mode = Q_atoi( value ) == MODE_SNOW;
			else if( !Q_strcmp( key, "m_flWetness" ))
				wet = bound( 0.0f, Q_atof( value ), 1.0f );
			else if( !Q_strcmp( key, "m_flMist" ))
				mist = bound( 0.0f, Q_atof( value ), 5.0f );
			else if( !Q_strcmp( key, "m_flSnow" ))
				snow = bound( 0.0f, Q_atof( value ), 1.0f );
		}
		if( is_static && !model.model.empty( ))
		{
			// same limits as in CEnvStatic::Spawn
			if( model.scale == g_vecZero )
				model.scale = Vector( scale, scale, scale );
			for( int i = 0; i < 3; ++i )
				model.scale[i] = model.scale[i] < 0.01f ? 1.0f : Q_min( model.scale[i], 16.0f );
			g_static_models.push_back( model );
		}
		if( rain && ( !allows_rain || intensity > 0 ))
		{
			// it can be turned on and off, see env_weather.cpp. The place of the entity means nothing
			height = SKY_HEIGHT;
			from_sky = true;
			rain = !local;
		}
		if( rain && !g_weather.present )
		{
			g_weather.present = true;
			g_weather.snow_mode = snow_mode;
			g_weather.height = height;
			g_weather.from_sky = from_sky;
			g_weather.mist_scale = mist;
			g_weather.wet = g_weather.wet_target = wet;
			g_weather.snow = g_weather.snow_target = snow;
		}
	}
	if( g_weather.present )
		CreateMap();
	else g_static_models.clear();
}

void R_WeatherSky( float &amount, bool &snow )
{
	amount = g_sky_amount;
	snow = g_sky_snow;
}

void R_WeatherSurfacesSetup( const rain_params_t &params )
{
	const float amount = sqrtf( bound( 0.0f, params.dripsPerSecond / FULL_DRIPS, 1.0f ));
	// the weather of the map may also be created while it runs
	g_sky_amount = amount;
	g_sky_snow = params.weatherMode == MODE_SNOW;
	if( !g_weather.present )
		return;

	g_weather.snow_mode = params.weatherMode == MODE_SNOW;
	if( amount > 0.0f )
		( g_weather.snow_mode ? g_weather.snow_target : g_weather.wet_target ) = amount;
	else g_weather.wet_target = 0.0f; // snow stays
	g_weather.mist_target = g_weather.snow_mode ? 0.0f : amount;

	if( !g_weather.started || tr.time - g_weather.map_start < START_TIME )
	{
		g_weather.wet = Q_max( g_weather.wet, g_weather.wet_target );
		g_weather.snow = Q_max( g_weather.snow, g_weather.snow_target );
		g_weather.mist = Q_max( g_weather.mist, g_weather.mist_target );
	}
}

void R_WeatherSurfacesFrame( void )
{
	const bool has_sky = R_SkyCube().Initialized();
	if( FBitSet( r_weather_surfaces->flags, FCVAR_CHANGED ) || ( g_weather.present && g_weather.has_sky != has_sky ))
	{
		g_weather.has_sky = has_sky;
		ClearBits( r_weather_surfaces->flags, FCVAR_CHANGED );
		tr.glsl_valid_sequence++;
		tr.params_changed = true;
	}
	g_weather.mist_params[0] = 0.0f;
	if( !g_weather.present )
		return;

	if( !g_weather.started )
	{
		g_weather.started = true;
		g_weather.map_start = g_weather.last_time = tr.time;
	}
	const float time = bound( 0.0f, float( tr.time - g_weather.last_time ), 1.0f );
	g_weather.last_time = tr.time;

	const float rise = time / Q_max( r_weather_wet_time->value, 0.1f );
	const float fall = time / Q_max( r_weather_dry_time->value, 0.1f );
	g_weather.wet = Approach( g_weather.wet, g_weather.wet_target, g_weather.wet_target > g_weather.wet ? rise : fall );
	g_weather.snow = Approach( g_weather.snow, g_weather.snow_target, g_weather.snow_target > g_weather.snow ? rise : fall );

	g_weather.params[0] = r_weather_wet->value >= 0.0f ? Q_min( r_weather_wet->value, 1.0f ) : g_weather.wet;
	g_weather.params[1] = r_weather_snow->value >= 0.0f ? Q_min( r_weather_snow->value, 1.0f ) : g_weather.snow;
	g_weather.params[2] = 1.0f / ( GRID_SIZE * CELL_SIZE );
	g_weather.params[3] = CELL_SIZE;

	const bool mist_rises = g_weather.mist_target > g_weather.mist;
	g_weather.mist = Approach( g_weather.mist, g_weather.mist_target, time / ( mist_rises ? MIST_RISE_TIME : MIST_FALL_TIME ));
	const float density = g_weather.mist * g_weather.mist_scale * Q_max( r_weather_mist->value, 0.0f ) * MIST_DENSITY;

	const bool surfaces = CVAR_TO_BOOL( r_weather_surfaces ) && ( g_weather.params[0] > 0.0f || g_weather.params[1] > 0.0f );
	R_PrecipitationFrame( g_weather.height );
	if( surfaces || density > 0.0f || R_HasPrecipitation( ))
		UpdateGrid();
	if( density > 0.0f )
	{
		UpdateGround( time );
		g_weather.mist_params[0] = g_weather.has_ground ? density : 0.0f;
		g_weather.mist_params[1] = MIST_HEIGHT;
		g_weather.mist_params[2] = g_weather.ground;
	}
}

bool R_HasWeatherSurfaces( void )
{
	return g_weather.present && CVAR_TO_BOOL( r_weather_surfaces );
}

TextureHandle R_WeatherMap( void )
{
	return g_map.Initialized() ? g_map : tr.whiteTexture;
}

bool R_WeatherMapReady( void )
{
	return g_weather.present && g_weather.has_center;
}

bool R_ViewInLiquid( void )
{
	const int contents = POINT_CONTENTS( GetVieworg( ));
	return contents <= CONTENTS_WATER && contents >= CONTENTS_LAVA;
}

float R_WeatherHeightAt( float x, float y )
{
	if( !g_weather.has_center )
		return SHELTERED;
	return g_heights[CellIndex( int( std::floor( x / CELL_SIZE )), int( std::floor( y / CELL_SIZE )))];
}

bool R_WeatherReaches( const Vector &origin )
{
	pmtrace_t trace;
	gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
	for( float distance : { 0.0f, 40.0f, 120.0f } )
	{
		for( int i = 0; i < ( distance > 0.0f ? 8 : 1 ); ++i )
		{
			const Vector side = origin + Vector( cosf( i * 0.7853982f ), sinf( i * 0.7853982f ), -0.3f ) * distance;
			Vector start = origin, end = side;
			if( distance > 0.0f )
			{
				gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_STUDIO_IGNORE, -1, &trace );
				if( trace.fraction < 1.0f || trace.allsolid )
					continue;
			}
			if( ModelHeight( int( std::floor( side.x / CELL_SIZE )), int( std::floor( side.y / CELL_SIZE ))) > side.z )
				continue;
			if( g_weather.from_sky )
			{
				if( SeesSky( side ))
					return true;
				continue;
			}
			start = Vector( side.x, side.y, g_weather.height );
			end = side;
			gEngfuncs.pEventAPI->EV_PlayerTrace( start, end, PM_STUDIO_IGNORE, -1, &trace );
			if( !trace.startsolid && trace.fraction >= 1.0f )
				return true;
		}
	}
	return false;
}

const float *R_WeatherSurfaceParams( void )
{
	return g_weather.params;
}

const float *R_GroundMistParams( void )
{
	return g_weather.mist_params;
}
