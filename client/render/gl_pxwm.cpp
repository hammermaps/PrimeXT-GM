/*
gl_pxwm.cpp - PXWM world loader adapter for the shared world render pipeline
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

PXWM enters the renderer through the same canonical vertex layout, material
representation (material_t + mbrushmaterial_t), surface flags and lightmap
convention as the BSP30 world. Shader directive resolution and uniform binding
are performed by the shared code in world_scene.cpp; this file only parses,
validates, converts PXWM data into the shared WorldScene and issues the draw
calls. Real format checks stay here (loader) and never leak into passes.
*/

#include "gl_common.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "hdr_vertexlight.h"
#include "gl_pxwm.h"
#include "gl_pxwm_light.h"
#include "box_tree.h"
#include "gl_cubemap.h"
#include "gl_world.h"
#include "gl_shader.h"
#include "gl_occlusion.h"
#include "gl_grass.h"
#include "gl_export.h"
#include "brush_material.h"
#include "texture_handle.h"
#include "render_api/renderer_callbacks.h"
#include "worldformat/pxwm.h"
#include "spherical_harmonics.h"
#include "gl_pxwm_stream.h"
#include "gl_texture_stream.h"
#include "gl_pxwm_geometry.h"
#include "world_scene.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace
{
	struct PxwmOwner
	{
		uint64_t id = 0;
		std::string model_name;
	};

	struct PxwmWad
	{
		const unsigned char *data = nullptr;
		size_t size = 0;
	};

	// Texture sequence "+0name".."+9name" with the optional alternate sequence
	// "+Aname".."+Jname" shown while the entity's frame is set.
	struct PxwmTextureAnim
	{
		std::vector<material_t *> frames;
		std::vector<material_t *> alternate;
	};

	// State of a mirror, portal, screen or movie surface. The subview, occlusion
	// and cinematic code works on engine surfaces, so these few get one.
	struct PxwmSpecialSurface
	{
		msurface_t	surf = {};
		mextrasurf_t	info = {};
		mplane_t	plane = {};
		mtexinfo_t	texinfo = {};
		texture_t	texture = {};
	};

	struct PxwmState
	{
		std::vector<std::unique_ptr<PxwmSpecialSurface>> specials;
		bool loaded = false;
		bool has_sky = false;
		world_scene_t scene;
		CBoxTree static_tree;				// surfaces of the world itself
		std::vector<uint32_t> grass_surfaces;		// not in the tree, grass is taller than its ground
		std::vector<std::vector<uint32_t>> submodel_surfaces;	// by number of the brush model
		std::vector<pxwm::Cell> cells;
		std::vector<pxwm::LightProbe> probes;
		std::unordered_map<uint64_t, std::vector<uint64_t>> visibility;
		std::unordered_map<uint64_t, PxwmOwner> owners;
		std::unordered_map<const material_t *, PxwmTextureAnim> anims;
		std::vector<unsigned char> embedded_wad;
		std::vector<TextureHandle> owned_textures;
		std::vector<const unsigned char *> raw_files;
		std::vector<std::unique_ptr<material_t>> material_storage;
		bool material_flags_reported = false;
	};

	static PxwmState g_pxwm;
	static word g_pxwm_depth_shader = 0;

	// The surface whose uniforms are bound and the index ranges which are
	// waiting to be drawn with them. The lists are sorted, so many surfaces
	// can be drawn with one call.
	struct PxwmSurfaceBindCache
	{
		bool valid = false;
		bool vao_bound = false;
		word program = 0;
		const world_scene_surface_t *surface = nullptr;
		CDynLight *light = nullptr;
		std::vector<GLsizei> counts;
		std::vector<const void *> offsets;
		uint32_t next_index = 0;	// end of the last range
	};
	static PxwmSurfaceBindCache g_pxwm_bind_cache;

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

	static void TrackTexture( TextureHandle handle )
	{
		if( !handle.Initialized())
			return;
		if( handle == tr.defaultTexture || handle == tr.whiteTexture || handle == tr.grayTexture ||
			handle == tr.blackTexture || handle == tr.normalmapTexture || handle == tr.whiteCubeTexture ||
			handle == tr.blackCubeTexture )
			return;
		g_pxwm.owned_textures.push_back( handle );
	}

	static void FreeOwnedTextures( void )
	{
		for( TextureHandle &tex : g_pxwm.owned_textures )
			FREE_TEXTURE( tex );
		g_pxwm.owned_textures.clear();
	}

	// Normal and parallax maps need the basis of the BSP30 path: tangent along
	// increasing u, binormal against increasing v. Vertices without usable UVs
	// keep the basis derived from their normal.
	static void AlignTangentsToTexture( std::vector<world_vertex_t> &vertices, const uint32_t base_vertex,
		const std::vector<uint32_t> &indices, const uint32_t base_index )
	{
		const size_t count = vertices.size() - base_vertex;
		std::vector<Vector> du( count, g_vecZero ), dv( count, g_vecZero );

		for( size_t i = base_index; i + 2 < indices.size(); i += 3 )
		{
			const world_vertex_t &a = vertices[indices[i + 0]];
			const world_vertex_t &b = vertices[indices[i + 1]];
			const world_vertex_t &c = vertices[indices[i + 2]];
			const Vector e1 = b.position - a.position;
			const Vector e2 = c.position - a.position;
			const float s1 = b.stcoord0[0] - a.stcoord0[0];
			const float s2 = c.stcoord0[0] - a.stcoord0[0];
			const float t1 = b.stcoord0[1] - a.stcoord0[1];
			const float t2 = c.stcoord0[1] - a.stcoord0[1];
			const float det = s1 * t2 - s2 * t1;

			if( std::fabs( det ) < 1e-12f )
				continue;

			const Vector u_dir = ( e1 * t2 - e2 * t1 ) * ( 1.0f / det );
			const Vector v_dir = ( e2 * s1 - e1 * s2 ) * ( 1.0f / det );

			for( int k = 0; k < 3; ++k )
			{
				const size_t n = indices[i + k] - base_vertex;
				du[n] += u_dir;
				dv[n] += v_dir;
			}
		}

		for( size_t n = 0; n < count; ++n )
		{
			world_vertex_t &vertex = vertices[base_vertex + n];
			const Vector normal = vertex.normal;
			const Vector t = du[n] - normal * DotProduct( du[n], normal );
			const Vector b = dv[n] - normal * DotProduct( dv[n], normal );

			if( t.Length() < 1e-6f || b.Length() < 1e-6f )
				continue;

			vertex.tangent = t.Normalize();
			vertex.binormal = -b.Normalize();
		}
	}

	// A water brush entity shows only its top; the bottom is never drawn and the
	// sides need EF_WATERSIDES (see R_MarkSubmodelVisibleFaces). Sort the
	// triangles accordingly and emit up to two surfaces.
	static void SplitWaterVolume( const world_scene_surface_t &source, const std::vector<world_vertex_t> &vertices,
		std::vector<uint32_t> &indices, std::vector<world_scene_surface_t> &surfaces )
	{
		std::vector<uint32_t> groups[2];
		for( uint32_t i = source.first_index; i + 2 < source.first_index + source.index_count; i += 3 )
		{
			const float z0 = vertices[indices[i + 0]].position.z;
			const float z1 = vertices[indices[i + 1]].position.z;
			const float z2 = vertices[indices[i + 2]].position.z;
			const bool flat = std::fabs( vertices[indices[i]].normal.z ) > 0.999f;

			if( flat && Q_max( z0, Q_max( z1, z2 )) <= source.bounds_min.z + 0.01f && source.bounds_max.z - source.bounds_min.z > 0.1f )
				continue;
			for( int k = 0; k < 3; ++k )
				groups[flat ? 0 : 1].push_back( indices[i + k] );
		}

		indices.resize( source.first_index );
		for( int g = 0; g < 2; ++g )
		{
			if( groups[g].empty( ))
				continue;
			world_scene_surface_t surface = source;
			surface.first_index = uint32_t( indices.size( ));
			surface.index_count = uint32_t( groups[g].size( ));
			surface.water_sides = ( g == 1 );
			indices.insert( indices.end(), groups[g].begin(), groups[g].end( ));
			surfaces.push_back( surface );
		}
	}

	// same names as in the BSP30 loader
	static int SpecialSurfaceFlags( const char *name )
	{
		if( !Q_strnicmp( name, "movie", 5 ))
			return SURF_MOVIE;
		if( !Q_strnicmp( name, "mirror", 6 ) || !Q_strnicmp( name, "reflect", 7 ) || !Q_strnicmp( name, "!reflect", 8 ))
			return SURF_REFLECT;
		if( !Q_strnicmp( name, "portal", 6 ))
			return SURF_PORTAL;
		if( !Q_strnicmp( name, "monitor", 7 ))
			return SURF_SCREEN;
		return 0;
	}

	static void CreateSpecialSurface( world_scene_surface_t &surface, int flags )
	{
		std::unique_ptr<PxwmSpecialSurface> special( new PxwmSpecialSurface );
		msurface_t &surf = special->surf;

		SetPlane( &special->plane, surface.normal, DotProduct( surface.normal, surface.center ));
		Q_strncpy( special->texture.name, surface.texture_name.c_str(), sizeof( special->texture.name ));
		special->texture.width = surface.texture_width;
		special->texture.height = surface.texture_height;
		special->texture.material = surface.base_material;
		special->texinfo.texture = &special->texture;
		special->info.mins = surface.bounds_min;
		special->info.maxs = surface.bounds_max;
		special->info.origin = surface.center;
		special->info.surf = &surf;
		surf.plane = &special->plane;
		surf.texinfo = &special->texinfo;
		surf.info = &special->info;
		surf.flags = flags | surface.render.surfflags;
		SetBits( surface.render.surfflags, flags );
		surface.special = &surf;

		if( FBitSet( flags, SURF_MOVIE ))
			SetBits( ::world->features, WORLD_HAS_MOVIES );
		if( FBitSet( flags, SURF_PORTAL ))
			SetBits( ::world->features, WORLD_HAS_PORTALS );
		if( FBitSet( flags, SURF_SCREEN ))
			SetBits( ::world->features, WORLD_HAS_SCREENS );
		if( FBitSet( flags, SURF_REFLECT ))
		{
			SetBits( ::world->features, WORLD_HAS_MIRRORS );
			GL_AllocOcclusionQuery( &surf );
		}
		g_pxwm.specials.push_back( std::move( special ));
	}

	static void FreeSpecialSurface( const msurface_t *surf )
	{
		for( auto it = g_pxwm.specials.begin(); it != g_pxwm.specials.end(); ++it )
		{
			if( &( *it )->surf != surf )
				continue;
			GL_DeleteOcclusionQuery( &( *it )->surf );
			g_pxwm.specials.erase( it );
			return;
		}
	}

	static void FreeSpecialSurfaces( void )
	{
		for( auto &special : g_pxwm.specials )
			GL_DeleteOcclusionQuery( &special->surf );
		g_pxwm.specials.clear();
	}

	static bool CanJoinSurfaces( const world_scene_surface_t &a, const world_scene_surface_t &b, bool same_plane )
	{
		if( a.owner_id != b.owner_id || a.base_material != b.base_material || a.water_sides != b.water_sides )
			return false;
		// refracting liquids show the screen copy and ignore their lightmap
		const material_t *mat = a.base_material;
		const bool unlit = a.is_liquid && ( mat->impl->refractScale > 0.0f || mat->impl->aberrationScale > 0.0f );
		if( !unlit && ( a.render.lightmap != b.render.lightmap || a.render.deluxemap != b.render.deluxemap ))
			return false;
		if( !unlit && memcmp( a.render.styles, b.render.styles, sizeof( a.render.styles )))
			return false;
		if( same_plane && ( DotProduct( a.normal, b.normal ) < 0.999f || std::fabs( DotProduct( a.normal, a.center - b.center )) > 0.1f ))
			return false;
		for( int i = 0; i < 3; ++i )
		{
			if( a.bounds_min[i] > b.bounds_max[i] + 0.1f || b.bounds_min[i] > a.bounds_max[i] + 0.1f )
				return false;
		}
		return true;
	}

	/*
	The compiler cuts everything at the cell borders and groups it by material.
	A subview needs one surface per plane. A surface which refracts a copy of
	the screen must not be cut, the second part would refract the first one.
	*/
	static void RegroupSurfaces( std::vector<world_scene_surface_t> &surfaces, std::vector<uint32_t> &indices,
		const std::vector<world_vertex_t> &vertices, const char *entities )
	{
		struct Bounds { Vector mins, maxs; };
		std::unordered_map<int, Bounds> mirrors;
		for( int number : R_FindMirrorModels( entities ))
			ClearBounds( mirrors[number].mins, mirrors[number].maxs );
		for( const world_scene_surface_t &surface : surfaces )
		{
			const auto it = mirrors.find( surface.submodel );
			if( it == mirrors.end( ))
				continue;
			AddPointToBounds( surface.bounds_min, it->second.mins, it->second.maxs );
			AddPointToBounds( surface.bounds_max, it->second.mins, it->second.maxs );
		}

		struct Group
		{
			world_scene_surface_t surface;
			std::vector<uint32_t> indices;
			int special = 0;
			bool join = false;
		};
		std::vector<Group> groups;

		for( const world_scene_surface_t &source : surfaces )
		{
			const auto begin = indices.begin() + source.first_index;
			const auto mirror = mirrors.find( source.submodel );
			const int special = SpecialSurfaceFlags( source.texture_name.c_str( ));
			if( !special && mirror == mirrors.end( ))
			{
				Group group;
				group.surface = source;
				group.indices.assign( begin, begin + source.index_count );
				group.join = source.is_liquid || source.base_material->impl->refractScale > 0.0f || source.base_material->impl->aberrationScale > 0.0f;
				groups.push_back( std::move( group ));
				continue;
			}

			const size_t first = groups.size();
			for( uint32_t i = 0; i + 2 < source.index_count; i += 3 )
			{
				const uint32_t *tri = &indices[source.first_index + i];
				const Vector normal = vertices[tri[0]].normal;
				const Vector &point = vertices[tri[0]].position;
				Group *target = nullptr;
				for( size_t g = first; g < groups.size() && !target; ++g )
				{
					if( DotProduct( groups[g].surface.normal, normal ) > 0.999f
						&& std::fabs( DotProduct( normal, point - vertices[groups[g].indices[0]].position )) < 0.1f )
						target = &groups[g];
				}
				if( !target )
				{
					groups.emplace_back();
					target = &groups.back();
					target->surface = source;
					target->surface.normal = normal;
					target->special = special;
					if( mirror != mirrors.end() && R_IsMirrorSide( normal, mirror->second.mins, mirror->second.maxs ))
						SetBits( target->special, SURF_REFLECT );
					target->join = true;
					ClearBounds( target->surface.bounds_min, target->surface.bounds_max );
				}
				for( int k = 0; k < 3; ++k )
				{
					target->indices.push_back( tri[k] );
					AddPointToBounds( vertices[tri[k]].position, target->surface.bounds_min, target->surface.bounds_max );
				}
				target->surface.center = ( target->surface.bounds_min + target->surface.bounds_max ) * 0.5f;
			}
		}

		// joining can make further parts touch, so repeat until nothing changes
		for( bool changed = true; changed; )
		{
			changed = false;
			for( size_t a = 0; a < groups.size(); ++a )
			{
				if( !groups[a].join || groups[a].indices.empty( ))
					continue;
				for( size_t b = a + 1; b < groups.size(); ++b )
				{
					Group &dst = groups[a], &src = groups[b];
					if( !src.join || src.indices.empty() || src.special != dst.special )
						continue;
					if( !CanJoinSurfaces( dst.surface, src.surface, dst.special != 0 ))
						continue;
					dst.indices.insert( dst.indices.end(), src.indices.begin(), src.indices.end( ));
					AddPointToBounds( src.surface.bounds_min, dst.surface.bounds_min, dst.surface.bounds_max );
					AddPointToBounds( src.surface.bounds_max, dst.surface.bounds_min, dst.surface.bounds_max );
					dst.surface.center = ( dst.surface.bounds_min + dst.surface.bounds_max ) * 0.5f;
					dst.surface.merged_cells.push_back( src.surface.cell_id );
					src.indices.clear();
					changed = true;
				}
			}
		}

		surfaces.clear();
		indices.clear();
		for( Group &group : groups )
		{
			if( group.indices.empty( ))
				continue;
			group.surface.first_index = uint32_t( indices.size( ));
			group.surface.index_count = uint32_t( group.indices.size( ));
			indices.insert( indices.end(), group.indices.begin(), group.indices.end( ));
			if( group.special && ::world )
				CreateSpecialSurface( group.surface, group.special );
			surfaces.push_back( std::move( group.surface ));
		}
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

	static void FreeMaterials( void )
	{
		g_pxwm.anims.clear();
		g_pxwm.material_storage.clear();
		g_pxwm.scene.materials.clear();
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
		for( const char *fallback : { "develops.wad", "zhlt.wad", "halflife.wad", "liquids.wad" } )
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
		int &width, int &height, std::vector<unsigned char> &rgba, bool &has_alpha, byte *liquid_color = nullptr )
	{
		// The exact name has to win: GEOM UVs are in texels of the texture the
		// compiler saw, a different one changes the tiling. GoldSrc liquids
		// stored as "!name" (!WATER1 in liquids.wad) are only the fallback.
		std::vector<std::string> candidates;
		candidates.push_back( wanted );
		if( !wanted.empty() && wanted[0] != '!' )
			candidates.push_back( "!" + wanted );

		for( const std::string &candidate : candidates )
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
					if( !EqualsNoCase( lump_name, candidate.c_str() ))
						continue;
					if( size_t( filepos ) + disksize > wad.size || disksize < 40 )
						return false;
					const unsigned char *mip = wad.data + filepos;
					const int w = int( ReadLE32( mip + 16 ));
					const int h = int( ReadLE32( mip + 20 ));
					const uint32_t mip0 = ReadLE32( mip + 24 );
					if( w <= 0 || h <= 0 || w > 16384 || h > 16384 )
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
					if( liquid_color )
					{
						// GoldSrc liquids keep their colour in the fourth and their density in the fifth palette entry
						memcpy( liquid_color, palette + 9, 3 );
						liquid_color[3] = palette[12];
					}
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
		}
		return false;
	}

	// GEOM stores texel-space UVs of the texture the compiler has seen, so the
	// WAD size decides about the tiling even if a replacement image is drawn.
	static bool WadTextureSize( const std::vector<PxwmWad> &wads, const std::string &name, int &width, int &height )
	{
		static std::vector<unsigned char> rgba;
		bool has_alpha = false;
		return ExtractWadTexture( wads, name, width, height, rgba, has_alpha );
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

		// External replaceable textures (textures/<name>) take priority over
		// WAD textures, matching the BSP30 material loader.
		char diffuse[128];
		Q_snprintf( diffuse, sizeof( diffuse ), "textures/%s", name.c_str());
		if( IMAGE_EXISTS( diffuse ))
		{
			handle = LOAD_TEXTURE( diffuse, NULL, 0, 0 );
			if( handle.Initialized())
			{
				TrackTexture( handle );
				TexStream_Add( handle );
				cache.emplace( name, handle );
				return handle;
			}
		}

		if( ExtractWadTexture( wads, name, width, height, rgba, has_alpha ))
		{
			char texname[64];
			Q_snprintf( texname, sizeof( texname ), "*pxwmtex%u", serial++ );
			const int flags = has_alpha ? TF_HAS_ALPHA : 0;
			handle = CREATE_TEXTURE( texname, width, height, rgba.data(), flags );
			TrackTexture( handle );
			TexStream_Add( handle );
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

	// Page of the baked lighting. The texture is created empty and filled like the
	// BSP30 atlases, so both formats get the same internal format and filtering.
	static TextureHandle CreateBakedPage( const pxwm::LightmapPage &page, int light_page, bool deluxe, uint32_t &serial )
	{
		char name[64];
		Q_snprintf( name, sizeof( name ), "*pxwm%s%u", deluxe ? "dm" : "lm", serial++ );
		TextureHandle handle = CREATE_TEXTURE( name, int( page.width ), int( page.height ), NULL, deluxe ? TF_DELUXMAP : TF_LIGHTMAP );
		if( !handle.Initialized( ))
		{
			ALERT( at_error, "PXWM renderer: failed to create lightmap page %s (%ux%u)\n", name, page.width, page.height );
			return handle;
		}
		TrackTexture( handle );

		Pxwm_StreamAddPage( handle, light_page );
		return handle;
	}

	// MTEX textures are presented as one more WAD, searched before all others.
	static void AddEmbeddedTextures( const pxwm::World &world, std::vector<PxwmWad> &wads )
	{
		if( world.textures.empty( ))
			return;

		std::vector<unsigned char> &out = g_pxwm.embedded_wad;
		std::vector<unsigned char> directory;
		auto put32 = []( std::vector<unsigned char> &to, uint32_t value )
		{
			for( int i = 0; i < 4; ++i )
				to.push_back( (unsigned char)( value >> ( i * 8 )));
		};
		out.assign( 12, 0 );
		for( const pxwm::EmbeddedTexture &tex : world.textures )
		{
			char name[16] = {};
			memcpy( name, tex.name.data(), Q_min( tex.name.size(), sizeof( name ) - 1 ));
			put32( directory, uint32_t( out.size( )));
			put32( directory, uint32_t( tex.miptex.size( )));
			put32( directory, uint32_t( tex.miptex.size( )));
			put32( directory, 67 ); // TYP_MIPTEX, no compression
			directory.insert( directory.end(), name, name + sizeof( name ));
			out.insert( out.end(), tex.miptex.begin(), tex.miptex.end( ));
		}
		std::vector<unsigned char> header = { 'W', 'A', 'D', '3' };
		put32( header, uint32_t( world.textures.size( )));
		put32( header, uint32_t( out.size( )));
		std::copy( header.begin(), header.end(), out.begin( ));
		out.insert( out.end(), directory.begin(), directory.end( ));

		PxwmWad wad;
		wad.data = out.data();
		wad.size = out.size();
		wads.insert( wads.begin(), wad );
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

	static unsigned short FloatToHalfWord( float v )
	{
		return FloatToHalf( v );
	}

	/*
	=================
	CreateLightmapTexture

	PXWM LMAP pages are uploaded as linear RGB16F using the 128 = 1.0 texel
	convention; world->hdrLightmapScale decodes them back to linear radiance in
	lightmap2D(), then the shared shader applies the lightstyle and
	LIGHTMAP_SHIFT once for both HDR BSP and PXWM lightmaps. LDR RGB8 pages
	store linear radiance 0..1 and are scaled here; HDR RGB16F pages already
	store linear radiance.
	=================
	*/
	static TextureHandle CreateLightmapTexture( const pxwm::LightmapPage &page, uint32_t &serial )
	{
		const size_t pixels = size_t( page.width ) * size_t( page.height );
		char name[64];
		Q_snprintf( name, sizeof( name ), "*pxwmlm%u", serial++ );
		std::vector<unsigned char> rgba16f( pixels * 8 );
		const bool hdr = ( page.format == pxwm::kLightmapFormatHdrRgb16f );

		for( size_t i = 0; i < pixels; ++i )
		{
			float rgb[3];
			if( hdr )
			{
				const unsigned char *src = page.data.data() + i * 6;
				for( int c = 0; c < 3; ++c )
					rgb[c] = HalfToFloat( uint16_t( src[c * 2] ) | ( uint16_t( src[c * 2 + 1] ) << 8 ) ) * 128.0f;
			}
			else
			{
				const unsigned char *src = page.data.data() + i * 3;
				for( int c = 0; c < 3; ++c )
					rgb[c] = ( float( src[c] ) / 255.0f ) * 128.0f;
			}

			unsigned char *dst = rgba16f.data() + i * 8;
			for( int c = 0; c < 3; ++c )
			{
				const unsigned short half = FloatToHalfWord( rgb[c] );
				dst[c * 2 + 0] = (unsigned char)( half & 0xff );
				dst[c * 2 + 1] = (unsigned char)( half >> 8 );
			}
			dst[6] = 0x00;
			dst[7] = 0x3c; // binary16 1.0 alpha
		}

		const int flags = TF_CLAMP | TF_NOMIPMAP | TF_ARB_FLOAT | TF_ARB_16BIT | TF_HAS_ALPHA;
		TextureHandle handle = CREATE_TEXTURE( name, int( page.width ), int( page.height ), rgba16f.data(), flags );
		if( handle.Initialized() )
			TrackTexture( handle );
		else
			ALERT( at_error, "PXWM renderer: failed to create LMAP texture %s (%ux%u)\n", name, page.width, page.height );
		return handle;
	}

	/*
	=================
	LoadAuxTexture

	load an optional material channel the same way the BSP30 material loader
	does (textures/<name>_suffix); returns fallback when absent
	=================
	*/
	static TextureHandle LoadAuxTexture( const char *path, const char *fallback_path, TextureHandle fallback, int flags, const char *fallback_path2 = nullptr )
	{
		const char *candidates[3] = { path, fallback_path, fallback_path2 };
		for( const char *candidate : candidates )
		{
			if( !candidate || !IMAGE_EXISTS( candidate ))
				continue;
			TextureHandle handle = LOAD_TEXTURE( candidate, NULL, 0, flags );
			if( handle.Initialized())
			{
				TrackTexture( handle );
				if( !FBitSet( flags, TF_FORCE_COLOR )) // detail textures have an own scale
					TexStream_Add( handle );
				return handle;
			}
		}
		return fallback;
	}

	/*
	=================
	CreatePxwmMaterial

	convert one PXWM material into the shared material_t/mbrushmaterial_t
	representation and load the same optional texture channels as BSP30.
	=================
	*/
	static material_t *CreatePxwmMaterial( const std::vector<PxwmWad> &wads, const pxwm::Material &src,
		std::unordered_map<std::string, TextureHandle> &texture_cache, uint32_t &serial )
	{
		const std::string name = !src.base_texture.empty() ? src.base_texture : src.name;

		std::unique_ptr<material_t> mat( new material_t());
		mat->impl = std::make_shared<mbrushmaterial_t>();

		matdesc_t *desc = CL_FindMaterial( name.c_str());
		World_ApplyMaterialDesc( mat.get(), desc );

		char bumpmap[128], bumpmap_alt[128], glossmap[128], glossmap_pbr[128], glossmap_alt[128];
		char heightmap[128], heightmap_alt[128], glowmap[128];

		Q_snprintf( bumpmap, sizeof( bumpmap ), "textures/%s_norm", name.c_str());
		Q_snprintf( bumpmap_alt, sizeof( bumpmap_alt ), "textures/%s_local", name.c_str());
		Q_snprintf( glossmap, sizeof( glossmap ), "textures/%s_gloss", name.c_str());
		Q_snprintf( glossmap_pbr, sizeof( glossmap_pbr ), "textures/%s_pbr", name.c_str());
		Q_snprintf( glossmap_alt, sizeof( glossmap_alt ), "textures/%s_spec", name.c_str());
		Q_snprintf( heightmap, sizeof( heightmap ), "textures/%s_hmap", name.c_str());
		Q_snprintf( heightmap_alt, sizeof( heightmap_alt ), "textures/%s_bump", name.c_str());
		Q_snprintf( glowmap, sizeof( glowmap ), "textures/%s_luma", name.c_str());

		mat->impl->gl_diffuse_id = LoadMaterialTexture( wads, name, texture_cache, serial );
		if( name[0] == '!' || !Q_strnicmp( name.c_str(), "water", 5 ))
		{
			int width = 0, height = 0;
			bool has_alpha = false;
			std::vector<unsigned char> rgba;
			ExtractWadTexture( wads, name, width, height, rgba, has_alpha, mat->impl->liquidColor );
			World_OverrideLiquidColor( name.c_str(), mat->impl->liquidColor );
		}
		mat->impl->gl_normalmap_id = LoadAuxTexture( bumpmap, bumpmap_alt, tr.normalmapTexture, TF_NORMALMAP );
		mat->impl->gl_specular_id = LoadAuxTexture( glossmap, glossmap_pbr, tr.blackTexture, 0, glossmap_alt );
		mat->impl->gl_heightmap_id = LoadAuxTexture( heightmap, heightmap_alt, tr.blackTexture, 0 );
		mat->impl->gl_glowmap_id = LoadAuxTexture( glowmap, NULL, tr.blackTexture, 0 );
		if( desc->detailmap[0] && IMAGE_EXISTS( desc->detailmap ))
			mat->impl->gl_detailmap_id = LoadAuxTexture( desc->detailmap, NULL, tr.grayTexture, TF_FORCE_COLOR );
		else
			mat->impl->gl_detailmap_id = tr.grayTexture;

		if( mat->impl->gl_normalmap_id.Initialized() && mat->impl->gl_normalmap_id != tr.normalmapTexture )
			SetBits( mat->flags, BRUSH_HAS_BUMP );
		if( mat->impl->gl_specular_id.Initialized() && mat->impl->gl_specular_id != tr.blackTexture )
			SetBits( mat->flags, BRUSH_HAS_SPECULAR );
		if( mat->impl->gl_glowmap_id.Initialized() && mat->impl->gl_glowmap_id != tr.blackTexture )
			SetBits( mat->flags, BRUSH_HAS_LUMA );
		if( mat->impl->gl_heightmap_id.Initialized() && mat->impl->gl_heightmap_id != tr.blackTexture )
			SetBits( mat->flags, BRUSH_HAS_HEIGHTMAP );
		if( mat->impl->gl_detailmap_id.Initialized() && mat->impl->gl_detailmap_id != tr.grayTexture )
			SetBits( mat->flags, BRUSH_HAS_DETAIL );

		World_MapPxwmMaterial( mat.get(), name.c_str(), src.flags, src.surface_flags, &g_pxwm.material_flags_reported );

		material_t *result = mat.get();
		g_pxwm.material_storage.push_back( std::move( mat ));
		return result;
	}

	// The map references only the first frame of a sequence, load the others.
	static void LoadTextureAnimation( const std::vector<PxwmWad> &wads, const pxwm::Material &src, material_t *base,
		std::unordered_map<std::string, TextureHandle> &texture_cache, uint32_t &serial )
	{
		std::string name = !src.base_texture.empty() ? src.base_texture : src.name;
		if( name.size() < 3 || name[0] != '+' )
			return;

		// light emitters: only the sequence used by the lit faces glows, not the switched one
		const bool alternate_base = name[1] >= 'A' && name[1] <= 'J';
		PxwmTextureAnim anim;
		for( int pass = 0; pass < 2; ++pass )
		{
			std::vector<material_t *> &frames = pass ? anim.alternate : anim.frames;
			for( int i = 0; i < 10; ++i )
			{
				pxwm::Material frame = src;
				name[1] = char(( pass ? 'A' : '0' ) + i );
				frame.name = frame.base_texture = name;
				if( alternate_base != ( pass == 1 ))
					frame.flags &= ~pxwm::kMaterialFullbright;

				char path[128];
				int width = 0, height = 0;
				Q_snprintf( path, sizeof( path ), "textures/%s", name.c_str( ));
				if( !WadTextureSize( wads, name, width, height ) && !IMAGE_EXISTS( path ))
					break;
				frames.push_back( CreatePxwmMaterial( wads, frame, texture_cache, serial ));
			}
		}
		if( !anim.frames.empty() || !anim.alternate.empty( ))
			g_pxwm.anims[base] = std::move( anim );
	}

	// same timing as R_TextureAnimation
	static material_t *CurrentMaterial( material_t *base, const cl_entity_t *ent )
	{
		auto it = g_pxwm.anims.find( base );
		if( it == g_pxwm.anims.end( ))
			return base;
		const PxwmTextureAnim &anim = it->second;
		const bool alternate = ent && ent->curstate.frame != 0.0f && !anim.alternate.empty();
		const std::vector<material_t *> &frames = ( alternate || anim.frames.empty( )) ? anim.alternate : anim.frames;
		return frames[size_t( tr.time * 10 ) % frames.size()];
	}

	static void CreateSceneBuffers( world_scene_t &scene )
	{
		pglGenVertexArrays( 1, &scene.vao );
		pglBindVertexArray( scene.vao );

		pglGenBuffersARB( 1, &scene.vbo );
		pglBindBufferARB( GL_ARRAY_BUFFER_ARB, scene.vbo );

		pglGenBuffersARB( 1, &scene.ibo );
		pglBindBufferARB( GL_ELEMENT_ARRAY_BUFFER_ARB, scene.ibo );

		Pxwm_GeometrySetAttribs();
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

	static int SubmodelNumber( const char *name )
	{
		return ( name && name[0] == '*' ) ? atoi( name + 1 ) : 0;
	}

	// Brush entities of the current frame by submodel number. Surfaces of
	// submodels without a visible entity (removed, EF_NODRAW, culled by the
	// server) must not be drawn, same as for BSP30.
	static const std::vector<cl_entity_t *> &GetVisibleSubmodels( void )
	{
		static std::vector<cl_entity_t *> entities;
		entities.clear();
		for( int i = 0; i < tr.num_draw_entities; ++i )
		{
			cl_entity_t *ent = tr.draw_entities[i];
			const int submodel = ent->model ? SubmodelNumber( ent->model->name ) : 0;
			if( submodel <= 0 )
				continue;
			if( size_t( submodel ) >= entities.size())
				entities.resize( size_t( submodel ) + 1, nullptr );
			entities[submodel] = ent;
		}
		return entities;
	}

	// The largest density of the triangles, tiny ones are not reliable.
	static float TextureDensity( const world_scene_t &scene, const world_scene_surface_t &surface )
	{
		float density = 0.0f;
		for( uint32_t i = surface.first_index; i + 2 < surface.first_index + surface.index_count; i += 3 )
		{
			const world_vertex_t &a = scene.vertices[scene.indices[i + 0]];
			const world_vertex_t &b = scene.vertices[scene.indices[i + 1]];
			const world_vertex_t &c = scene.vertices[scene.indices[i + 2]];
			const float area = CrossProduct( b.position - a.position, c.position - a.position ).Length();
			if( area < 1.0f && density > 0.0f )
				continue;
			const float s1 = b.stcoord0[0] - a.stcoord0[0], t1 = b.stcoord0[1] - a.stcoord0[1];
			const float s2 = c.stcoord0[0] - a.stcoord0[0], t2 = c.stcoord0[1] - a.stcoord0[1];
			density = Q_max( density, sqrtf( std::fabs( s1 * t2 - s2 * t1 ) / Q_max( area, 0.01f )));
		}
		return density;
	}

	static void BuildSurfaceLists( const world_scene_t &scene )
	{
		std::vector<CBoxTree::box_t> boxes;
		g_pxwm.grass_surfaces.clear();
		g_pxwm.submodel_surfaces.clear();
		for( size_t i = 0; i < scene.surfaces.size(); ++i )
		{
			const world_scene_surface_t &surface = scene.surfaces[i];
			if( surface.submodel > 0 )
			{
				if( size_t( surface.submodel ) >= g_pxwm.submodel_surfaces.size( ))
					g_pxwm.submodel_surfaces.resize( size_t( surface.submodel ) + 1 );
				g_pxwm.submodel_surfaces[surface.submodel].push_back( uint32_t( i ));
			}
			else if( surface.num_grass )
				g_pxwm.grass_surfaces.push_back( uint32_t( i ));
			else
			{
				CBoxTree::box_t box;
				for( int a = 0; a < 3; ++a )
				{
					box.mins[a] = surface.bounds_min[a];
					box.maxs[a] = surface.bounds_max[a];
				}
				box.item = uint32_t( i );
				boxes.push_back( box );
			}
		}
		g_pxwm.static_tree.Build( std::move( boxes ));
	}

	// Surfaces that may be visible, in the order of the scene. The callers test each
	// one again, this only avoids to touch all surfaces of a large map in each view.
	static const std::vector<uint32_t> &CollectSurfaces( const std::vector<cl_entity_t *> &submodels, const CDynLight *light )
	{
		static std::vector<uint32_t> items;
		items = g_pxwm.grass_surfaces;

		const bool local_light = light && light->type != LIGHT_DIRECTIONAL;
		g_pxwm.static_tree.Collect( [&]( const float *mins, const float *maxs )
		{
			const Vector bmins( mins[0], mins[1], mins[2] ), bmaxs( maxs[0], maxs[1], maxs[2] );
			if( local_light && !BoundsIntersect( bmins, bmaxs, light->absmin, light->absmax ))
				return true;
			return RI->view.frustum.CullBoxFast( bmins, bmaxs );
		}, items );

		const size_t count = Q_min( submodels.size(), g_pxwm.submodel_surfaces.size( ));
		for( size_t i = 1; i < count; ++i )
		{
			if( submodels[i] )
				items.insert( items.end(), g_pxwm.submodel_surfaces[i].begin(), g_pxwm.submodel_surfaces[i].end( ));
		}
		std::sort( items.begin(), items.end( ));
		return items;
	}
}

/*
=============================================================================

  LIFECYCLE

=============================================================================
*/

/*
====================
LoadModelLight

vertex light of env_static, used by CreateStudioCacheVL in the same way as on BSP30
====================
*/
static void LoadModelLight( const pxwm::World &world )
{
	if( !::world )
		return;

	for( const pxwm::ModelLight &block : world.model_light )
	{
		if( block.format == pxwm::kModelLightVlit && !::world->vertex_lighting )
		{
			const size_t size = block.data.size(), table = offsetof( dvlightlump_t, dataofs );
			const size_t head = offsetof( dmodelvertlight_t, verts );
			dvlightlump_t *vl = size >= sizeof( dvlightlump_t ) - sizeof( vl->dataofs ) + sizeof( int32_t ) ? (dvlightlump_t *)Mem_Alloc( Q_max( size, sizeof( dvlightlump_t ))) : NULL;
			bool valid = vl != NULL;

			if( valid )
			{
				memcpy( vl, block.data.data(), size );
				valid = vl->ident == VLIGHTIDENT && vl->version == VLIGHT_VERSION && vl->nummodels > 0
					&& size_t( vl->nummodels ) <= ( size - table ) / sizeof( int32_t );
			}
			for( int i = 0; valid && i < vl->nummodels; i++ )
			{
				const int32_t ofs = vl->dataofs[i];
				if( ofs == -1 )
					continue;
				valid = ofs >= 0 && size_t( ofs ) <= size && size - ofs >= head;
				if( valid )
				{
					const dmodelvertlight_t *dml = (const dmodelvertlight_t *)((const byte *)vl + ofs );
					valid = dml->numverts >= 0 && size_t( dml->numverts ) <= ( size - ofs - head ) / sizeof( dvertlight_t );
				}
			}
			if( valid )
				::world->vertex_lighting = vl;
			else
			{
				if( vl ) Mem_Free( vl );
				ALERT( at_warning, "PXWM renderer: invalid vertex light of static models\n" );
			}
		}
		else if( block.format == pxwm::kModelLightHvlt && ::world->vertex_lighting && !::world->hdrVertexLighting )
		{
			BspExtData::ChunkView chunk = {};
			HdrVertexLighting::Field field;
			chunk.type = HdrVertexLighting::Chunk;
			chunk.version = HdrVertexLighting::Version;
			chunk.data = block.data.data();
			chunk.size = block.data.size();
			if( HdrVertexLighting::Parse( chunk, field ) && field.models.size() == size_t( ::world->vertex_lighting->nummodels ))
				::world->hdrVertexLighting = new HdrVertexLighting::Field( std::move( field ));
			else ALERT( at_warning, "PXWM renderer: invalid HDR vertex light of static models\n" );
		}
	}
}

void Pxwm_FreeWorld( void )
{
	world_scene_t &scene = g_pxwm.scene;
	Pxwm_GeometryFree();
	if( scene.vao ) pglDeleteVertexArrays( 1, &scene.vao );
	if( scene.vbo ) pglDeleteBuffersARB( 1, &scene.vbo );
	if( scene.ibo ) pglDeleteBuffersARB( 1, &scene.ibo );
	scene.vao = scene.vbo = scene.ibo = 0;
	R_FreeWorldGrass();
	scene.vertices.clear();
	scene.indices.clear();
	scene.surfaces.clear();
	scene.lightmaps.clear();
	FreeSpecialSurfaces();
	scene.active = false;
	FreeMaterials();
	TexStream_Free();
	FreeOwnedTextures();
	FreeRawFiles();
	if( ::world )
	{
		if( ::world->worldlights )
		{
			Mem_Free( ::world->worldlights );
			::world->worldlights = NULL;
			::world->numworldlights = 0;
		}
		if( ::world->vertex_lighting )
			Mem_Free( ::world->vertex_lighting );
		::world->vertex_lighting = NULL;
		R_FreeHdrVertexLighting();
		Mod_FreeCubemaps();
		::world->num_cubemaps = 0;
		::world->loading_cubemaps = false;
		::world->build_default_cubemap = false;
		::world->hdrLightmaps = false;
		::world->hdrLightmapScale = 1.0f / 128.0f; // uploaded RGB16F pages use the 128 = 1.0 convention
	}
	Pxwm_StreamFree();
	Pxwm_FreeLighting();
	g_pxwm.embedded_wad.clear();
	g_pxwm.static_tree.Clear();
	g_pxwm.grass_surfaces.clear();
	g_pxwm.submodel_surfaces.clear();
	g_pxwm.cells.clear();
	g_pxwm.visibility.clear();
	g_pxwm.owners.clear();
	g_pxwm.probes.clear();
	g_pxwm.loaded = false;
	g_pxwm.has_sky = false;
	g_pxwm.material_flags_reported = false;
	g_pxwm_depth_shader = 0;
}

world_scene_t *Pxwm_GetRenderScene( void )
{
	return g_pxwm.loaded ? &g_pxwm.scene : nullptr;
}

bool Pxwm_IsWorldLoaded( void )
{
	return g_pxwm.loaded;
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
		ALERT( at_console, "PXWM renderer: parse failed for %s: %s\n", mod->name, error.c_str());
		FreeRawFiles();
		return;
	}

	g_pxwm.cells = world.cells;
	tr.numlightstyles = MAX_LIGHTSTYLES;
	g_pxwm.probes = world.light_probes;

	LoadModelLight( world );

	// Publish WLGT lights as renderer worldlights so shared consumers
	// (ambient sky light, decals) see the same static light set as on BSP30 worlds.
	if( ::world && !world.light_sources.empty( ))
	{
		// sources of the light compiler, same data as the BSP30 worldlights
		const size_t count = Q_min( world.light_sources.size(), size_t( MAX_MAP_WORLDLIGHTS ));
		mworldlight_t *wl = (mworldlight_t *)Mem_Alloc( count * sizeof( *wl ));
		memset( wl, 0, count * sizeof( *wl ));
		for( size_t i = 0; i < count; ++i )
		{
			const pxwm::LightSource &light = world.light_sources[i];
			wl[i].emittype = emittype_t( light.emit_type );
			wl[i].style = int( light.style );
			tr.numlightstyles = Q_max( tr.numlightstyles, wl[i].style + 1 );
			for( int a = 0; a < 3; ++a )
			{
				wl[i].origin[a] = light.origin[a];
				wl[i].intensity[a] = light.intensity[a];
				wl[i].normal[a] = light.normal[a];
			}
			if( wl[i].intensity == g_vecZero )
				wl[i].emittype = emit_ignored;
			else if( wl[i].emittype == emit_surface )
				wl[i].origin += wl[i].normal; // out of the surface
			wl[i].stopdot = light.stopdot;
			wl[i].stopdot2 = ( wl[i].emittype == emit_skylight ) ? -1.0f : light.stopdot2;
			wl[i].fade = light.fade;
			wl[i].radius = light.radius;
			wl[i].falloff = byte( light.falloff );
			wl[i].modelnum = light.submodel;
			wl[i].lightnum = int( i );
			wl[i].leaf = worldmodel ? worldmodel->leafs : NULL;
			wl[i].shadow_x = 0xFFFF;
			wl[i].shadow_y = 0xFFFF;
		}
		::world->worldlights = wl;
		::world->numworldlights = int( count );
	}
	else if( ::world && !world.lights.empty())
	{
		const size_t count = Q_min( world.lights.size(), size_t( MAX_MAP_WORLDLIGHTS ));
		mworldlight_t *wl = (mworldlight_t *)Mem_Alloc( count * sizeof( *wl ));
		memset( wl, 0, count * sizeof( *wl ));
		for( size_t i = 0; i < count; ++i )
		{
			const pxwm::Light &light = world.lights[i];
			wl[i].emittype = emit_point;
			wl[i].style = 0;
			wl[i].pvs = NULL;
			for( int a = 0; a < 3; ++a )
			{
				wl[i].origin[a] = light.origin[a];
				wl[i].intensity[a] = light.color[a] * light.intensity;
				wl[i].normal[a] = 0.0f;
			}
			wl[i].radius = light.radius;
			wl[i].fade = 1.0f;
			wl[i].falloff = 2;
			wl[i].lightnum = int( i );
			wl[i].leaf = worldmodel ? worldmodel->leafs : NULL;
			wl[i].shadow_x = 0xFFFF;
			wl[i].shadow_y = 0xFFFF;
		}
		::world->worldlights = wl;
		::world->numworldlights = count;
	}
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
		::world->hdrLightmaps = false;
		::world->hdrLightmapScale = 1.0f / 128.0f; // uploaded RGB16F pages use the 128 = 1.0 convention
	}

	std::vector<PxwmWad> wads;
	CollectWadsFromWorld( world, wads );
	AddEmbeddedTextures( world, wads );

	uint32_t serial = 1;
	std::unordered_map<std::string, TextureHandle> texture_cache;
	std::unordered_map<uint64_t, TextureHandle> lightmap_cache;
	std::unordered_map<uint32_t, material_t *> material_by_id;
	material_by_id.reserve( world.materials.size());
	for( const pxwm::Material &mat : world.materials )
	{
		material_t *created = CreatePxwmMaterial( wads, mat, texture_cache, serial );
		material_by_id[mat.id] = created;
		LoadTextureAnimation( wads, mat, created, texture_cache, serial );
		g_pxwm.scene.materials.push_back( created );
	}

	// the engine returns these textures from its surface traces
	for( int i = 0; i < mod->numtextures; ++i )
	{
		texture_t *tx = mod->textures[i];
		std::unique_ptr<material_t> mat( new material_t{} );
		mat->impl = std::make_shared<mbrushmaterial_t>();
		mat->pSource = tx;
		mat->effects = COM_FindMaterial( tx->name )->effects;
		tx->material = mat.get();
		g_pxwm.material_storage.push_back( std::move( mat ));
	}

	world_scene_t &scene = g_pxwm.scene;
	std::vector<uint32_t> indices;
	std::vector<world_scene_surface_t> surfaces;
	indices.reserve( 2048 );

	// Fallback full-bright lightmap when a surface has no LMAP binding. The
	// shared shader path multiplies the linear value by 1/128, so 128 = 1.0.
	TextureHandle white_lightmap;
	{
		const unsigned short half128 = FloatToHalf( 128.0f );
		unsigned char px[8] = { 0, 0, 0, 0, 0, 0, 0x00, 0x3c };
		for( int c = 0; c < 3; ++c )
		{
			px[c * 2 + 0] = (unsigned char)( half128 & 0xff );
			px[c * 2 + 1] = (unsigned char)( half128 >> 8 );
		}
		const int flags = TF_CLAMP | TF_NOMIPMAP | TF_ARB_FLOAT | TF_ARB_16BIT | TF_HAS_ALPHA;
		white_lightmap = CREATE_TEXTURE( "*pxwmlmwhite", 1, 1, px, flags );
		TrackTexture( white_lightmap );
		if( !white_lightmap.Initialized())
			white_lightmap = tr.whiteTexture;
	}

	size_t page_lightmaps = 0;
	size_t white_lightmaps = 0;

	// CPU copy of the lightmaps for model lighting
	std::unordered_map<uint64_t, int> light_pages;
	auto lightPage = [&]( uint64_t cell_id, uint32_t index ) -> int
	{
		if( index == pxwm::kNoLightmapPage )
			return -1;
		const uint64_t key = cell_id ^ ( uint64_t( index ) << 32 );
		auto it = light_pages.find( key );
		if( it != light_pages.end( ))
			return it->second;
		const pxwm::LightmapPage *src = FindLightmapPage( world, cell_id, index );
		const int page = src ? Pxwm_AddLightPage( *src ) : -1;
		light_pages.emplace( key, page );
		return page;
	};
	auto AddLightMesh = [&]( const pxwm::Mesh &mesh, const pxwm::Submesh &sm, const double origin[3], bool sky,
		const world_vertex_t *basis = nullptr )
	{
		std::vector<pxwm_light_vertex_t> vertices( mesh.vertices.size( ));
		for( size_t i = 0; i < vertices.size(); ++i )
		{
			pxwm_light_vertex_t &out = vertices[i];
			for( int a = 0; a < 3; ++a )
				out.position[a] = float( origin[a] + double( mesh.vertices[i].position[a] ));
			if( basis )
			{
				out.tangent = basis[i].tangent;
				out.binormal = basis[i].binormal;
				out.normal = basis[i].normal;
			}
			if( !mesh.baked.uvs.empty( ))
				memcpy( out.uv, &mesh.baked.uvs[i * 8], sizeof( out.uv ));
		}
		auto owner = g_pxwm.owners.find( mesh.owner_id );
		const int submodel = owner != g_pxwm.owners.end() ? SubmodelNumber( owner->second.model_name.c_str( )) : 0;
		Pxwm_AddLightMesh( submodel, lightPage( mesh.cell_id, mesh.baked.page ), lightPage( mesh.cell_id, mesh.baked.deluxe_page ),
			mesh.baked.styles, sky, std::move( vertices ),
			std::vector<uint32_t>( mesh.indices.begin() + sm.first_index, mesh.indices.begin() + sm.first_index + sm.index_count ));
	};

	for( const pxwm::Mesh &mesh : world.meshes )
	{
		if( mesh.vertices.empty() || mesh.indices.empty() || mesh.submeshes.empty())
			continue;
		const pxwm::Cell *cell = FindCell( world, mesh.cell_id );
		const double origin[3] = {
			cell ? double( cell->origin[0] ) : 0.0,
			cell ? double( cell->origin[1] ) : 0.0,
			cell ? double( cell->origin[2] ) : 0.0
		};

		for( const pxwm::Submesh &sm : mesh.submeshes )
		{
			if( sm.index_count < 3 || size_t( sm.first_index ) + size_t( sm.index_count ) > mesh.indices.size())
				continue;

			const pxwm::Material *src_mat = nullptr;
			for( const pxwm::Material &mat : world.materials )
			{
				if( mat.id == sm.material_id )
				{
					src_mat = &mat;
					break;
				}
			}
			const std::string material_name = src_mat ? ( !src_mat->base_texture.empty() ? src_mat->base_texture : src_mat->name ) : std::string();
			if( EqualsNoCase( material_name.c_str(), "SKY" ) || StartsWithNoCase( material_name.c_str(), "SKY" ))
			{
				g_pxwm.has_sky = true;
				AddLightMesh( mesh, sm, origin, true );
				continue; // drawn as a skybox pass, not as a world texture
			}

			material_t *material = nullptr;
			auto mat_it = material_by_id.find( sm.material_id );
			if( mat_it != material_by_id.end())
				material = mat_it->second;
			if( !material )
				continue;
			if( !material->impl || !material->impl->gl_diffuse_id.Initialized())
				continue;

			const pxwm::BakedLighting &baked = mesh.baked;
			TextureHandle deluxemap = tr.whiteTexture;
			bool hdr_lightmap = true;
			const pxwm::LightmapBinding *binding = baked.present ? nullptr
				: FindLightmapBinding( world, mesh.cell_id, sm.material_id, mesh.owner_id );
			TextureHandle lightmap = white_lightmap;
			const pxwm::LightmapPage *page = nullptr;
			if( binding )
				page = FindLightmapPage( world, binding->cell_id, binding->page_index );
			if( page )
			{
				page_lightmaps++;
				const uint64_t cache_key = page->cell_id ^ ( uint64_t( page->local_index ) << 32 );
				auto lm_it = lightmap_cache.find( cache_key );
				if( lm_it == lightmap_cache.end())
				{
					lightmap = CreateLightmapTexture( *page, serial );
					lightmap_cache.emplace( cache_key, lightmap );
				}
				else lightmap = lm_it->second;
			}
			else if( baked.present )
			{
				hdr_lightmap = false;
				lightmap = tr.blackTexture;
				auto bakedTexture = [&]( uint32_t index, bool deluxe, bool hdr ) -> TextureHandle
				{
					const uint64_t key = mesh.cell_id ^ ( uint64_t( index ) << 32 );
					auto lm_it = lightmap_cache.find( key );
					if( lm_it != lightmap_cache.end( ))
						return lm_it->second;
					TextureHandle handle;
					if( const pxwm::LightmapPage *src = FindLightmapPage( world, mesh.cell_id, index ))
						handle = hdr ? CreateLightmapTexture( *src, serial ) : CreateBakedPage( *src, lightPage( mesh.cell_id, index ), deluxe, serial );
					lightmap_cache.emplace( key, handle );
					return handle;
				};
				if( baked.page != pxwm::kNoLightmapPage )
				{
					page_lightmaps++;
					hdr_lightmap = baked.hdr_page != pxwm::kNoLightmapPage && CVAR_TO_BOOL( gl_hdr );
					lightmap = bakedTexture( hdr_lightmap ? baked.hdr_page : baked.page, false, hdr_lightmap );
					if( baked.deluxe_page != pxwm::kNoLightmapPage )
						deluxemap = bakedTexture( baked.deluxe_page, true, false );
				}
			}
			else white_lightmaps++;

			const float du = binding ? ( binding->uv_max[0] - binding->uv_min[0] ) : 0.0f;
			const float dv = binding ? ( binding->uv_max[1] - binding->uv_min[1] ) : 0.0f;
			// PXWM GEOM stores BSP-style texel-space UVs. OpenGL samples
			// normalized coordinates, so scale by the size of the
			// texture the compiler has seen, not the one of a replacement.
			int wad_width = 0, wad_height = 0;
			if( !WadTextureSize( wads, material_name, wad_width, wad_height ))
			{
				wad_width = int( material->impl->gl_diffuse_id.GetWidth());
				wad_height = int( material->impl->gl_diffuse_id.GetHeight());
			}
			const float tex_width = float( wad_width );
			const float tex_height = float( wad_height );
			const float inv_tex_width = tex_width > 0.0f ? 1.0f / tex_width : 1.0f;
			const float inv_tex_height = tex_height > 0.0f ? 1.0f / tex_height : 1.0f;

			const uint32_t base_vertex = uint32_t( scene.vertices.size());
			const uint32_t base_index = uint32_t( indices.size());

			Vector bounds_mins, bounds_maxs, avg_normal = g_vecZero;
			ClearBounds( bounds_mins, bounds_maxs );

			size_t vertex_index = 0;
			for( const pxwm::Vertex &v : mesh.vertices )
			{
				world_vertex_t out = {};
				for( int a = 0; a < 3; ++a )
					out.position[a] = float( origin[a] + double( v.position[a] ));
				for( int a = 0; a < 3; ++a )
					out.normal[a] = v.normal[a];
				out.stcoord0[0] = v.uv[0] * inv_tex_width;
				out.stcoord0[1] = v.uv[1] * inv_tex_height;
				if( page && binding && std::fabs( du ) > 1e-20f && std::fabs( dv ) > 1e-20f )
				{
					out.lmcoord0[0] = ( v.uv[0] - binding->uv_min[0] ) / du;
					out.lmcoord0[1] = ( v.uv[1] - binding->uv_min[1] ) / dv;
				}
				else
				{
					out.lmcoord0[0] = 0.0f;
					out.lmcoord0[1] = 0.0f;
				}
				out.styles[0] = 0;
				for( int n = 1; n < MAXLIGHTMAPS; ++n )
					out.styles[n] = LS_NONE;
				if( baked.present )
				{
					for( int n = 0; n < MAXLIGHTMAPS; ++n ) // larger ones are per-draw values
						out.styles[n] = (byte)Q_min( baked.styles[n], LS_NONE );
					if( !baked.uvs.empty( ))
					{
						memcpy( out.lmcoord0, &baked.uvs[vertex_index * 8], sizeof( out.lmcoord0 ));
						memcpy( out.lmcoord1, &baked.uvs[vertex_index * 8 + 4], sizeof( out.lmcoord1 ));
					}
				}
				++vertex_index;
				World_ComputeVertexBasis( out );

				AddPointToBounds( out.position, bounds_mins, bounds_maxs );
				avg_normal += out.normal;
				scene.vertices.push_back( out );
			}

			for( uint32_t k = 0; k < sm.index_count; ++k )
			{
				const uint32_t local = mesh.indices[size_t( sm.first_index ) + k];
				if( local >= mesh.vertices.size())
					continue;
				indices.push_back( base_vertex + local );
			}

			if( indices.size() <= base_index )
			{
				scene.vertices.resize( base_vertex );
				continue;
			}

			AlignTangentsToTexture( scene.vertices, base_vertex, indices, base_index );
			if( baked.present )
				AddLightMesh( mesh, sm, origin, false, &scene.vertices[base_vertex] );

			world_scene_surface_t surface;
			world_surface_t &rs = surface.render;
			rs.material = material;
			rs.surfflags = 0;
			if( FBitSet( material->flags, BRUSH_LIQUID ))
				SetBits( rs.surfflags, SURF_DRAWTURB );
			if( FBitSet( material->flags, BRUSH_CONVEYOR ))
				SetBits( rs.surfflags, SURF_CONVEYOR );
			rs.styles[0] = 0;
			for( int n = 1; n < MAXLIGHTMAPS; ++n )
				rs.styles[n] = LS_NONE;
			if( baked.present )
			{
				memcpy( rs.styles, baked.styles, sizeof( rs.styles ));
				for( int n = 0; n < MAXLIGHTMAPS; ++n )
					tr.numlightstyles = Q_max( tr.numlightstyles, rs.styles[n] + 1 );
			}
			rs.hdr_lightmap = hdr_lightmap;
			rs.has_deluxemap = baked.present && baked.deluxe_page != pxwm::kNoLightmapPage;
			if( rs.has_deluxemap )
				SetBits( ::world->features, WORLD_HAS_DELUXEMAP );
			rs.subview = false;
			rs.model_matrix = nullptr;
			rs.model_origin = g_vecZero;
			rs.terrain = nullptr;
			rs.diffuse = material->impl->gl_diffuse_id;
			rs.normalmap = material->impl->gl_normalmap_id;
			rs.glossmap = material->impl->gl_specular_id;
			rs.detailmap = material->impl->gl_detailmap_id;
			rs.glowmap = material->impl->gl_glowmap_id;
			rs.heightmap = material->impl->gl_heightmap_id;
			rs.lightmap = lightmap;
			rs.deluxemap = deluxemap;
			rs.texofs[0] = rs.texofs[1] = 0.0f;
			rs.lerp_factor = 0.0f;
			rs.light = nullptr;

			surface.cell_id = mesh.cell_id;
			surface.owner_id = mesh.owner_id;
			surface.base_material = material;
			surface.texture_width = wad_width;
			surface.texture_height = wad_height;
			surface.texture_name = material_name;
			{
				auto owner_it = g_pxwm.owners.find( mesh.owner_id );
				if( owner_it != g_pxwm.owners.end( ))
					surface.submodel = SubmodelNumber( owner_it->second.model_name.c_str( ));
			}
			surface.first_index = base_index;
			surface.index_count = uint32_t( indices.size()) - base_index;
			surface.center = ( bounds_mins + bounds_maxs ) * 0.5f;
			surface.bounds_min = bounds_mins;
			surface.bounds_max = bounds_maxs;
			surface.normal = ( avg_normal.Length() > 0.0001f ) ? avg_normal.Normalize() : Vector( 0.0f, 0.0f, 1.0f );
			surface.is_liquid = FBitSet( material->flags, BRUSH_LIQUID ) != 0;

			if( surface.is_liquid && surface.submodel > 0 )
				SplitWaterVolume( surface, scene.vertices, indices, surfaces );
			else surfaces.push_back( surface );
		}
	}

	Pxwm_FinishLighting( world );
	FreeRawFiles();
	if( scene.vertices.empty() || indices.empty() || surfaces.empty())
	{
		ALERT( at_console, "PXWM renderer: %s has no static render geometry\n", mod->name );
		FreeMaterials();
		FreeOwnedTextures();
		return;
	}
	RegroupSurfaces( surfaces, indices, scene.vertices, mod->entities );
	Pxwm_GeometryArrange( surfaces, indices, scene.vertices );
	scene.indices = std::move( indices );
	scene.surfaces = std::move( surfaces );
	R_GrassInitForWorldScene( scene );
	BuildSurfaceLists( scene );

	// Resolve cubemap availability before selecting per-surface probes so PXWM
	// uses the same v30 liquid/reflection render paths as the BSP30 renderer.
	if( ::world )
	{
		if( g_pxwm.has_sky )
			SetBits( ::world->features, WORLD_HAS_SKYBOX );
		Mod_SetupPxwmCubemaps( world.cubemaps, g_pxwm.has_sky );
	}

	for( world_scene_surface_t &surface : scene.surfaces )
	{
		surface.uv_density = TextureDensity( scene, surface );
		Pxwm_StreamAddBounds( surface.render.lightmap, surface.bounds_min, surface.bounds_max );
		Pxwm_StreamAddBounds( surface.render.deluxemap, surface.bounds_min, surface.bounds_max );
	}
	Pxwm_StreamFinishLoad();

	for( world_scene_surface_t &surface : scene.surfaces )
	{
		Vector normal = surface.normal;
		if( normal.Length() < 0.0001f )
			normal = Vector( 0.0f, 0.0f, 1.0f );
		World_SelectCubemaps( surface.center, &normal, &surface.render.cubemap[0], &surface.render.cubemap[1], surface.render.lerp_factor );
	}

	CreateSceneBuffers( scene );
	Pxwm_GeometryInit( scene );
	scene.active = true;
	g_pxwm.loaded = true;
	if( ::world )
		R_InitCinematics();

	ALERT( at_console, "PXWM renderer: %s loaded (%u vertices, %u triangles, %zu surfaces, %zu materials, %zu LMAP pages, %zu bindings, %zu page surfaces, %zu white surfaces)\n",
		mod->name, unsigned( scene.vertices.size()), unsigned( scene.indices.size() / 3 ), scene.surfaces.size(), scene.materials.size(),
		world.lightmap_pages.size(), world.lightmap_bindings.size(), page_lightmaps, white_lightmaps );
}

/*
=============================================================================

  LIGHT PROBES / SKY

=============================================================================
*/

bool Pxwm_HasLightProbes( void )
{
	return g_pxwm.loaded && !Pxwm_HasBakedLighting() && !g_pxwm.probes.empty();
}

bool Pxwm_SampleLight( const Vector &point, mstudiolight_t *light )
{
	if( !light || !g_pxwm.loaded || Pxwm_HasBakedLighting() || g_pxwm.probes.empty() || g_pxwm.cells.empty())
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
			// linear-space irradiance for the studio path; the ambient cube
			// feeds SampleAmbientCube() directly, and linear
			// output needs ~1.0 lighting to match the BSP30 studio brightness
			// (the placeholder probe bake produces small SH irradiance values).
			const float lm = bound( 0.0f, irr[a], 1.0f );
			light->ambient[side][a] = 0.95f + lm * 0.45f;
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

/*
=============================================================================

  DRAWING

=============================================================================
*/

static word Pxwm_ResolveSurfaceShader( world_scene_surface_t &surface, const world_surface_t &state )
{
	cl_entity_t *e = World_SurfaceEntity( state );
	const int rendermode = e ? e->curstate.rendermode : kRenderNormal;

	if( surface.last_render_mode != rendermode || surface.last_material != state.material )
	{
		surface.forward_scene[0].Invalidate();
		surface.forward_scene[1].Invalidate();
	}

	shader_t &cached = surface.forward_scene[state.subview ? 1 : 0];
	if( cached.IsValid( ))
		return cached.GetHandle();

	world_shader_result_t result = World_ResolveForwardShader( state );
	if( !result.program )
		return 0;

	surface.last_render_mode = rendermode;
	surface.last_material = state.material;
	cached.SetShader( result.program );
	return result.program;
}

static void Pxwm_DrawSurfaceRange( const world_scene_surface_t &surface )
{
	if( surface.index_count < 3 )
		return;
	pglDrawElements( GL_TRIANGLES, GLsizei( surface.index_count ), GL_UNSIGNED_INT,
		reinterpret_cast<const void *>( uintptr_t( Pxwm_GeometryUse( surface )) * sizeof( uint32_t )));
}

static const float g_pxwm_identity[16] = {
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f
};

/*
=================
PxwmVisibility

camera-cell visibility from the optional VISI list. VISI lists only horizontal
cell connections, while brush geometry such as water surfaces can sit in the
vertical layer directly below the camera's cell, so every z-layer of a visible
x/y grid column stays visible (same rule as the server side).
=================
*/
struct PxwmVisibility
{
	// cells the camera cannot see; empty when there is no visibility data
	std::unordered_set<uint64_t> hidden_cells;

	bool IsVisible( const world_scene_surface_t &surface ) const
	{
		if( surface.owner_id != 0 || IsCellVisible( surface.cell_id ))
			return true;
		for( uint64_t cell_id : surface.merged_cells )
		{
			if( IsCellVisible( cell_id ))
				return true;
		}
		return false;
	}

	bool IsCellVisible( uint64_t cell_id ) const
	{
		return cell_id == pxwm::kGlobalCellId || !hidden_cells.count( cell_id );
	}
};

uint64_t Pxwm_CameraCell( void )
{
	// a mirrored view starts behind the mirror
	const Vector &view_origin = FBitSet( RI->params, RP_MERGE_PVS ) ? RI->view.pvspoint : RI->view.origin;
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
			return cell.id;
	}
	return 0;
}

static void Pxwm_BuildVisibility( PxwmVisibility &vis )
{
	if( g_pxwm.cells.empty() || g_pxwm.visibility.empty())
		return;

	const uint64_t camera_cell = Pxwm_CameraCell();
	if( camera_cell == 0 )
		return;

	auto it = g_pxwm.visibility.find( camera_cell );
	if( it == g_pxwm.visibility.end())
		return;

	const std::unordered_set<uint64_t> seen( it->second.begin(), it->second.end( ));

	// visibility is horizontal, keep the vertical layers of visible columns
	std::set<std::pair<int64_t, int64_t>> columns;
	for( const pxwm::Cell &cell : g_pxwm.cells )
	{
		if( seen.count( cell.id ))
			columns.emplace( int64_t( cell.origin[0] ), int64_t( cell.origin[1] ));
	}

	for( const pxwm::Cell &cell : g_pxwm.cells )
	{
		if( cell.id != 0 && !seen.count( cell.id )
			&& !columns.count( std::make_pair( int64_t( cell.origin[0] ), int64_t( cell.origin[1] ))))
			vis.hidden_cells.insert( cell.id );
	}
}

void Pxwm_CullBoxes( const Vector *mins, const Vector *maxs, size_t stride, size_t count, byte *visible )
{
	PxwmVisibility visibility;
	Pxwm_BuildVisibility( visibility );
	memset( visible, 1, count );
	if( visibility.hidden_cells.empty( ))
		return;

	for( size_t i = 0; i < count; i++ )
	{
		const Vector &lo = *(const Vector *)((const byte *)mins + i * stride );
		const Vector &hi = *(const Vector *)((const byte *)maxs + i * stride );
		bool hidden = false;

		// all layers of a column are hidden together
		for( const pxwm::Cell &cell : g_pxwm.cells )
		{
			if( cell.id == 0 )
				continue;
			if( cell.origin[0] + cell.local_min[0] > hi.x || cell.origin[0] + cell.local_max[0] < lo.x )
				continue;
			if( cell.origin[1] + cell.local_min[1] > hi.y || cell.origin[1] + cell.local_max[1] < lo.y )
				continue;
			hidden = !visibility.IsCellVisible( cell.id );
			if( !hidden )
				break;
		}
		visible[i] = !hidden;
	}
}

static void Pxwm_TransformBounds( const Vector &mins, const Vector &maxs, const float *m, Vector &outmins, Vector &outmaxs )
{
	ClearBounds( outmins, outmaxs );
	for( int i = 0; i < 8; ++i )
	{
		Vector p(
			( i & 1 ) ? maxs[0] : mins[0],
			( i & 2 ) ? maxs[1] : mins[1],
			( i & 4 ) ? maxs[2] : mins[2] );
		Vector w(
			m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12],
			m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13],
			m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14] );
		AddPointToBounds( w, outmins, outmaxs );
	}
}

