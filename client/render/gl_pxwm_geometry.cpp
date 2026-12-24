/*
gl_pxwm_geometry.cpp - keeps only the needed geometry of PXWM worlds in video memory
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

Neighbouring surfaces form a chunk. With a budget, the vertex and the index buffer
are pools in which the chunks get a place when they are needed. All surfaces stay in
the same two buffers, so they can still be drawn with one call.
*/
#include "gl_pxwm_geometry.h"
#include "gl_common.h"
#include "const.h"
#include "com_model.h"
#include "ref_params.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "gl_shader.h"
#include "world_scene.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <map>
#include <tuple>

namespace
{
	constexpr float STREAM_NEAR = 4096.0f;		// chunks closer than this are loaded before they are seen
	constexpr float STREAM_FAR = STREAM_NEAR * 1.5f;	// only farther ones are dropped to make room for them
	constexpr double STREAM_KEEP = 1.0;		// seconds without use before a chunk may be dropped
	constexpr double STREAM_KEEP_MIN = 0.1;		// the same if the buffers would have to grow
	constexpr double STREAM_SHRINK = 5.0;		// seconds between two attempts to get back to the budget
	constexpr double STREAM_PAUSE = 0.25;		// seconds until the next search if nothing is missing or there is no room
	constexpr size_t STREAM_FRAME_BYTES = 1024 * 1024;	// loaded ahead in each frame
	constexpr uint32_t CHUNK_VERTICES = 2048;
	constexpr float CHUNK_SIZE = 2048.0f;
	constexpr uint32_t NO_PLACE = ~0u;

	// world_vertex_t as the shaders get it, all members at multiples of 4 bytes
	struct GpuVertex
	{
		float		position[3];
		float		stcoord0[2];
		int16_t		tangent[4];
		int16_t		binormal[4];
		int16_t		normal[4];
		uint16_t	lmcoord0[4];
		uint16_t	lmcoord1[4];
		byte		styles[4];
	};
	static_assert( sizeof( GpuVertex ) == 64 && MAXLIGHTMAPS == 4, "unexpected vertex layout" );

	struct Chunk
	{
		uint32_t	first_vertex = 0, num_vertices = 0;
		uint32_t	first_index = 0, num_indices = 0;
		uint32_t	vertex_place = NO_PLACE, index_place = NO_PLACE;
		Vector		mins, maxs;
		double		last_use = -1000.0;
		int		last_frame = -1;

		bool Resident( void ) const { return index_place != NO_PLACE; }
		size_t Bytes( void ) const { return num_vertices * sizeof( GpuVertex ) + num_indices * sizeof( uint32_t ); }
	};

	// ranges of a buffer, first fit
	class Pool
	{
	public:
		void Reset( uint32_t size )
		{
			m_size = size;
			m_free.clear();
			if( size ) m_free[0] = size;
		}

		uint32_t Size( void ) const { return m_size; }

		uint32_t Alloc( uint32_t count )
		{
			for( auto it = m_free.begin(); it != m_free.end(); ++it )
			{
				if( it->second < count )
					continue;
				const uint32_t place = it->first, rest = it->second - count;
				m_free.erase( it );
				if( rest ) m_free[place + count] = rest;
				return place;
			}
			return NO_PLACE;
		}

		void Free( uint32_t place, uint32_t count )
		{
			auto next = m_free.lower_bound( place );
			if( next != m_free.end() && next->first == place + count )
			{
				count += next->second;
				next = m_free.erase( next );
			}
			if( next != m_free.begin( ))
			{
				auto prev = std::prev( next );
				if( prev->first + prev->second == place )
				{
					prev->second += count;
					return;
				}
			}
			m_free[place] = count;
		}

		void Grow( uint32_t size )
		{
			const uint32_t old = m_size;
			m_size = size;
			Free( old, size - old );
		}

	private:
		std::map<uint32_t, uint32_t> m_free;	// place, count
		uint32_t m_size = 0;
	};

	struct StreamStats
	{
		int	loads = 0, late_loads = 0, drops = 0, grown = 0;
		double	frame = 0.0, slowest = 0.0;	// ms
	};

