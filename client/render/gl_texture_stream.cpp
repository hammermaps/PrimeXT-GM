/*
gl_texture_stream.cpp - keeps only the needed mip levels of large textures in video memory
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The file system and the image loader of the engine may only be used by the main
thread. So the mip levels are written once to cache/textures, a file for each
image with the largest level first. A thread reads the end of these files, from
the needed level on, and the main thread uploads it.
*/
#include "gl_texture_stream.h"
#include "gl_common.h"
#include "const.h"
#include "com_model.h"
#include "ref_params.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include <stringlib.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
	constexpr int STREAM_KEEP_SIZE = 128;		// this size is always loaded
	constexpr double STREAM_KEEP_TIME = 2.0;	// seconds without use before a texture may shrink
	constexpr double STREAM_WINDOW = 1.0;		// the finest wanted level is kept for one to two of these
	constexpr double STREAM_INTERVAL = 0.1;		// seconds between two decisions
	constexpr double STREAM_UPLOAD_TIME = 2.0;	// ms in each frame
	constexpr size_t STREAM_IN_FLIGHT = 64 * 1024 * 1024;
	constexpr int STREAM_WARM_FRAMES = 4;		// after loading the map everything is loaded at once
	constexpr int STREAM_NO_LEVEL = 32;

	struct CacheHeader
	{
		char		ident[4];
		uint32_t	version;
		uint64_t	hash;
		uint32_t	format, width, height, levels;
		uint64_t	size;
	};

	struct StreamTexture
	{
		TextureHandle	texture;
		std::string	path;
		int		width = 0, height = 0;
		int		levels = 0;
		int		smallest = 0;		// level that is always loaded
		int		resident = 0;
		int		pending = -1;
		int		want = STREAM_NO_LEVEL;	// of this window
		int		last_want = STREAM_NO_LEVEL;
		double		last_use = -1000.0;
		GLenum		format = 0;
		bool		compressed = false;
		bool		broken = false;
		std::vector<size_t> offsets;		// of the levels and the end

		size_t Bytes( int level ) const { return offsets[levels] - offsets[level]; }
		int Wanted( void ) const { return Q_min( Q_min( want, last_want ), smallest ); }
	};

	struct Request
	{
		size_t		index = 0;
		int		level = 0;
		std::string	path;
		size_t		offset = 0, size = 0;
		std::vector<byte> data;			// empty if reading failed
	};

	struct Loader
	{
		std::mutex		mutex;
		std::condition_variable	wake;
		std::deque<Request>	requests, results;
		bool			quit = false;
		std::thread		thread;
	};

	struct StreamStats
	{
		int	loads = 0, drops = 0, written = 0;
		size_t	bytes = 0;
		double	slowest = 0.0;
	};

	std::vector<StreamTexture> g_textures;
	std::vector<int> g_index;	// by texture number, -1 is not streamed
	Loader *g_loader = nullptr;
	StreamStats g_stats;
	size_t g_resident = 0;		// bytes in video memory
	size_t g_in_flight = 0;
	size_t g_growth = 0;		// bytes that the running requests add
	int g_bias = 0;
	int g_warm = 0;
	int g_frame = -1;
	double g_window = 0.0, g_decision = 0.0;

	double Now( void )
	{
		using namespace std::chrono;
		return duration<double>( steady_clock::now().time_since_epoch( )).count();
	}

	size_t Budget( void )
	{
		return size_t( Q_max( 0.0f, r_texture_budget->value )) * 1024 * 1024;
	}

	uint64_t Hash( const byte *data, size_t size )
	{
		uint64_t hash = 0x9E3779B97F4A7C15ull ^ size;
		size_t i = 0;
		for( ; i + 8 <= size; i += 8 )
		{
			uint64_t word;
			memcpy( &word, data + i, 8 );
			hash = ( hash ^ word ) * 0xD6E8FEB86659FD93ull;
			hash ^= hash >> 32;
		}
		for( ; i < size; ++i )
			hash = ( hash ^ data[i] ) * 0x100000001B3ull;
		return hash ^ ( hash >> 29 );
	}

	bool ReadFile( Request &request )
	{
		FILE *file = fopen( request.path.c_str(), "rb" );
		if( !file )
			return false;
		request.data.resize( request.size );
		const bool ok = fseek( file, long( sizeof( CacheHeader ) + request.offset ), SEEK_SET ) == 0
			&& fread( request.data.data(), 1, request.size, file ) == request.size;
		fclose( file );
		if( !ok )
			request.data.clear();
		return ok;
	}

	void LoaderThread( Loader *loader )
	{
		std::unique_lock<std::mutex> lock( loader->mutex );
		while( true )
		{
			loader->wake.wait( lock, [loader]() { return loader->quit || !loader->requests.empty(); });
			if( loader->quit )
				return;
			Request request = std::move( loader->requests.front( ));
			loader->requests.pop_front();
			lock.unlock();
			ReadFile( request );
			lock.lock();
			loader->results.push_back( std::move( request ));
		}
	}

	bool IsCached( const std::string &path, const CacheHeader &header )
	{
		FILE *file = fopen( path.c_str(), "rb" );
		if( !file )
			return false;
		CacheHeader stored;
		const bool ok = fread( &stored, sizeof( stored ), 1, file ) == 1 && !memcmp( &stored, &header, sizeof( stored ))
			&& fseek( file, 0, SEEK_END ) == 0 && size_t( ftell( file )) == sizeof( stored ) + header.size;
		fclose( file );
		return ok;
	}

	bool WriteCache( const std::string &path, const CacheHeader &header, const std::vector<byte> &data )
	{
		const std::string temp = path + ".tmp";
		FILE *file = fopen( temp.c_str(), "wb" );
		if( !file )
			return false;
		bool ok = fwrite( &header, sizeof( header ), 1, file ) == 1 && fwrite( data.data(), 1, data.size(), file ) == data.size();
		ok = fclose( file ) == 0 && ok;
		std::error_code error;
		if( ok )
			std::filesystem::rename( temp, path, error );
		if( !ok || error )
			std::filesystem::remove( temp, error );
		return ok && IsCached( path, header );
	}

	// data starts with the given level
	void SetImage( StreamTexture &tex, int level, const byte *data )
	{
		GL_Bind( GL_TEXTURE0, tex.texture );
		pglTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, tex.levels - level - 1 );
		for( int i = level; i < tex.levels; ++i )
		{
			const int width = Q_max( 1, tex.width >> i );
			const int height = Q_max( 1, tex.height >> i );
			const size_t size = tex.offsets[i + 1] - tex.offsets[i];

			if( tex.compressed )
				pglCompressedTexImage2DARB( GL_TEXTURE_2D, i - level, tex.format, width, height, 0, GLsizei( size ), data );
			else
			{
				// separate calls, see gl_pxwm_stream.cpp
				pglTexImage2D( GL_TEXTURE_2D, i - level, tex.format, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
				pglTexSubImage2D( GL_TEXTURE_2D, i - level, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, data );
			}
			data += size;
		}
		g_resident -= tex.Bytes( tex.resident );
		tex.resident = level;
		g_resident += tex.Bytes( level );
	}

	void Finish( Request &request )
	{
		StreamTexture &tex = g_textures[request.index];
		const bool finer = request.level < tex.resident;

		g_in_flight -= request.size;
		if( finer )
			g_growth -= tex.Bytes( request.level ) - tex.Bytes( tex.resident );
		tex.pending = -1;
		if( request.data.empty( ))
		{
			if( !tex.broken )
				ALERT( at_error, "texture streaming: can't read %s, load the map again\n", request.path.c_str( ));
			tex.broken = true;
			return;
		}
		SetImage( tex, request.level, request.data.data( ));
		finer ? g_stats.loads++ : g_stats.drops++;
		g_stats.bytes += request.size;
	}

	void Start( size_t index, int level, bool wait )
	{
		StreamTexture &tex = g_textures[index];
		Request request;
		request.index = index;
		request.level = level;
		request.path = tex.path;
		request.offset = tex.offsets[level];
		request.size = tex.Bytes( level );

		tex.pending = level;
		g_in_flight += request.size;
		if( level < tex.resident )
			g_growth += tex.Bytes( level ) - tex.Bytes( tex.resident );

		if( wait )
		{
			ReadFile( request );
			Finish( request );
			return;
		}
		{
			std::lock_guard<std::mutex> lock( g_loader->mutex );
			g_loader->requests.push_back( std::move( request ));
		}
		g_loader->wake.notify_one();
	}

	void Upload( void )
	{
		const double start = Now();
		double time = 0.0;
		while( time < STREAM_UPLOAD_TIME )
		{
			Request request;
			{
				std::lock_guard<std::mutex> lock( g_loader->mutex );
				if( g_loader->results.empty( ))
					break;
				request = std::move( g_loader->results.front( ));
				g_loader->results.pop_front();
			}
			Finish( request );
			time = ( Now() - start ) * 1000.0;
		}
		g_stats.slowest = Q_max( g_stats.slowest, time );
	}

	void Decide( double now, bool wait )
	{
		static std::vector<int> target;
		static std::vector<size_t> order;
		const size_t budget = Budget();
		size_t total = 0;

		target.resize( g_textures.size( ));
		order.clear();
		for( size_t i = 0; i < g_textures.size(); ++i )
		{
			const StreamTexture &tex = g_textures[i];
			const bool used = now - tex.last_use < STREAM_KEEP_TIME;
			target[i] = !budget ? 0 : used ? Q_min( tex.resident, tex.Wanted( )) : tex.resident;
			total += tex.Bytes( target[i] );
			if( !used && target[i] < tex.smallest )
				order.push_back( i );
		}

		g_bias = 0;
		if( budget && total > budget )
		{
			// first what isn't seen anymore, the longest time ago first
			std::sort( order.begin(), order.end(), []( size_t a, size_t b ) { return g_textures[a].last_use < g_textures[b].last_use; });
			for( size_t i : order )
			{
				if( total <= budget )
					break;
				total -= g_textures[i].Bytes( target[i] ) - g_textures[i].Bytes( g_textures[i].smallest );
				target[i] = g_textures[i].smallest;
			}

			// then what is finer than needed, at last everything becomes less sharp
			for( int bias = 0; total > budget && bias < 8; ++bias )
			{
				g_bias = bias;
				total = 0;
				for( size_t i = 0; i < g_textures.size(); ++i )
				{
					const StreamTexture &tex = g_textures[i];
					if( now - tex.last_use < STREAM_KEEP_TIME )
						target[i] = Q_min( tex.Wanted() + bias, tex.smallest );
					total += tex.Bytes( target[i] );
				}
			}
		}

		// make room first, then the textures that miss the most
		order.clear();
		for( size_t i = 0; i < g_textures.size(); ++i )
		{
			const StreamTexture &tex = g_textures[i];
			if( target[i] != tex.resident && tex.pending < 0 && !tex.broken )
				order.push_back( i );
		}
		std::sort( order.begin(), order.end(), []( size_t a, size_t b )
		{
			return g_textures[a].resident - target[a] < g_textures[b].resident - target[b];
		});
		auto finer = std::find_if( order.begin(), order.end(), []( size_t i ) { return target[i] < g_textures[i].resident; });
		std::reverse( finer, order.end( ));

		for( size_t i : order )
		{
			const StreamTexture &tex = g_textures[i];
			const size_t bytes = tex.Bytes( target[i] );
			if( !wait && g_in_flight && g_in_flight + bytes > STREAM_IN_FLIGHT )
				break;
			if( budget && target[i] < tex.resident && g_resident + g_growth + bytes - tex.Bytes( tex.resident ) > budget )
				continue;
			Start( i, target[i], wait );
		}
	}

	void UseTexture( TextureHandle texture, float density, double now )
	{
		const size_t number = size_t( texture.ToInt( ));
		if( number >= g_index.size() || g_index[number] < 0 )
			return;

		StreamTexture &tex = g_textures[g_index[number]];
		const float texels = density * sqrtf( float( tex.width ) * float( tex.height ));
		// rounded towards the finer level
		const int level = texels > 1.0f ? int( log2f( texels )) : 0;
		tex.want = Q_min( tex.want, level );
		tex.last_use = now;
	}
}