/*
=================
Pxwm_SetupFrameState

per-frame state of one surface: owner entity and transform, texture animation
and conveyor offset (see R_UpdateSurfaceParams). Returns false when the owner
entity is not visible in this frame.
=================
*/
static bool Pxwm_SetupFrameState( world_scene_surface_t &surface, const std::vector<cl_entity_t *> &submodels )
{
	world_surface_t &state = surface.render;
	cl_entity_t *ent = GET_ENTITY( 0 );

	state.model_matrix = g_pxwm_identity;
	state.model_origin = g_vecZero;

	if( surface.submodel > 0 )
	{
		ent = size_t( surface.submodel ) < submodels.size() ? submodels[surface.submodel] : nullptr;
		if( !ent )
			return false;
		if( surface.water_sides && !FBitSet( ent->curstate.effects, EF_WATERSIDES ))
			return false;

		gl_state_t *glm = GL_GetCache( ent->hCachedMatrix );
		memcpy( surface.frame_matrix, &glm->modelMatrix[0], sizeof( surface.frame_matrix ));
		state.model_matrix = surface.frame_matrix;
		state.model_origin = glm->GetModelOrigin();
	}
	state.entity = ent;

	material_t *material = CurrentMaterial( surface.base_material, ent );
	if( material != state.material )
	{
		state.material = material;
		state.diffuse = material->impl->gl_diffuse_id;
		state.normalmap = material->impl->gl_normalmap_id;
		state.glossmap = material->impl->gl_specular_id;
		state.detailmap = material->impl->gl_detailmap_id;
		state.glowmap = material->impl->gl_glowmap_id;
		state.heightmap = material->impl->gl_heightmap_id;
	}

	state.texofs[0] = state.texofs[1] = 0.0f;
	if( FBitSet( material->flags, BRUSH_CONVEYOR ) && surface.texture_width > 0 && ent )
	{
		float speed = ( ent->curstate.rendercolor.g << 8 | ent->curstate.rendercolor.b ) / 16.0f;
		if( !ent->curstate.rendercolor.r )
			speed = -speed; // positive speed scrolls towards negative u
		const float offset = float( tr.time * speed / surface.texture_width );
		state.texofs[0] = offset - std::floor( offset );
	}
	return true;
}

