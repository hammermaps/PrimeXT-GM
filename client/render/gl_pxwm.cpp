/*
gl_pxwm.cpp - client world rendering for PXWM maps
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

This is the first client-renderer slice for the PXWM world format. It builds a
static VBO from the validated GEOM chunks, resolves material textures from the
map's WAD list (with the standard Half-Life dev WADs as a fallback), and binds
LMAP pages through the existing engine texture API. BSP30 world loading is not
touched; PXWM data only enters this path when model_t::type == mod_pxwm.
*/

#include "gl_common.h"
#include "gl_local.h"
#include "gl_pxwm.h"
#include "gl_cubemap.h"
#include "gl_world.h"
#include "gl_shader.h"
#include "gl_export.h"
#include "texture_handle.h"
#include "render_api/renderer_callbacks.h"
#include "worldformat/pxwm.h"
#include "spherical_harmonics.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace
{
	struct PxwmVertex
	{
		float position[3];
		float normal[3];
		float uv[4]; // diffuse uv.xy + normalized lightmap uv.zw
	};

	struct PxwmBatch
	{
		TextureHandle diffuse;
		TextureHandle lightmap;
		uint64_t cell_id = 0;
		uint64_t owner_id = 0;
		uint32_t first_index = 0;
		uint32_t index_count = 0;
		bool is_water = false;
	};

	struct PxwmOwner
	{
		uint64_t id = 0;
		std::string model_name;
		double origin[3] = { 0, 0, 0 };
		float angles[3] = { 0, 0, 0 };
		bool has_batches = false;
	};

	struct PxwmWad
	{
		const unsigned char *data = nullptr;
		size_t size = 0;
	};

	struct PxwmState
	{
		bool loaded = false;
		bool has_sky = false;
		uint32_t program = 0;
		uint32_t vao = 0;
		uint32_t vbo = 0;
		uint32_t ibo = 0;
		TextureHandle white;
		std::vector<PxwmBatch> batches;
		std::vector<pxwm::Cell> cells;
		std::vector<pxwm::LightProbe> probes;
		std::unordered_map<uint64_t, PxwmOwner> owners;
		std::unordered_map<uint64_t, std::vector<uint64_t>> visibility;
		std::vector<TextureHandle> owned_textures;
		std::vector<const unsigned char *> raw_files;
	};

	static PxwmState g_pxwm;

	static bool StartsWithNoCase( const char *str, const char *prefix )
	{
		if( !str || !prefix ) return false;
		while( *prefix )
		{
			if( !*str ) return false;
			if( std::tolower( (unsigned char)*str ) != std::tolower( (unsigned char)*prefix ))
				return false;
			++str;
			++prefix;
		}
		return true;
	}

	static bool EqualsNoCase( const char *a, const char *b )
	{
		if( !a || !b ) return false;
		while( *a && *b )
		{
			if( std::tolower( (unsigned char)*a ) != std::tolower( (unsigned char)*b ))
				return false;
			++a;
			++b;
		}
		return *a == *b;
	}

	static std::string BaseName( std::string path )
	{
		size_t pos = path.find_last_of( "/\\" );
		if( pos != std::string::npos )
			path.erase( 0, pos + 1 );
		return path;
	}

	static uint32_t ReadLE32( const unsigned char *p )
	{
		return uint32_t( p[0] ) | ( uint32_t( p[1] ) << 8 ) | ( uint32_t( p[2] ) << 16 ) | ( uint32_t( p[3] ) << 24 );
	}

	static uint16_t ReadLE16( const unsigned char *p )
	{
		return uint16_t( p[0] ) | ( uint16_t( p[1] ) << 8 );
	}

	static void AddOwnedTexture( TextureHandle handle )
	{
		if( handle.Initialized() )
			g_pxwm.owned_textures.push_back( handle );
	}

	static void FreeOwnedTextures( void )
	{
		for( TextureHandle &tex : g_pxwm.owned_textures )
			FREE_TEXTURE( tex );
		g_pxwm.owned_textures.clear();
	}

	static void FreeRawFiles( void )
	{
		const renderer_client_api_t &api = Renderer_GetClientAPI();
		if( api.FreeFile )
		{
			for( const unsigned char *buf : g_pxwm.raw_files )
				api.FreeFile( buf );
		}
		g_pxwm.raw_files.clear();
	}

	static const unsigned char *LoadRawFile( const char *path, size_t *size )
	{
		const renderer_client_api_t &api = Renderer_GetClientAPI();
		if( !api.LoadFile )
			return nullptr;
		const unsigned char *buf = api.LoadFile( path, size );
		if( buf )
			g_pxwm.raw_files.push_back( buf );
		return buf;
	}

	static void CollectWadsFromWorld( const pxwm::World &world, std::vector<PxwmWad> &wads )
	{
		std::vector<std::string> names;

		for( const pxwm::Entity &ent : world.entities )
		{
			if( !EqualsNoCase( ent.classname.c_str(), "worldspawn" ))
				continue;
			for( const auto &kv : ent.keyvalues )
			{
				if( !EqualsNoCase( kv.first.c_str(), "wad" ))
					continue;
				std::string value = kv.second;
				size_t start = 0;
				while( start <= value.size() )
				{
					size_t semi = value.find( ';', start );
					std::string item = value.substr( start, semi == std::string::npos ? std::string::npos : semi - start );
					item = BaseName( item );
					while( !item.empty() && ( item.back() == ' ' || item.back() == '\t' ))
						item.pop_back();
					while( !item.empty() && ( item.front() == ' ' || item.front() == '\t' ))
						item.erase( item.begin() );
					if( !item.empty() )
						names.push_back( item );
					if( semi == std::string::npos )
						break;
					start = semi + 1;
				}
			}
		}

		// PXWM currently stores material references, not WAD archives. Always
		// retain the common PrimeXT/Half-Life archives as fallback candidates
		// because the exporter may keep only a partial worldspawn wad list.
		for( const char *fallback : { "develops.wad", "zhlt.wad", "halflife.wad" } )
		{
			bool present = false;
			for( const std::string &existing : names )
			{
				if( EqualsNoCase( existing.c_str(), fallback ))
				{
					present = true;
					break;
				}
			}
			if( !present )
				names.emplace_back( fallback );
		}

		for( const std::string &name : names )
		{
			size_t size = 0;
			const unsigned char *data = LoadRawFile( name.c_str(), &size );
			if( data && size >= 12 )
			{
				PxwmWad wad;
				wad.data = data;
				wad.size = size;
				wads.push_back( wad );
			}
		}
	}

	static bool ExtractWadTexture( const std::vector<PxwmWad> &wads, const std::string &wanted,
		int &width, int &height, std::vector<unsigned char> &rgba, bool &has_alpha )
	{
		for( const PxwmWad &wad : wads )
		{
			if( !wad.data || wad.size < 12 )
				continue;
			if( memcmp( wad.data, "WAD3", 4 ) != 0 )
				continue;
			const int32_t numlumps = int32_t( ReadLE32( wad.data + 4 ));
			const uint32_t infotableofs = ReadLE32( wad.data + 8 );
			if( numlumps <= 0 || infotableofs > wad.size )
				continue;
			for( int32_t i = 0; i < numlumps; ++i )
			{
				const size_t entry = size_t( infotableofs ) + size_t( i ) * 32;
				if( entry + 32 > wad.size )
					break;
				const uint32_t filepos = ReadLE32( wad.data + entry );
				const uint32_t disksize = ReadLE32( wad.data + entry + 4 );
				const int8_t type = int8_t( wad.data[entry + 12] );
				if( type != 67 ) // TYP_MIPTEX
					continue;
				char lump_name[17] = {};
				memcpy( lump_name, wad.data + entry + 16, 16 );
				for( int n = 0; n < 16 && lump_name[n]; ++n )
				{
					if( lump_name[n] == ' ' )
					{
						lump_name[n] = 0;
						break;
					}
				}
				if( !EqualsNoCase( lump_name, wanted.c_str() ))
					continue;
				if( size_t( filepos ) + disksize > wad.size || disksize < 40 )
					return false;
				const unsigned char *mip = wad.data + filepos;
				const int w = int( ReadLE32( mip + 16 ));
				const int h = int( ReadLE32( mip + 20 ));
				const uint32_t mip0 = ReadLE32( mip + 24 );
				if( w <= 0 || h <= 0 || w > 256 || h > 256 )
					return false;
				const size_t mip_size = size_t( w ) * size_t( h );
				const size_t all_mips = mip_size + mip_size / 4 + mip_size / 16 + mip_size / 64;
				if( size_t( mip0 ) + all_mips + 2 + 768 > disksize )
					return false;
				const unsigned char *pixels = mip + mip0;
				const unsigned char *palette = pixels + all_mips + 2;
				const int numcolors = int( ReadLE16( pixels + all_mips ));
				if( numcolors < 256 )
					return false;
				rgba.resize( mip_size * 4 );
				const bool transparent = lump_name[0] == '{';
				for( size_t px = 0; px < mip_size; ++px )
				{
					const unsigned char idx = pixels[px];
					rgba[px * 4 + 0] = palette[idx * 3 + 0];
					rgba[px * 4 + 1] = palette[idx * 3 + 1];
					rgba[px * 4 + 2] = palette[idx * 3 + 2];
					rgba[px * 4 + 3] = ( transparent && idx == 255 ) ? 0 : 255;
				}
				if( transparent )
				{
					// Index 255 usually maps to saturated blue in Half-Life
					// palettes. Leaving that RGB in alpha-zero texels causes
					// blue fringes under bilinear/mip filtering; flood the
					// transparent regions with the nearest opaque texel colour
					// while keeping alpha zero.
					std::vector<int> queue;
					std::vector<unsigned char> filled( mip_size, 0 );
					queue.reserve( mip_size );
					for( size_t px = 0; px < mip_size; ++px )
					{
						if( rgba[px * 4 + 3] != 0 )
						{
							filled[px] = 1;
							queue.push_back( int( px ));
						}
					}
					for( size_t head = 0; head < queue.size(); ++head )
					{
						const int px = queue[head];
						const int x = px % w;
						const int y = px / w;
						for( int dy = -1; dy <= 1; ++dy )
						{
							for( int dx = -1; dx <= 1; ++dx )
							{
								if( !dx && !dy )
									continue;
								const int nx = x + dx;
								const int ny = y + dy;
								if( nx < 0 || ny < 0 || nx >= w || ny >= h )
									continue;
								const int npx = ny * w + nx;
								if( filled[npx] )
									continue;
								filled[npx] = 1;
								rgba[npx * 4 + 0] = rgba[px * 4 + 0];
								rgba[npx * 4 + 1] = rgba[px * 4 + 1];
								rgba[npx * 4 + 2] = rgba[px * 4 + 2];
								queue.push_back( npx );
							}
						}
					}
				}
				width = w;
				height = h;
				has_alpha = transparent;
				return true;
			}
		}
		return false;
	}

	static TextureHandle LoadMaterialTexture( const std::vector<PxwmWad> &wads,
		const std::string &name, std::unordered_map<std::string, TextureHandle> &cache, uint32_t &serial )
	{
		if( name.empty() )
			return tr.defaultTexture;
		auto it = cache.find( name );
		if( it != cache.end() )
			return it->second;

		TextureHandle handle;
		int width = 0, height = 0;
		bool has_alpha = false;
		std::vector<unsigned char> rgba;
		if( ExtractWadTexture( wads, name, width, height, rgba, has_alpha ))
		{
			char texname[64];
			Q_snprintf( texname, sizeof( texname ), "*pxwmtex%u", serial++ );
			const int flags = has_alpha ? TF_HAS_ALPHA : 0;
			handle = CREATE_TEXTURE( texname, width, height, rgba.data(), flags );
			if( handle.Initialized() )
				AddOwnedTexture( handle );
		}
		if( !handle.Initialized() )
			handle = tr.defaultTexture;
		cache.emplace( name, handle );
		return handle;
	}

	static const pxwm::Cell *FindCell( const pxwm::World &world, uint64_t cell_id )
	{
		for( const pxwm::Cell &cell : world.cells )
			if( cell.id == cell_id )
				return &cell;
		return nullptr;
	}

	static const pxwm::LightmapBinding *FindLightmapBinding( const pxwm::World &world, uint64_t cell_id,
		uint32_t material_id, uint64_t owner_id )
	{
		const pxwm::LightmapBinding *fallback = nullptr;
		for( const pxwm::LightmapBinding &binding : world.lightmap_bindings )
		{
			if( binding.cell_id != cell_id )
				continue;
			if( binding.material_id != 0 && binding.material_id != material_id )
				continue;
			if( binding.owner_id != 0 && binding.owner_id != owner_id )
				continue;
			if( binding.material_id == material_id && binding.owner_id == owner_id )
				return &binding;
			if( !fallback )
				fallback = &binding;
		}
		return fallback;
	}

	static const pxwm::LightmapPage *FindLightmapPage( const pxwm::World &world, uint64_t cell_id, uint32_t page_index )
	{
		for( const pxwm::LightmapPage &page : world.lightmap_pages )
		{
			if( page.cell_id != cell_id || page.local_index != page_index )
				continue;
			if( page.width == 0 || page.height == 0 )
				return nullptr;
			if( page.format != pxwm::kLightmapFormatLdrRgb8 && page.format != pxwm::kLightmapFormatHdrRgb16f )
				return nullptr;
			const size_t bytes_per_pixel = page.format == pxwm::kLightmapFormatHdrRgb16f ? 6 : 3;
			if( page.data.size() != size_t( page.width ) * size_t( page.height ) * bytes_per_pixel )
				return nullptr;
			return &page;
		}
		return nullptr;
	}

	static TextureHandle CreateLightmapTexture( const pxwm::LightmapPage &page, uint32_t &serial )
	{
		const size_t pixels = size_t( page.width ) * size_t( page.height );
		char name[64];
		Q_snprintf( name, sizeof( name ), "*pxwmlm%u", serial++ );
		if( page.format == pxwm::kLightmapFormatHdrRgb16f )
		{
			// LMAP RGB16F: expand to RGBA16F for the engine texture uploader.
			std::vector<unsigned char> rgba16f( pixels * 8 );
			for( size_t i = 0; i < pixels; ++i )
			{
				const unsigned char *src = page.data.data() + i * 6;
				unsigned char *dst = rgba16f.data() + i * 8;
				dst[0] = src[0];
				dst[1] = src[1];
				dst[2] = src[2];
				dst[3] = src[3];
				dst[4] = src[4];
				dst[5] = src[5];
				dst[6] = 0x00;
				dst[7] = 0x3c; // binary16 1.0 alpha
			}
			const int flags = TF_CLAMP | TF_NOMIPMAP | TF_ARB_FLOAT | TF_ARB_16BIT | TF_HAS_ALPHA;
			TextureHandle handle = CREATE_TEXTURE( name, int( page.width ), int( page.height ), rgba16f.data(), flags );
			if( handle.Initialized() )
				AddOwnedTexture( handle );
			return handle;
		}
		std::vector<unsigned char> rgba( pixels * 4 );
		for( size_t i = 0; i < pixels; ++i )
		{
			rgba[i * 4 + 0] = page.data[i * 3 + 0];
			rgba[i * 4 + 1] = page.data[i * 3 + 1];
			rgba[i * 4 + 2] = page.data[i * 3 + 2];
			rgba[i * 4 + 3] = 255;
		}
		TextureHandle handle = CREATE_TEXTURE( name, int( page.width ), int( page.height ), rgba.data(), TF_CLAMP | TF_NOMIPMAP );
		if( handle.Initialized() )
			AddOwnedTexture( handle );
		else
			ALERT( at_error, "PXWM renderer: failed to create LDR LMAP texture %s (%ux%u)\n", name, page.width, page.height );
		return handle;
	}

	static void UploadBatches( const std::vector<PxwmVertex> &vertices, const std::vector<uint32_t> &indices )
	{
		pglGenVertexArrays( 1, &g_pxwm.vao );
		pglBindVertexArray( g_pxwm.vao );

		pglGenBuffersARB( 1, &g_pxwm.vbo );
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, g_pxwm.vbo );
		pglBufferDataARB( GL_ARRAY_BUFFER_ARB, GLsizeiptrARB( vertices.size() * sizeof( PxwmVertex )),
			vertices.empty() ? nullptr : vertices.data(), GL_STATIC_DRAW_ARB );

		pglGenBuffersARB( 1, &g_pxwm.ibo );
		pglBindBufferARB( GL_ELEMENT_ARRAY_BUFFER_ARB, g_pxwm.ibo );
		pglBufferDataARB( GL_ELEMENT_ARRAY_BUFFER_ARB, GLsizeiptrARB( indices.size() * sizeof( uint32_t )),
			indices.empty() ? nullptr : indices.data(), GL_STATIC_DRAW_ARB );

		pglVertexAttribPointerARB( ATTR_INDEX_POSITION, 3, GL_FLOAT, GL_FALSE, sizeof( PxwmVertex ),
			reinterpret_cast<const void *>( offsetof( PxwmVertex, position )));
		pglEnableVertexAttribArrayARB( ATTR_INDEX_POSITION );
		pglVertexAttribPointerARB( ATTR_INDEX_NORMAL, 3, GL_FLOAT, GL_FALSE, sizeof( PxwmVertex ),
			reinterpret_cast<const void *>( offsetof( PxwmVertex, normal )));
		pglEnableVertexAttribArrayARB( ATTR_INDEX_NORMAL );
		pglVertexAttribPointerARB( ATTR_INDEX_TEXCOORD0, 4, GL_FLOAT, GL_FALSE, sizeof( PxwmVertex ),
			reinterpret_cast<const void *>( offsetof( PxwmVertex, uv )));
		pglEnableVertexAttribArrayARB( ATTR_INDEX_TEXCOORD0 );

		pglBindVertexArray( 0 );
	}

	static CDynLight *FindNearestDynamicLight( void )
	{
		CDynLight *best = nullptr;

		if( !RI )
			return nullptr;

		for( int i = 0; i < MAX_DLIGHTS; ++i )
		{
			CDynLight *candidate = &tr.dlights[i];
			if( !candidate->Active() || candidate->radius <= 0.0f || candidate->type == LIGHT_DIRECTIONAL )
				continue;
			if( !best || ( candidate->origin - RI->view.origin ).LengthSqr() < ( best->origin - RI->view.origin ).LengthSqr())
				best = candidate;
		}
		return best;
	}

	static void BuildOwnerMatrix( const PxwmOwner &owner, const cl_entity_t *clent, float (&out)[16] )
	{
		Vector origin( float( owner.origin[0] ), float( owner.origin[1] ), float( owner.origin[2] ));
		Vector angles( owner.angles[0], owner.angles[1], owner.angles[2] );
		if( clent )
		{
			origin = clent->origin;
			angles = clent->angles;
		}
		matrix4x4 transform( origin, angles, 1.0f );
		transform.CopyToArray( out );
	}

	static void SetBatchUniforms( uint32_t program, const PxwmBatch &batch, const float *modelMatrix )
	{
		if( !program || program >= uint32_t( num_glsl_programs ))
			return;
		static const float identity[16] = {
			1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f
		};
		if( !modelMatrix )
			modelMatrix = identity;
		glsl_program_t *shader = &glsl_programs[program];
		for( int i = 0; i < shader->numUniforms; ++i )
		{
			uniform_t *u = &shader->uniforms[i];
			if( u->type == UT_MODELMATRIX )
				u->SetValue( modelMatrix );
			else if( u->type == UT_COLORMAP )
				u->SetValue( batch.diffuse.ToInt() );
			else if( u->type == UT_LIGHTMAP )
				u->SetValue( batch.lightmap.ToInt() );
			else if( u->type == UT_RENDERALPHA )
				u->SetValue( batch.is_water ? 0.5f : 1.0f );
			else if( u->type == UT_RENDERCOLOR )
			{
				if( batch.is_water )
					u->SetValue( 0.55f, 0.82f, 1.0f, 1.0f );
				else
					u->SetValue( 1.0f, 1.0f, 1.0f, 1.0f );
			}
			else if( u->type == UT_REFLECTSCALE )
				u->SetValue( batch.is_water ? 0.65f : 0.0f );
			else if( u->type == UT_VIEWORIGIN )
				u->SetValue( float( RI->view.origin[0] ), float( RI->view.origin[1] ), float( RI->view.origin[2] ));
			else if( u->type == UT_ENVMAP )
			{
				TextureHandle cube;
				if( ::world )
				{
					if( ::world->num_cubemaps > 0 && ::world->cubemaps[0].valid && ::world->cubemaps[0].texture.Initialized())
						cube = ::world->cubemaps[0].texture;
					else if( ::world->defaultCubemap.valid && ::world->defaultCubemap.texture.Initialized())
						cube = ::world->defaultCubemap.texture;
				}
				if( !cube.Initialized())
					cube = tr.whiteCubeTexture;
				u->SetValue( cube.ToInt());
			}
			else if( u->type == UT_LIGHTORIGIN )
			{
				CDynLight *pl = FindNearestDynamicLight();
				if( pl )
					u->SetValue( pl->origin.x, pl->origin.y, pl->origin.z, 1.0f / pl->radius );
				else
					u->SetValue( 0.0f, 0.0f, 0.0f, 0.0f );
			}
			else if( u->type == UT_LIGHTDIFFUSE )
			{
				CDynLight *pl = FindNearestDynamicLight();
				if( pl )
					u->SetValue( pl->color.x, pl->color.y, pl->color.z );
				else
					u->SetValue( 0.0f, 0.0f, 0.0f );
			}
		}
	}
}