	const world_scene_t *g_scene = nullptr;
	std::vector<Chunk> g_chunks;
	std::vector<uint32_t> g_surface_chunk;
	std::vector<uint32_t> g_scratch;
	std::vector<GpuVertex> g_packed;
	Pool g_vertices, g_indices;
	StreamStats g_stats;
	bool g_streaming = false;	// false: the buffers are copies of the arrays of the scene
	size_t g_budget = 0, g_total = 0, g_resident = 0;
	int g_frame = -1;
	double g_shrink = 0.0;
	double g_ahead = 0.0;		// time of the next search for near chunks

	double Now( void )
	{
		using namespace std::chrono;
		return duration<double>( steady_clock::now().time_since_epoch( )).count();
	}

	size_t Budget( void )
	{
		return size_t( Q_max( 0.0f, r_geometry_budget->value ) * 1024.0f * 1024.0f );
	}

	void PackVertices( const world_vertex_t *source, size_t count, std::vector<GpuVertex> &packed )
	{
		auto direction = []( const Vector &v, int16_t *out )
		{
			for( int a = 0; a < 3; ++a )
				out[a] = int16_t( std::lround( bound( -1.0f, v[a], 1.0f ) * 32767.0f ));
			out[3] = 0;
		};
		auto lightmap = []( const float *uv, uint16_t *out )
		{
			for( int a = 0; a < 4; ++a )
				out[a] = uint16_t( std::lround( bound( 0.0f, uv[a], 1.0f ) * 65535.0f ));
		};

		packed.resize( count );
		for( size_t i = 0; i < count; ++i )
		{
			const world_vertex_t &in = source[i];
			GpuVertex &out = packed[i];
			for( int a = 0; a < 3; ++a )
				out.position[a] = in.position[a];
			out.stcoord0[0] = in.stcoord0[0];
			out.stcoord0[1] = in.stcoord0[1];
			direction( in.tangent, out.tangent );
			direction( in.binormal, out.binormal );
			direction( in.normal, out.normal );
			lightmap( in.lmcoord0, out.lmcoord0 );
			lightmap( in.lmcoord1, out.lmcoord1 );
			memcpy( out.styles, in.styles, sizeof( out.styles ));
		}
	}