/*
=================
Pxwm_UpdateViewState

The render state is shared by all nested views (subviews, shadowmaps), so the
view dependent part is refreshed before the draw lists are built and again for
each draw.
=================
*/
static void Pxwm_UpdateViewState( world_scene_surface_t &surface )
{
	world_surface_t &state = surface.render;

	if( surface.submodel > 0 && state.entity )
		state.model_origin = GL_GetCache( state.entity->hCachedMatrix )->GetModelOrigin();
	else state.model_origin = RI->view.origin;

	if( !surface.special )
		return;

	mextrasurf_t *es = surface.special->info;
	state.subview = Surf_CheckSubview( es );
	state.cin_texturenum = es->cintexturenum;
	state.subview_texture = TextureHandle();
	state.reflect_matrix = nullptr;
	if( gl_texbuffer_t *subview = state.subview ? Surf_GetSubview( es ) : nullptr )
	{
		state.subview_texture = subview->texturenum;
		state.reflect_matrix = &subview->matrix.mat[0][0];
	}
}

/*
=================
Pxwm_SetupSpecialSurface

advance movies and request the additional view of mirrors, portals and screens
=================
*/
static void Pxwm_SetupSpecialSurface( world_scene_surface_t &surface )
{
	const int special_flags = SURF_REFLECT|SURF_PORTAL|SURF_SCREEN|SURF_MOVIE;
	msurface_t *surf = surface.special;
	cl_entity_t *ent = surface.render.entity;

	surf->info->parent = ent;
	surf->texinfo->texture->material = surface.render.material;

	if( FBitSet( surf->flags, SURF_MOVIE ))
	{
		cl_entity_t *saved = RI->currententity;
		RI->currententity = ent;
		R_UpdateCinematic( surf );
		RI->currententity = saved;
	}
	surface.render.surfflags = ( surface.render.surfflags & ~special_flags ) | ( surf->flags & special_flags );

	if( !FBitSet( surf->flags, SURF_REFLECT|SURF_PORTAL|SURF_SCREEN ))
		return;
	if( ent->model && R_WaterEntity( ent->model ) && tr.waterlevel >= 3 )
		return;

	const Vector origin = GL_GetCache( ent->hCachedMatrix )->GetModelOrigin();
	if( PlaneDiff( origin, surf->plane ) > BACKFACE_EPSILON )
		R_AddSurfaceToDrawList( surf, DRAWLIST_SUBVIEW );
}