void Pxwm_FreeWorld( void )
{
	if( g_pxwm.vao ) pglDeleteVertexArrays( 1, &g_pxwm.vao );
	if( g_pxwm.vbo ) pglDeleteBuffersARB( 1, &g_pxwm.vbo );
	if( g_pxwm.ibo ) pglDeleteBuffersARB( 1, &g_pxwm.ibo );
	g_pxwm.vao = g_pxwm.vbo = g_pxwm.ibo = 0;
	FreeOwnedTextures();
	FreeRawFiles();
	if( ::world )
	{
		Mod_FreeCubemaps();
		::world->num_cubemaps = 0;
		::world->loading_cubemaps = false;
		::world->build_default_cubemap = false;
	}
	g_pxwm.batches.clear();
	g_pxwm.cells.clear();
	g_pxwm.visibility.clear();
	g_pxwm.owners.clear();
	g_pxwm.white = TextureHandle::Null();
	g_pxwm.loaded = false;
	g_pxwm.has_sky = false;
}

void Pxwm_LoadWorld( model_t *mod )
{
	Pxwm_FreeWorld();
	if( !mod )
		return;

	size_t size = 0;
	const unsigned char *raw = LoadRawFile( mod->name, &size );
	if( !raw || size < 4 )
	{
		ALERT( at_console, "PXWM renderer: failed to read %s\n", mod->name );
		FreeRawFiles();
		return;
	}

	pxwm::World world;
	std::string error;
	if( !pxwm::ParseBytes( raw, size, world, error ))
	{
		ALERT( at_console, "PXWM renderer: parse failed for %s: %s\n", mod->name, error.c_str() );
		FreeRawFiles();
		return;
	}

	g_pxwm.cells = world.cells;
	g_pxwm.probes = world.light_probes;
	g_pxwm.visibility.clear();
	for( const pxwm::CellVisibility &cv : world.visibility )
		g_pxwm.visibility[cv.cell_id] = cv.visible_cells;

	// Entity-owned brush meshes are drawn with their entity's live model
	// matrix. Remember the PXWM entity id -> *N submodel mapping from ENT.
	g_pxwm.owners.clear();
	for( const pxwm::Entity &ent : world.entities )
	{
		if( ent.id == 0 )
			continue;
		PxwmOwner owner;
		owner.id = ent.id;
		owner.origin[0] = ent.origin[0];
		owner.origin[1] = ent.origin[1];
		owner.origin[2] = ent.origin[2];
		owner.angles[0] = ent.angles[0];
		owner.angles[1] = ent.angles[1];
		owner.angles[2] = ent.angles[2];
		for( const auto &kv : ent.keyvalues )
		{
			if( EqualsNoCase( kv.first.c_str(), "model" ) && !kv.second.empty())
			{
				owner.model_name = kv.second;
				break;
			}
		}
		g_pxwm.owners[ent.id] = owner;
	}

	if( ::world )
	{
		Q_strncpy( ::world->name, mod->name, sizeof( ::world->name ));
		::world->features = 0;
	}

	std::vector<PxwmWad> wads;
	CollectWadsFromWorld( world, wads );

	uint32_t serial = 1;
	std::unordered_map<std::string, TextureHandle> texture_cache;
	std::unordered_map<uint64_t, TextureHandle> lightmap_cache;

	g_pxwm.white = CREATE_TEXTURE( "*pxwmwhite", 1, 1, "\xff\xff\xff\xff", TF_NOMIPMAP | TF_CLAMP );
	if( g_pxwm.white.Initialized() )
		AddOwnedTexture( g_pxwm.white );
	else
		g_pxwm.white = tr.whiteTexture;

	std::vector<PxwmVertex> vertices;
	std::vector<uint32_t> indices;
	size_t page_lightmaps = 0;
	size_t white_lightmaps = 0;
	vertices.reserve( 1024 );
	indices.reserve( 2048 );

	for( const pxwm::Mesh &mesh : world.meshes )
	{
		// Entity-owned brush meshes are still rendered through the static
		// world batch until per-entity transforms are fed from the server.
		if( mesh.vertices.empty() || mesh.indices.empty() || mesh.submeshes.empty() )
			continue;
		const pxwm::Cell *cell = FindCell( world, mesh.cell_id );
		const double origin[3] = {
			cell ? double( cell->origin[0] ) : 0.0,
			cell ? double( cell->origin[1] ) : 0.0,
			cell ? double( cell->origin[2] ) : 0.0
		};

		bool owner_is_water = false;
		for( const pxwm::Entity &ent : world.entities )
		{
			if( ent.id == mesh.owner_id && EqualsNoCase( ent.classname.c_str(), "func_water" ))
			{
				owner_is_water = true;
				break;
			}
		}

		for( const pxwm::Submesh &sm : mesh.submeshes )
		{
			if( sm.index_count < 3 || size_t( sm.first_index ) + size_t( sm.index_count ) > mesh.indices.size() )
				continue;

			std::string material_name;
			for( const pxwm::Material &mat : world.materials )
			{
				if( mat.id == sm.material_id )
				{
					material_name = !mat.base_texture.empty() ? mat.base_texture : mat.name;
					break;
				}
			}
			if( EqualsNoCase( material_name.c_str(), "SKY" ) || StartsWithNoCase( material_name.c_str(), "SKY" ))
			{
				g_pxwm.has_sky = true;
				continue; // drawn as a skybox pass, not as a world texture
			}
			TextureHandle diffuse = LoadMaterialTexture( wads, material_name, texture_cache, serial );

			const pxwm::LightmapBinding *binding = FindLightmapBinding( world, mesh.cell_id, sm.material_id, mesh.owner_id );
			TextureHandle lightmap = g_pxwm.white;
			const pxwm::LightmapPage *page = nullptr;
			if( binding )
				page = FindLightmapPage( world, binding->cell_id, binding->page_index );
			if( page )
			{
				page_lightmaps++;
				const uint64_t cache_key = binding->cell_id ^ ( uint64_t( binding->page_index ) << 48 ) ^ ( uint64_t( page->width ) << 32 );
				auto lm_it = lightmap_cache.find( cache_key );
				if( lm_it == lightmap_cache.end() )
				{
					lightmap = CreateLightmapTexture( *page, serial );
					lightmap_cache.emplace( cache_key, lightmap );
				}
				else
				{
					lightmap = lm_it->second;
				}
			}

			const uint32_t base_vertex = uint32_t( vertices.size() );
			const uint32_t base_index = uint32_t( indices.size() );
			const float du = binding ? ( binding->uv_max[0] - binding->uv_min[0] ) : 0.0f;
			const float dv = binding ? ( binding->uv_max[1] - binding->uv_min[1] ) : 0.0f;
			// PXWM GEOM stores BSP-style texel-space UVs. OpenGL samples
			// normalized coordinates, so scale by the resolved diffuse size.
			const uint32_t tex_width = diffuse.Initialized() ? diffuse.GetWidth() : 0;
			const uint32_t tex_height = diffuse.Initialized() ? diffuse.GetHeight() : 0;
			const float inv_tex_width = tex_width ? 1.0f / float( tex_width ) : 1.0f;
			const float inv_tex_height = tex_height ? 1.0f / float( tex_height ) : 1.0f;

			for( const pxwm::Vertex &v : mesh.vertices )
			{
				PxwmVertex out = {};
				for( int a = 0; a < 3; ++a )
					out.position[a] = float( origin[a] + double( v.position[a] ));
				for( int a = 0; a < 3; ++a )
					out.normal[a] = v.normal[a];
				out.uv[0] = v.uv[0] * inv_tex_width;
				out.uv[1] = v.uv[1] * inv_tex_height;
				if( page && binding && std::fabs( du ) > 1e-20f && std::fabs( dv ) > 1e-20f )
				{
					out.uv[2] = ( v.uv[0] - binding->uv_min[0] ) / du;
					out.uv[3] = ( v.uv[1] - binding->uv_min[1] ) / dv;
				}
				vertices.push_back( out );
			}

			for( uint32_t k = 0; k < sm.index_count; ++k )
			{
				const uint32_t local = mesh.indices[size_t( sm.first_index ) + k];
				if( local >= mesh.vertices.size() )
				{
					indices.resize( base_index );
					continue;
				}
				indices.push_back( base_vertex + local );
			}

			PxwmBatch batch;
			batch.diffuse = diffuse;
			batch.lightmap = lightmap;
			if( !page )
			{
				white_lightmaps++;
				if( white_lightmaps <= 3 )
					ALERT( at_warning, "PXWM renderer: no LMAP page for cell %llu material %u owner %llu (binding=%p)\n",
						(unsigned long long)mesh.cell_id, sm.material_id, (unsigned long long)mesh.owner_id, (const void *)binding );
			}
			batch.cell_id = mesh.cell_id;
			batch.owner_id = mesh.owner_id;
			batch.first_index = base_index;
			batch.index_count = uint32_t( indices.size() ) - base_index;
			batch.is_water = owner_is_water && ( StartsWithNoCase( material_name.c_str(), "WATER" ) || material_name[0] == '!' || material_name[0] == '{' );
			if( batch.index_count >= 3 )
			{
				if( batch.owner_id != 0 )
				{
					auto owner_it = g_pxwm.owners.find( batch.owner_id );
					if( owner_it != g_pxwm.owners.end())
						owner_it->second.has_batches = true;
				}
				g_pxwm.batches.push_back( batch );
			}
		}
	}

	FreeRawFiles();
	if( vertices.empty() || indices.empty() || g_pxwm.batches.empty() )
	{
		ALERT( at_console, "PXWM renderer: %s has no static render geometry\n", mod->name );
		FreeOwnedTextures();
		return;
	}

	g_pxwm.program = GL_FindUberShader( "forward/pxwm", "" );
	UploadBatches( vertices, indices );
	g_pxwm.loaded = true;

	if( ::world )
	{
		if( g_pxwm.has_sky )
			SetBits( ::world->features, WORLD_HAS_SKYBOX );
		Mod_SetupPxwmCubemaps( world.cubemaps, g_pxwm.has_sky );
	}

	ALERT( at_console, "PXWM renderer: %s loaded (%u vertices, %u triangles, %u batches, %zu LMAP pages, %zu bindings, %zu page batches, %zu white batches)\n",
		mod->name, unsigned( vertices.size() ), unsigned( indices.size() / 3 ), unsigned( g_pxwm.batches.size()),
		world.lightmap_pages.size(), world.lightmap_bindings.size(), page_lightmaps, white_lightmaps );
}