	// The index buffer is bound as array buffer too, the other binding belongs to the VAO.
	void SetStorage( uint32_t buffer, size_t size, const void *data )
	{
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, buffer );
		pglBufferDataARB( GL_ARRAY_BUFFER_ARB, GLsizeiptrARB( size ), data, GL_STATIC_DRAW_ARB );
	}

	void UploadVertices( const Chunk &chunk )
	{
		PackVertices( &g_scene->vertices[chunk.first_vertex], chunk.num_vertices, g_packed );
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, g_scene->vbo );
		pglBufferSubDataARB( GL_ARRAY_BUFFER_ARB, GLintptrARB( chunk.vertex_place * sizeof( GpuVertex )),
			GLsizeiptrARB( chunk.num_vertices * sizeof( GpuVertex )), g_packed.data( ));
	}

	void UploadIndices( const Chunk &chunk )
	{
		g_scratch.resize( chunk.num_indices );
		for( uint32_t i = 0; i < chunk.num_indices; ++i )
			g_scratch[i] = g_scene->indices[chunk.first_index + i] - chunk.first_vertex + chunk.vertex_place;
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, g_scene->ibo );
		pglBufferSubDataARB( GL_ARRAY_BUFFER_ARB, GLintptrARB( chunk.index_place * sizeof( uint32_t )),
			GLsizeiptrARB( chunk.num_indices * sizeof( uint32_t )), g_scratch.data( ));
	}

	void Drop( Chunk &chunk )
	{
		g_vertices.Free( chunk.vertex_place, chunk.num_vertices );
		g_indices.Free( chunk.index_place, chunk.num_indices );
		chunk.vertex_place = chunk.index_place = NO_PLACE;
		g_resident -= chunk.Bytes();
		g_stats.drops++;
	}

	bool DropOldest( double now, double keep, const Vector *keep_around );

	// Everything keeps its place, so ranges that wait to be drawn stay valid.
	void Grow( Pool &pool, uint32_t count, bool vertices )
	{
		pool.Grow( pool.Size() + Q_max( count, pool.Size() / 4 ));
		if( vertices )
			SetStorage( g_scene->vbo, pool.Size() * sizeof( GpuVertex ), NULL );
		else SetStorage( g_scene->ibo, pool.Size() * sizeof( uint32_t ), NULL );
		for( const Chunk &chunk : g_chunks )
		{
			if( !chunk.Resident( ))
				continue;
			if( vertices ) UploadVertices( chunk );
			else UploadIndices( chunk );
		}
		g_stats.grown++;
	}

	// if it isn't forced, only chunks far from the point are dropped and the buffers don't grow
	bool Load( Chunk &chunk, double now, bool force, const Vector *keep_around )
	{
		uint32_t vertex_place, index_place;
		auto make_room = [&]()
		{
			return DropOldest( now, STREAM_KEEP, keep_around ) || ( force && DropOldest( now, STREAM_KEEP_MIN, nullptr ));
		};
		while(( vertex_place = g_vertices.Alloc( chunk.num_vertices )) == NO_PLACE )
		{
			if( make_room( ))
				continue;
			if( !force )
				return false;
			Grow( g_vertices, chunk.num_vertices, true );
		}
		while(( index_place = g_indices.Alloc( chunk.num_indices )) == NO_PLACE )
		{
			if( make_room( ))
				continue;
			if( !force )
			{
				g_vertices.Free( vertex_place, chunk.num_vertices );
				return false;
			}
			Grow( g_indices, chunk.num_indices, false );
		}
		chunk.vertex_place = vertex_place;
		chunk.index_place = index_place;
		UploadVertices( chunk );
		UploadIndices( chunk );
		g_resident += chunk.Bytes();
		g_stats.loads++;
		return true;
	}

	float Distance( const Chunk &chunk, const Vector &point )
	{
		Vector delta;
		for( int a = 0; a < 3; ++a )
			delta[a] = Q_max( 0.0f, Q_max( chunk.mins[a] - point[a], point[a] - chunk.maxs[a] ));
		return delta.Length();
	}

	// never one of this frame, it may wait to be drawn
	bool DropOldest( double now, double keep, const Vector *keep_around )
	{
		Chunk *oldest = nullptr;
		for( Chunk &chunk : g_chunks )
		{
			if( !chunk.Resident() || chunk.last_frame == tr.realframecount || now - chunk.last_use < keep )
				continue;
			if( oldest && chunk.last_use >= oldest->last_use )
				continue;
			if( keep_around && Distance( chunk, *keep_around ) < STREAM_FAR )
				continue;
			oldest = &chunk;
		}
		if( oldest )
			Drop( *oldest );
		return oldest != nullptr;
	}

	void AddTime( double start )
	{
		g_stats.frame += ( Now() - start ) * 1000.0;
		g_stats.slowest = Q_max( g_stats.slowest, g_stats.frame );
	}

	size_t StorageSize( void )
	{
		return g_streaming ? g_vertices.Size() * sizeof( GpuVertex ) + g_indices.Size() * sizeof( uint32_t ) : g_total;
	}

	void CreateStorage( void )
	{
		g_budget = Budget();
		g_streaming = g_budget && g_budget < g_total;
		for( Chunk &chunk : g_chunks )
			chunk.vertex_place = chunk.index_place = NO_PLACE;

		if( g_streaming )
		{
			const double share = double( g_budget ) / g_total;
			g_vertices.Reset( uint32_t( g_scene->vertices.size() * share ));
			g_indices.Reset( uint32_t( g_scene->indices.size() * share ));
			SetStorage( g_scene->vbo, g_vertices.Size() * sizeof( GpuVertex ), NULL );
			SetStorage( g_scene->ibo, g_indices.Size() * sizeof( uint32_t ), NULL );
			g_resident = 0;
		}
		else
		{
			std::vector<GpuVertex> packed;
			PackVertices( g_scene->vertices.data(), g_scene->vertices.size(), packed );
			SetStorage( g_scene->vbo, packed.size() * sizeof( GpuVertex ), packed.data( ));
			SetStorage( g_scene->ibo, g_scene->indices.size() * sizeof( uint32_t ), g_scene->indices.data( ));
			g_resident = g_total;
		}
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, 0 );
	}
}