/*
=================
Pxwm_AddPuddle

A puddle decal reflects the scene like a mirror which is as large as the
decals in one plane of the surface. Returns the shared state of that plane.
=================
*/
msurface_t *Pxwm_AddPuddle( world_scene_surface_t *surface, const Vector &normal, const Vector &mins, const Vector &maxs )
{
	const Vector center = ( mins + maxs ) * 0.5f;

	for( msurface_t *puddle : surface->puddles )
	{
		if( DotProduct( puddle->plane->normal, normal ) < 0.999f || std::fabs( PlaneDiff( center, puddle->plane )) > 0.1f )
			continue;
		mextrasurf_t *es = puddle->info;
		AddPointToBounds( mins, es->mins, es->maxs );
		AddPointToBounds( maxs, es->mins, es->maxs );
		es->origin = ( es->mins + es->maxs ) * 0.5f;
		return puddle;
	}

	std::unique_ptr<PxwmSpecialSurface> special( new PxwmSpecialSurface );
	msurface_t *surf = &special->surf;
	SetPlane( &special->plane, normal, DotProduct( normal, center ));
	special->texture.material = surface->base_material;
	special->texinfo.texture = &special->texture;
	special->info.mins = mins;
	special->info.maxs = maxs;
	special->info.origin = center;
	special->info.surf = surf;
	surf->plane = &special->plane;
	surf->texinfo = &special->texinfo;
	surf->info = &special->info;
	surf->flags = SURF_REFLECT_PUDDLE;
	GL_AllocOcclusionQuery( surf );
	SetBits( ::world->features, WORLD_HAS_MIRRORS );

	surface->puddles.push_back( surf );
	g_pxwm.specials.push_back( std::move( special ));
	return surf;
}