bool Pxwm_HasLightProbes( void )
{
	return g_pxwm.loaded && !g_pxwm.probes.empty();
}

bool Pxwm_SampleLight( const Vector &point, mstudiolight_t *light )
{
	if( !light || !g_pxwm.loaded || g_pxwm.probes.empty() || g_pxwm.cells.empty() )
		return false;

	const pxwm::LightProbe *best = nullptr;
	double best_dist = 1e30;
	for( const pxwm::LightProbe &probe : g_pxwm.probes )
	{
		const pxwm::Cell *cell = nullptr;
		for( const pxwm::Cell &candidate : g_pxwm.cells )
		{
			if( candidate.id == probe.cell_id )
			{
				cell = &candidate;
				break;
			}
		}
		const double origin[3] = {
			cell ? double( cell->origin[0] ) : 0.0,
			cell ? double( cell->origin[1] ) : 0.0,
			cell ? double( cell->origin[2] ) : 0.0
		};
		const double dx = double( point[0] ) - ( origin[0] + double( probe.position[0] ));
		const double dy = double( point[1] ) - ( origin[1] + double( probe.position[1] ));
		const double dz = double( point[2] ) - ( origin[2] + double( probe.position[2] ));
		const double dist = dx * dx + dy * dy + dz * dz;
		if( cell && cell->id == probe.cell_id )
		{
			bool inside = true;
			for( int a = 0; a < 3; ++a )
			{
				if( double( point[a] ) < origin[a] + double( cell->local_min[a] ) ||
					double( point[a] ) > origin[a] + double( cell->local_max[a] ))
				{
					inside = false;
					break;
				}
			}
			if( inside )
			{
				best = &probe;
				best_dist = 0.0;
				break;
			}
		}
		if( !best || dist < best_dist )
		{
			best = &probe;
			best_dist = dist;
		}
	}
	if( !best )
		return false;

	SphericalHarmonics::RGB sh;
	for( int band = 0; band < 9; ++band )
		for( int channel = 0; channel < 3; ++channel )
			sh.c[band][channel] = best->sh[band][channel];

	static const float axes[6][3] = {
		{ 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f }
	};
	memset( light, 0, sizeof( *light ));
	light->diffuse = Vector( 1.0f, 1.0f, 1.0f );
	light->normal = Vector( 0.0f, 0.0f, 1.0f );
	light->ambientlight = 255;
	light->shadelight = 0;
	for( int side = 0; side < 6; ++side )
	{
		float irr[3] = { 0.0f, 0.0f, 0.0f };
		sh.Irradiance( axes[side], irr );
		for( int a = 0; a < 3; ++a )
		{
			const float lm = bound( 0.0f, irr[a], 1.0f );
			light->ambient[side][a] = 0.35f + lm * 0.65f;
		}
	}
	return true;
}