void Pxwm_GeometryArrange( std::vector<world_scene_surface_t> &surfaces, std::vector<uint32_t> &indices, std::vector<world_vertex_t> &vertices )
{
	// static world first, then by columns of the grid; the order within them is kept
	auto key = []( const world_scene_surface_t &surface )
	{
		const float grid = CHUNK_SIZE * 0.5f;
		return std::make_tuple( surface.submodel, std::floor( surface.center.x / grid ), std::floor( surface.center.y / grid ), std::floor( surface.center.z / grid ));
	};
	std::stable_sort( surfaces.begin(), surfaces.end(), [&key]( const world_scene_surface_t &a, const world_scene_surface_t &b ) { return key( a ) < key( b ); });

	std::vector<uint32_t> sorted;
	sorted.reserve( indices.size( ));
	for( world_scene_surface_t &surface : surfaces )
	{
		const auto begin = indices.begin() + surface.first_index;
		surface.first_index = uint32_t( sorted.size( ));
		sorted.insert( sorted.end(), begin, begin + surface.index_count );
	}
	indices = std::move( sorted );

	std::vector<world_vertex_t> arranged;
	std::vector<uint32_t> place( vertices.size(), 0 ), owner( vertices.size(), 0 );
	arranged.reserve( vertices.size( ));

	uint32_t number = 0;
	for( const world_scene_surface_t &surface : surfaces )
	{
		number++;
		for( uint32_t i = surface.first_index; i < surface.first_index + surface.index_count; ++i )
		{
			const uint32_t source = indices[i];
			if( owner[source] != number )
			{
				owner[source] = number;
				place[source] = uint32_t( arranged.size( ));
				arranged.push_back( vertices[source] );
			}
			indices[i] = place[source];
		}
	}
	vertices = std::move( arranged );
}

void Pxwm_GeometrySetAttribs( void )
{
	const struct { int index, count; GLenum type; GLboolean normalized; size_t offset; } attribs[] =
	{
		{ ATTR_INDEX_POSITION, 3, GL_FLOAT, GL_FALSE, offsetof( GpuVertex, position ) },
		{ ATTR_INDEX_TEXCOORD0, 2, GL_FLOAT, GL_FALSE, offsetof( GpuVertex, stcoord0 ) },
		{ ATTR_INDEX_TANGENT, 3, GL_SHORT, GL_TRUE, offsetof( GpuVertex, tangent ) },
		{ ATTR_INDEX_BINORMAL, 3, GL_SHORT, GL_TRUE, offsetof( GpuVertex, binormal ) },
		{ ATTR_INDEX_NORMAL, 3, GL_SHORT, GL_TRUE, offsetof( GpuVertex, normal ) },
		{ ATTR_INDEX_TEXCOORD1, 4, GL_UNSIGNED_SHORT, GL_TRUE, offsetof( GpuVertex, lmcoord0 ) },
		{ ATTR_INDEX_TEXCOORD2, 4, GL_UNSIGNED_SHORT, GL_TRUE, offsetof( GpuVertex, lmcoord1 ) },
		{ ATTR_INDEX_LIGHT_STYLES, 4, GL_UNSIGNED_BYTE, GL_FALSE, offsetof( GpuVertex, styles ) },
	};

	for( const auto &attrib : attribs )
	{
		pglVertexAttribPointerARB( attrib.index, attrib.count, attrib.type, attrib.normalized, sizeof( GpuVertex ),
			reinterpret_cast<const void *>( attrib.offset ));
		pglEnableVertexAttribArrayARB( attrib.index );
	}
}

void Pxwm_GeometryInit( world_scene_t &scene )
{
	Pxwm_GeometryFree();
	g_scene = &scene;

	int submodel = 0;
	uint32_t next_vertex = 0;
	for( const world_scene_surface_t &surface : scene.surfaces )
	{
		uint32_t end = next_vertex;
		for( uint32_t i = 0; i < surface.index_count; ++i )
			end = Q_max( end, scene.indices[surface.first_index + i] + 1 );
		const uint32_t count = end - next_vertex;

		bool split = g_chunks.empty() || surface.submodel != submodel || g_chunks.back().num_vertices + count > CHUNK_VERTICES;
		for( int a = 0; a < 3 && !split; ++a )
		{
			const Chunk &chunk = g_chunks.back();
			split = Q_max( chunk.maxs[a], surface.bounds_max[a] ) - Q_min( chunk.mins[a], surface.bounds_min[a] ) > CHUNK_SIZE;
		}
		if( split )
		{
			Chunk chunk;
			chunk.first_vertex = next_vertex;
			chunk.first_index = surface.first_index;
			ClearBounds( chunk.mins, chunk.maxs );
			g_chunks.push_back( chunk );
			submodel = surface.submodel;
		}

		Chunk &chunk = g_chunks.back();
		chunk.num_vertices += count;
		chunk.num_indices += surface.index_count;
		AddPointToBounds( surface.bounds_min, chunk.mins, chunk.maxs );
		AddPointToBounds( surface.bounds_max, chunk.mins, chunk.maxs );
		g_surface_chunk.push_back( uint32_t( g_chunks.size() - 1 ));
		next_vertex = end;
	}
	for( const Chunk &chunk : g_chunks )
		g_total += chunk.Bytes();
	CreateStorage();
}