void Pxwm_RemovePuddle( world_scene_surface_t *surface, msurface_t *puddle )
{
	auto it = std::find( surface->puddles.begin(), surface->puddles.end(), puddle );
	if( it != surface->puddles.end( ))
		surface->puddles.erase( it );
	FreeSpecialSurface( puddle );
}

static void Pxwm_SetupPuddles( world_scene_surface_t &surface )
{
	cl_entity_t *ent = surface.render.entity;
	const Vector origin = GL_GetCache( ent->hCachedMatrix )->GetModelOrigin();

	for( msurface_t *puddle : surface.puddles )
	{
		puddle->info->parent = ent;
		puddle->texinfo->texture->material = surface.render.material;
		if( PlaneDiff( origin, puddle->plane ) > BACKFACE_EPSILON )
			R_AddSurfaceToDrawList( puddle, DRAWLIST_SUBVIEW );
	}
}

void Pxwm_InvalidateBindCache( void )
{
	g_pxwm_bind_cache.valid = false;
}

const byte *Pxwm_LiquidColor( int submodel )
{
	for( const world_scene_surface_t &surface : g_pxwm.scene.surfaces )
	{
		if( Q_max( surface.submodel, 0 ) == submodel && surface.base_material && FBitSet( surface.base_material->flags, BRUSH_LIQUID ))
			return surface.base_material->impl->liquidColor;
	}
	return nullptr;
}

