/*
gl_pxwm_stream.cpp - keeps only the needed lightmap pages of PXWM worlds in video memory
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/
#include "gl_pxwm_stream.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "gl_pxwm_light.h"
#include <algorithm>
#include <chrono>
#include <unordered_map>
#include <vector>

namespace
{
	// pages closer than this are loaded before they are seen
	constexpr float STREAM_NEAR = 4096.0f;
	// a page is only dropped to make room for a near one outside of this distance
	constexpr float STREAM_FAR = STREAM_NEAR * 1.5f;
	// seconds without use before a page may be dropped
	constexpr double STREAM_KEEP = 2.0;

	struct StreamPage
	{
		TextureHandle	texture;
		int		light_page = -1;
		Vector		mins, maxs;
		bool		has_bounds = false;
		bool		resident = false;
		double		last_use = 0.0;
		size_t		bytes = 0;
	};

	struct StreamStats
	{
		size_t	resident = 0, total = 0, peak = 0;
		int	loads = 0, late_loads = 0, drops = 0;
		double	slowest = 0.0;	// ms of all loads in one frame
		double	frame = 0.0;
		double	slowest_load = 0.0;
		double	time = 0.0;	// ms of all loads

		void ResetCounters( void )
		{
			loads = late_loads = drops = 0;
			slowest = frame = slowest_load = time = 0.0;
		}
	};

	std::vector<StreamPage> g_stream;
	std::unordered_map<int, size_t> g_stream_index;	// by texture
	StreamStats g_stats;
	int g_stream_frame = -1;

	double Now( void )
	{
		using namespace std::chrono;
		return duration<double>( steady_clock::now().time_since_epoch( )).count();
	}

	size_t Budget( void )
	{
		return size_t( Q_max( 0.0f, r_lightmap_budget->value )) * 1024 * 1024;
	}

	void SetStorage( const StreamPage &page, int width, int height, const void *rgb )
	{
		// Separate calls: with little free video memory the driver can block for
		// more than 100 ms if it gets the storage and the pixels at once.
		GL_Bind( GL_TEXTURE0, page.texture );
		pglTexImage2D( GL_TEXTURE_2D, 0, page.texture.GetGlFormat(), width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL );
		pglTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, rgb );
	}

	void Load( StreamPage &page )
	{
		if( page.resident )
			return;

		const double start = Now();
		const pxwm_light_page_t *source = Pxwm_GetLightPage( page.light_page );
		SetStorage( page, source->width, source->height, source->rgb.data( ));
		page.resident = true;
		g_stats.resident += page.bytes;
		g_stats.peak = Q_max( g_stats.peak, g_stats.resident );
		g_stats.loads++;
		const double time = ( Now() - start ) * 1000.0;
		g_stats.slowest_load = Q_max( g_stats.slowest_load, time );
		g_stats.time += time;
		g_stats.frame += time;
		g_stats.slowest = Q_max( g_stats.slowest, g_stats.frame );
	}

	// leaves one texel with the average, so the handle stays valid
	void Drop( StreamPage &page )
	{
		const pxwm_light_page_t *source = Pxwm_GetLightPage( page.light_page );
		const size_t pixels = source->rgb.size() / 3;
		const size_t step = Q_max( pixels / 1024, size_t( 1 ));
		size_t sum[3] = {}, count = 0;

		for( size_t i = 0; i < pixels; i += step, count++ )
		{
			for( int c = 0; c < 3; ++c )
				sum[c] += source->rgb[i * 3 + c];
		}

		byte average[3];
		for( int c = 0; c < 3; ++c )
			average[c] = byte( count ? sum[c] / count : 0 );
		SetStorage( page, 1, 1, average );

		if( page.resident )
		{
			g_stats.resident -= page.bytes;
			g_stats.drops++;
		}
		page.resident = false;
	}

	float Distance( const StreamPage &page, const Vector &point )
	{
		if( !page.has_bounds )
			return 1e30f;
		Vector delta;
		for( int a = 0; a < 3; ++a )
			delta[a] = Q_max( 0.0f, Q_max( page.mins[a] - point[a], point[a] - page.maxs[a] ));
		return delta.Length();
	}

	// drops the pages that were not used for the longest time until the size fits
	void MakeRoom( size_t limit, double now, const Vector *keep_around )
	{
		while( g_stats.resident > limit )
		{
			StreamPage *oldest = nullptr;
			for( StreamPage &page : g_stream )
			{
				if( !page.resident || now - page.last_use < STREAM_KEEP )
					continue;
				if( keep_around && Distance( page, *keep_around ) < STREAM_FAR )
					continue;
				if( !oldest || page.last_use < oldest->last_use )
					oldest = &page;
			}
			if( !oldest )
				return; // all of them are needed
			Drop( *oldest );
		}
	}
}

void Pxwm_StreamAddPage( TextureHandle texture, int light_page )
{
	const pxwm_light_page_t *source = Pxwm_GetLightPage( light_page );
	if( !source || !texture.Initialized() || g_stream_index.count( texture.ToInt( )))
		return;

	StreamPage page;
	page.texture = texture;
	page.light_page = light_page;
	page.bytes = size_t( source->width ) * source->height * 4;
	g_stats.total += page.bytes;
	g_stream_index.emplace( texture.ToInt(), g_stream.size( ));
	g_stream.push_back( page );
}

void Pxwm_StreamAddBounds( TextureHandle texture, const Vector &mins, const Vector &maxs )
{
	auto it = g_stream_index.find( texture.ToInt( ));
	if( it == g_stream_index.end( ))
		return;

	StreamPage &page = g_stream[it->second];
	if( !page.has_bounds )
		ClearBounds( page.mins, page.maxs );
	page.has_bounds = true;
	AddPointToBounds( mins, page.mins, page.maxs );
	AddPointToBounds( maxs, page.mins, page.maxs );
}

void Pxwm_StreamFinishLoad( void )
{
	const bool all = g_stats.total <= Budget() || !Budget();
	for( StreamPage &page : g_stream )
	{
		if( all )
			Load( page );
		else Drop( page );
	}
	// loading the map is not a stutter
	g_stats.ResetCounters();
}

void Pxwm_StreamFree( void )
{
	g_stream.clear();
	g_stream_index.clear();
	g_stats = StreamStats();
	g_stream_frame = -1;
}

void Pxwm_StreamFrame( void )
{
	if( g_stream.empty() || g_stream_frame == tr.realframecount )
		return;
	g_stream_frame = tr.realframecount;
	g_stats.frame = 0.0;

	const size_t budget = Budget();
	const double now = Now();
	const Vector origin = tr.cached_vieworigin;

	if( budget )
		MakeRoom( budget, now, nullptr );
	if( g_stats.resident == g_stats.total )
		return;

	// one page in each frame, the nearest first
	StreamPage *next = nullptr;
	float nearest = budget ? STREAM_NEAR : 1e31f;
	for( StreamPage &page : g_stream )
	{
		const float distance = Distance( page, origin );
		if( page.resident || distance >= nearest )
			continue;
		nearest = distance;
		next = &page;
	}
	if( !next )
		return;

	if( budget )
	{
		MakeRoom( budget > next->bytes ? budget - next->bytes : 0, now, &origin );
		if( g_stats.resident + next->bytes > budget )
			return; // only when it is really drawn
	}
	Load( *next );
	next->last_use = now;
}

void Pxwm_StreamUse( TextureHandle texture )
{
	auto it = g_stream_index.find( texture.ToInt( ));
	if( it == g_stream_index.end( ))
		return;

	StreamPage &page = g_stream[it->second];
	if( !page.resident )
	{
		Load( page );
		g_stats.late_loads++;
	}
	page.last_use = Now();
}

void Pxwm_StreamInfo_f( void )
{
	const double mb = 1.0 / ( 1024.0 * 1024.0 );
	const size_t resident = std::count_if( g_stream.begin(), g_stream.end(), []( const StreamPage &page ) { return page.resident; });

	Msg( "lightmap pages: %zu of %zu loaded, %.1f of %.1f MB, peak %.1f MB, budget %.0f MB\n", resident, g_stream.size(),
		g_stats.resident * mb, g_stats.total * mb, g_stats.peak * mb, r_lightmap_budget->value );
	Msg( "since the last call: %i loads (%i when drawn), %i dropped, %.2f ms per load, slowest %.2f ms, slowest frame %.2f ms\n",
		g_stats.loads, g_stats.late_loads, g_stats.drops, g_stats.loads ? g_stats.time / g_stats.loads : 0.0,
		g_stats.slowest_load, g_stats.slowest );
	g_stats.ResetCounters();
}