void TexStream_Add( TextureHandle texture )
{
	if( !Budget() || !texture.Initialized() || texture.GetGlTarget() != GL_TEXTURE_2D )
		return;
	if( Q_max( texture.GetWidth(), texture.GetHeight( )) < STREAM_KEEP_SIZE * 2 )
		return;
	const size_t number = size_t( texture.ToInt( ));
	if( number < g_index.size() && g_index[number] >= 0 )
		return;

	StreamTexture tex;
	GLint value = 0;
	tex.texture = texture;
	GL_Bind( GL_TEXTURE0, texture );
	pglGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &tex.width );
	pglGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &tex.height );
	pglGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &value );
	tex.format = GLenum( value );
	value = 0;
	pglGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_COMPRESSED_ARB, &value );
	tex.compressed = value != 0;
	if( tex.compressed && ( !pglGetCompressedTexImage || !pglCompressedTexImage2DARB ))
		return;
	if( !tex.compressed )
	{
		value = 0;
		pglGetTexLevelParameteriv( GL_TEXTURE_2D, 0, GL_TEXTURE_RED_SIZE, &value );
		if( value < 1 || value > 8 )
			return; // floating point and others
	}

	const int count = 1 + int( log2f( float( Q_max( tex.width, tex.height ))));
	size_t size = 0;
	for( int i = 0; i < count; ++i )
	{
		GLint width = 0, bytes = 0;
		pglGetTexLevelParameteriv( GL_TEXTURE_2D, i, GL_TEXTURE_WIDTH, &width );
		if( width != Q_max( 1, tex.width >> i ))
			break;
		if( tex.compressed )
			pglGetTexLevelParameteriv( GL_TEXTURE_2D, i, GL_TEXTURE_COMPRESSED_IMAGE_SIZE_ARB, &bytes );
		else bytes = width * Q_max( 1, tex.height >> i ) * 4;
		tex.offsets.push_back( size );
		size += bytes;
		tex.levels++;
	}
	tex.offsets.push_back( size );
	while( tex.smallest < tex.levels && Q_max( tex.width, tex.height ) >> tex.smallest > STREAM_KEEP_SIZE )
		tex.smallest++;
	if( tex.smallest >= tex.levels )
		return; // has no small levels

	std::vector<byte> data( size );
	for( int i = 0; i < tex.levels; ++i )
	{
		if( tex.compressed )
			pglGetCompressedTexImage( GL_TEXTURE_2D, i, &data[tex.offsets[i]] );
		else pglGetTexImage( GL_TEXTURE_2D, i, GL_RGBA, GL_UNSIGNED_BYTE, &data[tex.offsets[i]] );
	}

	CacheHeader header = {};
	memcpy( header.ident, "PXTC", 4 );
	header.version = 1;
	header.hash = Hash( data.data(), data.size( ));
	header.format = tex.format;
	header.width = tex.width;
	header.height = tex.height;
	header.levels = tex.levels;
	header.size = size;

	const std::string folder = std::string( gEngfuncs.pfnGetGameDirectory( )) + "/cache/textures";
	char name[64];
	Q_snprintf( name, sizeof( name ), "/%08x%08x.pxtc", unsigned( header.hash >> 32 ), unsigned( header.hash ));
	tex.path = folder + name;
	if( !IsCached( tex.path, header ))
	{
		std::error_code error;
		std::filesystem::create_directories( folder, error );
		if( !WriteCache( tex.path, header, data ))
		{
			ALERT( at_error, "texture streaming: can't write %s\n", tex.path.c_str( ));
			return; // stays completely loaded
		}
		g_stats.written++;
	}

	if( !g_loader )
	{
		g_loader = new Loader;
		g_loader->thread = std::thread( LoaderThread, g_loader );
		g_warm = STREAM_WARM_FRAMES;
	}
	g_resident += size;
	SetImage( tex, tex.smallest, &data[tex.offsets[tex.smallest]] );
	if( number >= g_index.size( ))
		g_index.resize( number + 1, -1 );
	g_index[number] = int( g_textures.size( ));
	g_textures.push_back( std::move( tex ));
}