/*
=================
Pxwm_AddWorldDrawLists

PXWM surfaces enter the shared draw lists like BSP30 faces: opaque submeshes
go to solid_faces, liquids and surfaces of translucent entities to the distance-sorted trans_list (with per-surface
screencopy scissor rects). R_RenderSolidBrushList / R_RenderTransList then
render them through the shared pass code.
=================
*/
void Pxwm_AddWorldDrawLists( void )
{
	if( !g_pxwm.loaded || !g_pxwm.scene.active )
		return;
	if( FBitSet( RI->params, RP_SKYVIEW ))
		return;

	world_scene_t &scene = g_pxwm.scene;
	g_pxwm_bind_cache.valid = false;
	Pxwm_StreamFrame();
	TexStream_Frame();
	Pxwm_GeometryFrame();
	PxwmVisibility visibility;
	Pxwm_BuildVisibility( visibility );

	const std::vector<cl_entity_t *> &submodels = GetVisibleSubmodels();
	CDynLight *dynlight = FindNearestDynamicLight();
	const bool block_liquid = RP_CUBEPASS(); // probes capture opaque environment only

	for( uint32_t index : CollectSurfaces( submodels, nullptr ))
	{
		world_scene_surface_t &surface = scene.surfaces[index];
		// cheaper than the lookup of the cells, and the world itself doesn't move
		// (grass can stand in the view although its ground doesn't)
		if( surface.submodel <= 0 && !surface.num_grass && RI->view.frustum.CullBoxFast( surface.bounds_min, surface.bounds_max ))
			continue;
		if( !visibility.IsVisible( surface ))
			continue;
		if( !Pxwm_SetupFrameState( surface, submodels ))
			continue;

		world_surface_t &state = surface.render;
		state.light = dynlight;

		// no water in the reflection of a water plane
		if( FBitSet( RI->params, RP_WATERPASS ) && state.entity->model && R_WaterEntity( state.entity->model ))
			continue;

		if( surface.num_grass )
			R_AddWorldGrassToDrawList( &surface, DRAWLIST_SOLID );

		Vector absmin, absmax;
		Pxwm_TransformBounds( surface.bounds_min, surface.bounds_max, state.model_matrix, absmin, absmax );
		if( RI->view.frustum.CullBoxFast( absmin, absmax ))
			continue;

		if( surface.special )
			Pxwm_SetupSpecialSurface( surface );
		if( !surface.puddles.empty( ))
			Pxwm_SetupPuddles( surface );
		Pxwm_UpdateViewState( surface );

		word program = Pxwm_ResolveSurfaceShader( surface, state );
		if( !program )
			continue;
		Pxwm_StreamUse( state.lightmap );
		Pxwm_StreamUse( state.deluxemap );
		TexStream_Use( *state.material->impl, surface.uv_density, absmin, absmax );

		if( surface.is_liquid || !R_OpaqueEntity( state.entity ))
		{
			if( surface.is_liquid && block_liquid )
				continue;

			CTransEntry entry;
			entry.SetRenderWorldSurface( &surface, program );

			Vector mins = absmin, maxs = absmax;
			ExpandBounds( mins, maxs, 2.0f ); // sentinel border for refractions

			if( ScreenCopyRequired( &glsl_programs[program] ))
				entry.ComputeScissor( mins, maxs );
			else entry.ComputeViewDistance( mins, maxs );

			RI->frame.trans_list.AddToTail( entry );
		}
		else
		{
			CSolidEntry entry;
			entry.SetRenderWorldSurface( &surface, program );
			RI->frame.solid_faces.AddToTail( entry );
		}
	}
}