void Pxwm_SetupSkyView( void )
{
	if( !g_pxwm.loaded || !g_pxwm.has_sky )
		return;
	if( !tr.skyboxTextures[0].Initialized())
		return;
	for( int i = 0; i < 6; ++i )
	{
		RI->view.skyMins[0][i] = RI->view.skyMins[1][i] = -1.0f;
		RI->view.skyMaxs[0][i] = RI->view.skyMaxs[1][i] = 1.0f;
	}
	SetBits( RI->view.flags, RF_SKYVISIBLE );
}

void Pxwm_DrawWorld( void )
{
	if( !g_pxwm.loaded || !g_pxwm.vao || !g_pxwm.program )
		return;
	if( FBitSet( RI->params, RP_SKYVIEW ))
		return;
	if( g_pxwm.program >= uint32_t( num_glsl_programs ) || !glsl_programs[g_pxwm.program].initialized )
		return;

	GL_DepthRange( gldepthmin, gldepthmax );
	GL_DepthMask( GL_TRUE );
	GL_Blend( GL_FALSE );
	GL_AlphaTest( GL_FALSE );
	// GoldSrc BSP faces are wound clockwise when viewed from the front;
	// GL_FRONT therefore culls back-facing triangles (same as the BSP30
	// world path) instead of showing the back side of every brush.
	GL_Cull( GL_FRONT );
	GL_BindShader( &glsl_programs[g_pxwm.program] );
	pglBindVertexArray( g_pxwm.vao );

	const std::vector<uint64_t> *visible_cells = nullptr;
	if( !g_pxwm.cells.empty() && !g_pxwm.visibility.empty())
	{
		uint64_t camera_cell = 0;
		const Vector &view_origin = RI->view.origin;
		for( const pxwm::Cell &cell : g_pxwm.cells )
		{
			bool inside = true;
			for( int a = 0; a < 3; ++a )
			{
				const double lo = double( cell.origin[a] ) + double( cell.local_min[a] );
				const double hi = double( cell.origin[a] ) + double( cell.local_max[a] );
				if( double( view_origin[a] ) < lo || double( view_origin[a] ) > hi )
				{
					inside = false;
					break;
				}
			}
			if( inside )
			{
				camera_cell = cell.id;
				break;
			}
		}
		if( camera_cell != 0 )
		{
			auto it = g_pxwm.visibility.find( camera_cell );
			if( it != g_pxwm.visibility.end())
				visible_cells = &it->second;
		}
	}

	// VISI lists only horizontal cell connections, while brush geometry such
	// as water surfaces can sit in the vertical layer directly below the
	// camera's cell. Keep every z-layer for the visible x/y grid columns.
	std::vector<std::pair<int64_t, int64_t>> visible_columns;
	if( visible_cells )
	{
		for( uint64_t cell_id : *visible_cells )
		{
			for( const pxwm::Cell &cell : g_pxwm.cells )
			{
				if( cell.id == cell_id )
				{
					visible_columns.emplace_back( int64_t( cell.origin[0] ), int64_t( cell.origin[1] ));
					break;
				}
			}
		}
	}

	auto batch_visible = [&]( const PxwmBatch &batch ) -> bool
	{
		if( batch.owner_id != 0 )
			return true;
		if( !visible_cells || batch.cell_id == 0 || batch.cell_id == pxwm::kGlobalCellId )
			return true;
		if( std::find( visible_cells->begin(), visible_cells->end(), batch.cell_id ) != visible_cells->end())
			return true;
		for( const pxwm::Cell &cell : g_pxwm.cells )
		{
			if( cell.id != batch.cell_id )
				continue;
			for( const auto &column : visible_columns )
			{
				if( int64_t( cell.origin[0] ) == column.first && int64_t( cell.origin[1] ) == column.second )
					return true;
			}
			return false;
		}
		return true;
	};

	auto draw_batches = [&]( bool water, uint64_t owner_id, const float *modelMatrix )
	{
		for( const PxwmBatch &batch : g_pxwm.batches )
		{
			if( batch.owner_id != owner_id || batch.is_water != water || !batch_visible( batch ))
				continue;
			SetBatchUniforms( g_pxwm.program, batch, modelMatrix );
			pglDrawRangeElements( GL_TRIANGLES, batch.first_index, batch.first_index + batch.index_count - 1,
				GLsizei( batch.index_count ), GL_UNSIGNED_INT,
				reinterpret_cast<const void *>( uintptr_t( batch.first_index ) * sizeof( uint32_t )));
		}
	};

	const float identity[16] = {
		1.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	};

	// Snapshot client entity pointers by submodel name once per frame; the
	// draw passes for opaque/translucent owner batches reuse this map.
	std::unordered_map<std::string, const cl_entity_t *> client_models;
	for( int i = 1; ; ++i )
	{
		cl_entity_t *ent = GET_ENTITY( i );
		if( !ent )
			break;
		if( ent->model && ent->model->type == mod_pxwm )
			client_models[ent->model->name] = ent;
	}

	auto draw_owner_batches = [&]( bool water )
	{
		for( const auto &kv : g_pxwm.owners )
		{
			const PxwmOwner &owner = kv.second;
			if( !owner.has_batches )
				continue;
			const cl_entity_t *clent = nullptr;
			auto ent_it = client_models.find( owner.model_name );
			if( ent_it != client_models.end())
				clent = ent_it->second;
			float modelMatrix[16];
			BuildOwnerMatrix( owner, clent, modelMatrix );
			draw_batches( water, owner.id, modelMatrix );
		}
	};

	// World (owner_id 0) is static; owner batches use the live entity origin
	// and angles, so moving brush entities (doors, platforms, water) follow
	// the server without rebaking geometry.
	draw_batches( false, 0, identity );
	draw_owner_batches( false );
	GL_Blend( GL_TRUE );
	pglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	GL_DepthMask( GL_FALSE );
	draw_batches( true, 0, identity );
	draw_owner_batches( true );
	GL_DepthMask( GL_TRUE );
	GL_Blend( GL_FALSE );

	pglBindVertexArray( 0 );
	GL_BindShader( NULL );
	GL_Cull( GL_FRONT );
	GL_CleanupDrawState();
}