void TexStream_Free( void )
{
	if( g_loader )
	{
		{
			std::lock_guard<std::mutex> lock( g_loader->mutex );
			g_loader->quit = true;
		}
		g_loader->wake.notify_one();
		g_loader->thread.join();
		delete g_loader;
		g_loader = nullptr;
	}
	g_textures.clear();
	g_index.clear();
	g_stats = StreamStats();
	g_resident = g_in_flight = g_growth = 0;
	g_bias = g_warm = 0;
	g_frame = -1;
}

void TexStream_Frame( void )
{
	if( g_textures.empty() || g_frame == tr.realframecount )
		return;
	g_frame = tr.realframecount;

	const double now = Now();
	Upload();

	// the wanted levels come from the frames before
	const bool warm = g_warm > 0 && std::any_of( g_textures.begin(), g_textures.end(), []( const StreamTexture &tex ) { return tex.last_use > 0.0; });
	if( warm || now - g_decision >= STREAM_INTERVAL )
	{
		Decide( now, warm );
		g_decision = now;
		if( warm )
			g_warm--;
	}
	if( now - g_window >= STREAM_WINDOW )
	{
		for( StreamTexture &tex : g_textures )
		{
			tex.last_want = tex.want;
			tex.want = STREAM_NO_LEVEL;
		}
		g_window = now;
	}
}