/*
=================
Pxwm_AddShadowDrawList

adds the opaque PXWM world surfaces as depth-only shadow casters to the
current shadow pass solid list (called from R_ShadowPassSetupViewCache).
=================
*/
void Pxwm_AddShadowDrawList( void )
{
	if( !g_pxwm.loaded || !g_pxwm.scene.active )
		return;

	if( !g_pxwm_depth_shader )
	{
		g_pxwm_depth_shader = GL_FindUberShader( "forward/depth_bmodel" );
		if( !g_pxwm_depth_shader )
			return;
	}

	world_scene_t &scene = g_pxwm.scene;
	const std::vector<cl_entity_t *> &submodels = GetVisibleSubmodels();
	const cl_entity_t *no_shadow_parent = nullptr;
	const CDynLight *light = RI->currentlight;
	if( light && FBitSet( light->flags, DLF_PARENTENTITY_NOSHADOW ))
		no_shadow_parent = light->parentEntity;
	g_pxwm_bind_cache.valid = false;

	for( uint32_t index : CollectSurfaces( submodels, light ))
	{
		world_scene_surface_t &surface = scene.surfaces[index];
		if( surface.is_liquid )
			continue;

		// the world itself doesn't move: sort out what the light can't reach first,
		// this runs for all surfaces of the map and six times for an omni light
		if( surface.submodel <= 0 )
		{
			if( light && light->type != LIGHT_DIRECTIONAL && !BoundsIntersect( surface.bounds_min, surface.bounds_max, light->absmin, light->absmax ))
				continue;
			if( !surface.num_grass && RI->view.frustum.CullBoxFast( surface.bounds_min, surface.bounds_max ))
				continue;
		}

		if( !Pxwm_SetupFrameState( surface, submodels ))
			continue;

		const world_surface_t &state = surface.render;
		if( surface.submodel > 0 )
		{
			// same caster rules as in R_ShadowPassSetupViewCache
			if( FBitSet( state.entity->curstate.effects, EF_NOSHADOW ) || !R_OpaqueEntity( state.entity ))
				continue;
			if( no_shadow_parent && state.entity->index == no_shadow_parent->index )
				continue;
		}

		if( surface.num_grass )
			R_AddWorldGrassToDrawList( &surface, DRAWLIST_SHADOW );

		Vector mins, maxs;
		World_TransformBounds( surface.bounds_min, surface.bounds_max, state.model_matrix, mins, maxs );
		if( RI->view.frustum.CullBoxFast( mins, maxs ))
			continue;

		CSolidEntry entry;
		entry.SetRenderWorldSurface( &surface, g_pxwm_depth_shader );
		RI->frame.solid_faces.AddToTail( entry );
	}
}