void Pxwm_GeometryFree( void )
{
	g_scene = nullptr;
	g_chunks.clear();
	g_surface_chunk.clear();
	g_stats = StreamStats();
	g_streaming = false;
	g_budget = g_total = g_resident = 0;
	g_ahead = 0.0;
	g_frame = -1;
}

void Pxwm_GeometryFrame( void )
{
	if( !g_scene || g_frame == tr.realframecount )
		return;
	g_frame = tr.realframecount;
	g_stats.frame = 0.0;
	if( g_budget != Budget( ))
		CreateStorage();
	if( !g_streaming )
		return;

	const double now = Now();
	if( StorageSize() > g_budget && now - g_shrink > STREAM_SHRINK )
	{
		size_t used = 0;
		for( const Chunk &chunk : g_chunks )
			used += ( chunk.Resident() && now - chunk.last_use < STREAM_KEEP ) ? chunk.Bytes() : 0;
		if( used < g_budget / 2 )
			CreateStorage();
		g_shrink = now;
	}

	if( now < g_ahead )
		return;

	// the nearest ones first
	static std::vector<std::pair<float, uint32_t>> missing;
	missing.clear();
	for( size_t i = 0; i < g_chunks.size(); ++i )
	{
		if( g_chunks[i].Resident( ))
			continue;
		const float distance = Distance( g_chunks[i], tr.cached_vieworigin );
		if( distance < STREAM_NEAR )
			missing.emplace_back( distance, uint32_t( i ));
	}
	if( missing.empty( ))
	{
		g_ahead = now + STREAM_PAUSE;
		return;
	}
	std::sort( missing.begin(), missing.end( ));

	const double start = Now();
	size_t bytes = 0;
	for( const auto &entry : missing )
	{
		Chunk &chunk = g_chunks[entry.second];
		if( bytes >= STREAM_FRAME_BYTES )
			break;
		if( !Load( chunk, now, false, &tr.cached_vieworigin ))
		{
			g_ahead = now + STREAM_PAUSE;
			break;
		}
		chunk.last_use = now;
		chunk.last_frame = g_frame;
		bytes += chunk.Bytes();
	}
	pglBindBufferARB( GL_ARRAY_BUFFER_ARB, 0 );
	AddTime( start );
}

uint32_t Pxwm_GeometryUse( const world_scene_surface_t &surface )
{
	if( !g_streaming )
		return surface.first_index;

	Chunk &chunk = g_chunks[g_surface_chunk[&surface - g_scene->surfaces.data()]];
	if( chunk.last_frame != tr.realframecount || !chunk.Resident( ))
	{
		const double now = Now();
		if( !chunk.Resident( ))
		{
			Load( chunk, now, true, nullptr );
			pglBindBufferARB( GL_ARRAY_BUFFER_ARB, 0 );
			g_stats.late_loads++;
			AddTime( now );
		}
		chunk.last_use = now;
		chunk.last_frame = tr.realframecount;
	}
	return surface.first_index - chunk.first_index + chunk.index_place;
}

void Pxwm_GeometryInfo_f( void )
{
	const double mb = 1.0 / ( 1024.0 * 1024.0 );
	const size_t resident = std::count_if( g_chunks.begin(), g_chunks.end(), []( const Chunk &chunk ) { return chunk.Resident(); });

	Msg( "geometry chunks: %zu of %zu loaded, %.1f of %.1f MB, buffers %.1f MB, budget %g MB\n", g_streaming ? resident : g_chunks.size(),
		g_chunks.size(), g_resident * mb, g_total * mb, StorageSize() * mb, r_geometry_budget->value );
	Msg( "since the last call: %i loads (%i when drawn), %i dropped, buffers grown %i times, slowest frame %.2f ms\n",
		g_stats.loads, g_stats.late_loads, g_stats.drops, g_stats.grown, g_stats.slowest );
	g_stats = StreamStats();
}