void TexStream_Use( const mbrushmaterial_t &material, float density, const Vector &absmin, const Vector &absmax )
{
	if( g_textures.empty( ))
		return;

	Vector delta;
	for( int a = 0; a < 3; ++a )
		delta[a] = Q_max( 0.0f, Q_max( absmin[a] - RI->view.origin[a], RI->view.origin[a] - absmax[a] ));
	const float distance = Q_max( delta.Length(), 8.0f );
	const float pixels = RI->view.port[3] * 0.5f / ( tanf( DEG2RAD( RI->view.fov_y ) * 0.5f ) * distance );
	const double now = Now();

	density /= Q_max( pixels, 1e-6f );
	UseTexture( material.gl_diffuse_id, density, now );
	UseTexture( material.gl_normalmap_id, density, now );
	UseTexture( material.gl_specular_id, density, now );
	UseTexture( material.gl_heightmap_id, density, now );
	UseTexture( material.gl_glowmap_id, density, now );
}

void TexStream_Info_f( void )
{
	const double mb = 1.0 / ( 1024.0 * 1024.0 );
	const double now = Now();
	size_t all = 0;
	int used = 0, coarse = 0;

	for( const StreamTexture &tex : g_textures )
	{
		all += tex.Bytes( 0 );
		if( now - tex.last_use >= STREAM_KEEP_TIME )
			continue;
		used++;
		if( tex.resident > tex.Wanted( ))
			coarse++;
	}
	Msg( "streamed textures: %zu, %i in use, %i of them not sharp yet, %.1f of %.1f MB, budget %.0f MB, bias %i\n",
		g_textures.size(), used, coarse, g_resident * mb, all * mb, r_texture_budget->value, g_bias );
	Msg( "since the last call: %i loads, %i dropped, %.1f MB read, slowest frame %.2f ms, %i cache files written\n",
		g_stats.loads, g_stats.drops, g_stats.bytes * mb, g_stats.slowest, g_stats.written );
	g_stats = StreamStats();
}