// what the current program makes of a surface, the rest doesn't need to be compared
struct PxwmProgramInputs
{
	bool colormap = true;	// always read, but in the shadow maps it only matters for alpha-testing
	bool lightmap = false;
	bool styles = false;
	bool cubemap = false;
};

static PxwmProgramInputs Pxwm_GetProgramInputs( word program )
{
	static word last = 0;
	static PxwmProgramInputs inputs;

	if( program == last && RI->currentshader == &glsl_programs[program] )
		return inputs;

	last = program;
	inputs = PxwmProgramInputs();
	for( int i = 0; i < glsl_programs[program].numUniforms; i++ )
	{
		switch( glsl_programs[program].uniforms[i].type )
		{
		case UT_LIGHTMAP:
		case UT_DELUXEMAP:
			inputs.lightmap = true;
			break;
		case UT_LIGHTSTYLES:
			inputs.styles = true;
			break;
		case UT_ENVMAP:
		case UT_ENVMAP0:
		case UT_ENVMAP1:
		case UT_SPECULARMAPIBL0:
		case UT_SPECULARMAPIBL1:
		case UT_BOXMINS:
		case UT_BOXMAXS:
		case UT_CUBEORIGIN:
		case UT_CUBEMIPCOUNT:
			inputs.cubemap = true;
			break;
		default:
			break;
		}
	}
	inputs.colormap = ( program != g_pxwm_depth_shader );
	return inputs;
}

static float Pxwm_StyleValue( const world_surface_t &state, int map )
{
	return state.styles[map] != LS_NONE ? tr.lightstyle[state.styles[map]] : 0.0f;
}

// the entity is only needed for the render color
static const cl_entity_t *Pxwm_ColorEntity( const world_surface_t &state )
{
	return ( state.entity && state.entity->curstate.rendermode != kRenderNormal ) ? state.entity : nullptr;
}

static int Pxwm_CompareMatrix( const world_surface_t &a, const world_surface_t &b )
{
	if( a.model_matrix == b.model_matrix )
		return 0;
	return memcmp( a.model_matrix, b.model_matrix, sizeof( float ) * 16 );
}

/*
=================
Pxwm_CompareSolidEntries

brings surfaces together that can be drawn with one call
=================
*/
int Pxwm_CompareSolidEntries( const CSolidEntry *a, const CSolidEntry *b )
{
#define COMPARE( x, y )	if(( x ) != ( y )) return (( x ) > ( y )) ? 1 : -1
	const world_surface_t &sa = a->m_pWorldSurf->render;
	const world_surface_t &sb = b->m_pWorldSurf->render;

	COMPARE( a->m_hProgram, b->m_hProgram );
	COMPARE( FBitSet( sa.material->flags, BRUSH_TRANSPARENT|BRUSH_HAS_ALPHA ) != 0, FBitSet( sb.material->flags, BRUSH_TRANSPARENT|BRUSH_HAS_ALPHA ) != 0 );
	if( const int result = Pxwm_CompareMatrix( sa, sb ))
		return result;
	COMPARE( sa.diffuse.ToInt(), sb.diffuse.ToInt( ));
	COMPARE( sa.material, sb.material );
	COMPARE( sa.lightmap.ToInt(), sb.lightmap.ToInt( ));
	COMPARE( sa.cubemap[0], sb.cubemap[0] );
	COMPARE( sa.cubemap[1], sb.cubemap[1] );
	for( int map = 0; map < MAXLIGHTMAPS; map++ )
	{
		COMPARE( Pxwm_StyleValue( sa, map ), Pxwm_StyleValue( sb, map ));
	}
	COMPARE( a->m_pWorldSurf->first_index, b->m_pWorldSurf->first_index );
	return 0;
#undef COMPARE
}

static bool Pxwm_SameBinding( const world_scene_surface_t &a, const world_scene_surface_t &b, const PxwmProgramInputs &inputs )
{
	const world_surface_t &sa = a.render;
	const world_surface_t &sb = b.render;
	const int special_flags = SURF_DRAWTURB|SURF_CONVEYOR;

	// the texture of a mirror or movie differs per view
	if( a.special || b.special || Pxwm_CompareMatrix( sa, sb ))
		return false;

	const bool alpha = FBitSet( sa.material->flags, BRUSH_TRANSPARENT|BRUSH_HAS_ALPHA ) != 0;
	if( !inputs.colormap && !alpha && !FBitSet( sb.material->flags, BRUSH_TRANSPARENT|BRUSH_HAS_ALPHA ))
		return true;

	if( sa.material != sb.material || sa.diffuse != sb.diffuse || sa.terrain != sb.terrain )
		return false;
	if( sa.texofs[0] != sb.texofs[0] || sa.texofs[1] != sb.texofs[1] || (( sa.surfflags ^ sb.surfflags ) & special_flags ))
		return false;
	if( !inputs.colormap )
		return true;

	if( Pxwm_ColorEntity( sa ) != Pxwm_ColorEntity( sb ))
		return false;
	if( inputs.lightmap && ( sa.lightmap != sb.lightmap || sa.deluxemap != sb.deluxemap ))
		return false;
	if( inputs.cubemap && ( sa.cubemap[0] != sb.cubemap[0] || sa.cubemap[1] != sb.cubemap[1] || sa.lerp_factor != sb.lerp_factor ))
		return false;
	for( int map = 0; inputs.styles && map < MAXLIGHTMAPS; map++ )
	{
		if( Pxwm_StyleValue( sa, map ) != Pxwm_StyleValue( sb, map ))
			return false;
	}
	return true;
}

static void Pxwm_DrawPendingRanges( void )
{
	PxwmSurfaceBindCache &cache = g_pxwm_bind_cache;
	if( cache.counts.empty( ))
		return;

	if( cache.counts.size() == 1 )
		pglDrawElements( GL_TRIANGLES, cache.counts[0], GL_UNSIGNED_INT, cache.offsets[0] );
	else pglMultiDrawElements( GL_TRIANGLES, cache.counts.data(), GL_UNSIGNED_INT, cache.offsets.data(), GLsizei( cache.counts.size( )));

	for( GLsizei count : cache.counts )
		r_stats.c_total_tris += count / 3;
	r_stats.num_flushes_total++;
	cache.counts.clear();
	cache.offsets.clear();
}

void Pxwm_FlushSolidEntries( void )
{
	Pxwm_DrawPendingRanges();
	g_pxwm_bind_cache.valid = false; // others change textures and uniforms

	if( g_pxwm_bind_cache.vao_bound )
	{
		pglBindVertexArray( world->vertex_array_object );
		g_pxwm_bind_cache.vao_bound = false;
	}
}

void Pxwm_DrawSolidEntry( CSolidEntry *entry )
{
	if( !entry || !entry->m_pWorldSurf || !entry->m_hProgram || entry->m_pWorldSurf->index_count < 3 )
		return;

	PxwmSurfaceBindCache &cache = g_pxwm_bind_cache;
	world_scene_surface_t *surface = entry->m_pWorldSurf;
	const world_surface_t &state = surface->render;
	if( !FBitSet( RI->params, RP_SHADOWVIEW ))
		Pxwm_UpdateViewState( *surface );
	CDynLight *light = RI->currentlight ? RI->currentlight : state.light;

	if( !cache.valid || cache.program != entry->m_hProgram || cache.light != light
		|| !Pxwm_SameBinding( *cache.surface, *surface, Pxwm_GetProgramInputs( entry->m_hProgram )))
	{
		Pxwm_DrawPendingRanges();
		if( !cache.vao_bound )
		{
			pglBindVertexArray( g_pxwm.scene.vao );
			cache.vao_bound = true;
		}
		World_BindSurfaceUniforms( entry->m_hProgram, state, false );
		cache.valid = true;
		cache.program = entry->m_hProgram;
		cache.surface = surface;
		cache.light = light;
	}

	const uint32_t first_index = Pxwm_GeometryUse( *surface );
	if( !cache.counts.empty() && cache.next_index == first_index )
	{
		cache.counts.back() += GLsizei( surface->index_count );
	}
	else
	{
		cache.counts.push_back( GLsizei( surface->index_count ));
		cache.offsets.push_back( reinterpret_cast<const void *>( uintptr_t( first_index ) * sizeof( uint32_t )));
	}
	cache.next_index = first_index + surface->index_count;
}

void Pxwm_DrawTransEntry( CTransEntry *entry )
{
	if( !entry || !entry->m_pWorldSurf || !entry->m_hProgram )
		return;

	world_scene_surface_t *surface = entry->m_pWorldSurf;
	const bool screenCopyRequired = ScreenCopyRequired( &glsl_programs[entry->m_hProgram] );

	if( screenCopyRequired )
	{
		entry->RequestScreencopy();
		r_stats.c_screen_copy++;
	}

	Pxwm_UpdateViewState( *surface );
	pglBindVertexArray( g_pxwm.scene.vao );
	World_BindSurfaceUniforms( entry->m_hProgram, surface->render, true );
	World_ApplyTranslucentState( entry->m_hProgram );
	Pxwm_DrawSurfaceRange( *surface );
	World_EndTranslucentState();
}
