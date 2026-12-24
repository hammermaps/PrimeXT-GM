/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
****/

#include <filesystem>
#include <string>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "build.h"
#include "cmdlib.h"
#include "mathlib.h"
#include "bspfile.h"
#include "scriplib.h"
#include "file_system.h"
#include "stringlib.h"
#include "bsp_extdata.h"
#include "compatibility_mode.h"
#include "lz4container.h"

extern size_t g_compatibility_mode;

#if XASH_WIN32
#include <io.h>
#endif

//=============================================================================
bool		g_found_extradata = false;
bool		g_bsp32 = false;
int			g_mapformat = MAPFORMAT_AUTO;

enum
{
	BSPCOMPRESS_AUTO = 0,	// like the loaded file
	BSPCOMPRESS_NONE,
	BSPCOMPRESS_LZ4
};

static int		g_bspcompress = BSPCOMPRESS_AUTO;

int		g_nummodels;
dmodel_t		g_dmodels[MAX_MAP_MODELS];

int		g_visdatasize;
byte		g_dvisdata[MAX_MAP_VISIBILITY];

int		g_vislightdatasize;
byte		*g_dvislightdata;

int		g_lightdatasize;
byte		*g_dlightdata;

std::vector<uint8_t> g_primextdata;

void SetPrimeXTChunk(uint32_t type, uint32_t version, const uint8_t *data, size_t size)
{
	std::vector<BspExtData::ChunkView> chunks;
	if (!g_primextdata.empty() && !BspExtData::Parse(g_primextdata.data(), g_primextdata.size(), chunks))
		COM_FatalError("Cannot update unsupported or malformed PrimeXT extension container\n");

	for (auto it = chunks.begin(); it != chunks.end(); )
	{
		if (it->type == type)
			it = chunks.erase(it);
		else
			++it;
	}
	if (data && size)
		chunks.push_back({ type, version, 0, data, size });
	std::vector<uint8_t> result;
	if (!chunks.empty() && !BspExtData::Serialize(chunks, result))
		COM_FatalError("PrimeXT extension container exceeds BSP size limit\n");
	g_primextdata.swap(result);
}

int		g_deluxdatasize;
byte		*g_ddeluxdata;

int		g_shadowdatasize;
byte		*g_dshadowdata;

int		g_texdatasize;
byte		*g_dtexdata; // (dmiptexlump_t)

int		g_entdatasize;
char		g_dentdata[MAX_MAP_ENTSTRING];

int		g_numleafs;
int		g_numvisleafs;
dleaf32_t		g_dleafs[MAX_MAP_LEAFS];

int		g_numplanes;
dplane_t		g_dplanes[MAX_INTERNAL_MAP_PLANES];

int		g_numvertexes;
dvertex_t		g_dvertexes[MAX_MAP_VERTS];

int		g_numnodes;
dnode32_t		g_dnodes[MAX_MAP_NODES];

int		g_numtexinfo;
dtexinfo_t	g_texinfo[MAX_INTERNAL_MAP_TEXINFO];

int		g_numfaces;
dface32_t		g_dfaces[MAX_MAP_FACES];

int		g_numclipnodes;
dclipnode32_t	g_dclipnodes32[MAX_MAP_CLIPNODES32];

int		g_numedges;
dedge32_t		g_dedges[MAX_MAP_EDGES];

int		g_nummarksurfaces;
dmarkface32_t	g_dmarksurfaces[MAX_MAP_MARKSURFACES];

int		g_numsurfedges;
dsurfedge_t	g_dsurfedges[MAX_MAP_SURFEDGES];

int		g_numfaceinfo;
dfaceinfo_t	g_dfaceinfo[MAX_MAP_FACEINFO];

int		g_numcubemaps;
dcubemap_t	g_dcubemaps[MAX_MAP_CUBEMAPS];

int		g_numleaflights;
dleafsample32_t	g_dleaflights[MAX_MAP_LEAFLIGHTS];

int		g_numworldlights;
dworldlight32_t	g_dworldlights[MAX_MAP_WORLDLIGHTS];

int		g_vlightdatasize;
byte		*g_dvlightdata; // (dvlightlump_t)

int		g_flightdatasize;
byte		*g_dflightdata; // (dflightlump_t)

int		g_normaldatasize;
byte		*g_dnormaldata; // (dnormallump_t)

int		g_numentities;
entity_t		g_entities[MAX_MAP_ENTITIES];

dheader_t		*header, outheader;
int		wadfile;

char		g_wadpath[1024];	// path to wads may be empty

// can be overrided from hlcsg
vec3_t g_hull_size[MAX_MAP_HULLS][2] = 
{
{ // 0x0x0
{  0,   0,  0  },	{  0,  0,  0 }
},
{ // 32x32x72
{-16, -16, -36 },	{ 16, 16, 36 }
},
{ // 64x64x64
{-32, -32, -32 },	{ 32, 32, 32 }
},
{ // 32x32x36
{-16, -16, -18 },	{ 16, 16, 18 }
}
};

/*
============
CheckHullFile
============
*/
void CheckHullFile( const char *filename )
{
	vec3_t	new_hulls[MAX_MAP_HULLS][2];
	bool	read_error = false;
	char	scan[128];

	if( !filename[0] ) return;

	// open up hull file
	FILE *f = fopen( filename, "r" );

	if( !f )
	{
		MsgDev( D_WARN, "couldn't open hullfile %s, using default hulls", filename );
		return; 
	}
	else
	{
		MsgDev( D_INFO, "[Reading hulls from '%s']\n", filename );
	}

	for( int i = 0; i < MAX_MAP_HULLS; i++ )
	{
		float	x1, y1, z1, x2, y2, z2;
		vec3_t	mins, maxs;
		int	argCnt;

		if( !fgets( scan, sizeof( scan ), f ))
		{
			MsgDev( D_WARN, "parsing %s, couln't read hull line %i, using default hulls\n", filename, i );
			read_error = true;
			break;
		}

		argCnt = sscanf( scan, "( %f %f %f ) ( %f %f %f ) ", &x1, &y1, &z1, &x2, &y2, &z2 );

		if( argCnt != 6 )
		{
			MsgDev( D_ERROR, "parsing %s, expeciting '( x y z ) ( x y z )' using default hulls\n", filename );
			read_error = true;
			break;
		}
		else
		{
			VectorSet( mins, x1, y1, z1 );
			VectorSet( maxs, x2, y2, z2 );
		}

		VectorCopy( mins, new_hulls[i][0] );
		VectorCopy( maxs, new_hulls[i][1] );
	}

	if( read_error )
	{
		MsgDev( D_REPORT, "error parsing %s, using default hulls\n", filename );
	}
	else
	{
		memcpy( g_hull_size, new_hulls, 2 * MAX_MAP_HULLS * sizeof( vec3_t ) );
	}

	fclose( f );
}

/*
===============
CompressVis

===============
*/
int CompressVis( const byte *src, const uint src_length, byte *dest, uint dest_length )
{
	uint	j, current_length = 0;
	byte	*dest_p = dest;
	int	rep;

	for( j = 0; j < src_length; j++ )
	{
		if( ++current_length > dest_length )
			COM_FatalError( "CompressVis: compressed vismap overflow\n" );

		*dest_p = src[j];
		dest_p++;
		if( src[j] ) continue;

		for( j++, rep = 1; j < src_length; j++ )
		{
			if( src[j] || rep == 255 )
				break;
			else rep++;
		}

		if( ++current_length > dest_length )
			COM_FatalError( "CompressVis: compressed vismap overflow\n" );

		*dest_p++ = rep;
		j--;
	}

	return dest_p - dest;
}

/*
===================
DecompressVis
===================
*/
void DecompressVis( byte *in, byte *decompressed )
{
	byte	*out;
	int	c, row;

	row = (g_numvisleafs + 7) >> 3;
	out = decompressed;

	do
	{
		if( *in )
		{
			*out++ = *in++;
			continue;
		}

		c = in[1];
		if( !c ) COM_FatalError( "DecompressVis: 0 repeat\n" );

		in += 2;
		while( c )
		{
			*out++ = 0;
			c--;
		}
	} while( out - decompressed < row );
}

//=============================================================================

int CopyLump( int lump, void *dest, int size )
{
	int length = header->lumps[lump].filelen;
	int ofs = header->lumps[lump].fileofs;

	if( length % size )
		COM_FatalError( "LoadBSPFile: odd lump size\n" );

	// alloc matched size
	if( lump == LUMP_TEXTURES )
		dest = g_dtexdata = (byte *)Mem_Alloc( length );
	if( lump == LUMP_LIGHTING )
		dest = g_dlightdata = (byte *)Mem_Alloc( length );
	memcpy( dest, (byte *)header + ofs, length );

	return length / size;
}

static int CopyExtraLump( int lump, void *dest, int size, const dheader_t *header )
{
	dextrahdr_t *extrahdr = (dextrahdr_t *)((byte *)header + sizeof( dheader_t ));

	int length = extrahdr->lumps[lump].filelen;
	int ofs = extrahdr->lumps[lump].fileofs;

	if( length % size )
		COM_FatalError( "LoadBSPFile: odd lump size\n" );

	if( lump == LUMP_LIGHTVECS )
		dest = g_ddeluxdata = (byte *)Mem_Alloc( length );
	if( lump == LUMP_SHADOWMAP )
		dest = g_dshadowdata = (byte *)Mem_Alloc( length );
	if( lump == LUMP_VERTEX_LIGHT )
		dest = g_dvlightdata = (byte *)Mem_Alloc( length );
	if( lump == LUMP_SURFACE_LIGHT )
		dest = g_dflightdata = (byte *)Mem_Alloc( length );
	if( lump == LUMP_VERTNORMALS )
		dest = g_dnormaldata = (byte *)Mem_Alloc( length );
	if( lump == LUMP_VISLIGHTDATA )
		dest = g_dvislightdata = (byte *)Mem_Alloc( length );
	memcpy( dest, (byte *)header + ofs, length );

	return length / size;
}

// copy a lump of fixed size records into one of the static arrays
template<typename T>
static int CopyArray( const dlump_t &l, T *dest, int maxitems, const char *name )
{
	const int count = l.filelen / int( sizeof( T ));

	if( l.filelen < 0 || l.filelen % sizeof( T ))
		COM_FatalError( "LoadBSPFile: odd %s lump size\n", name );
	if( count > maxitems )
		COM_FatalError( "LoadBSPFile: too many %s (%d, limit %d)\n", name, count, maxitems );
	memcpy( dest, (byte *)header + l.fileofs, l.filelen );

	return count;
}

// same for records that BSP30 stores with 16-bit fields
template<typename Disk, typename T, typename Convert>
static int CopyArray16( const dlump_t &l, T *dest, int maxitems, const char *name, Convert convert )
{
	if( g_bsp32 )
		return CopyArray( l, dest, maxitems, name );

	std::vector<Disk> disk( l.filelen > 0 ? l.filelen / sizeof( Disk ) : 0 );
	const int count = CopyArray( l, disk.data(), int( disk.size( )), name );

	if( count > maxitems )
		COM_FatalError( "LoadBSPFile: too many %s (%d, limit %d)\n", name, count, maxitems );
	for( int i = 0; i < count; i++ )
		convert( disk[i], dest[i] );

	return count;
}

static void NodeFromDisk( const dnode_t &in, dnode32_t &out )
{
	out.planenum = in.planenum;
	for( int i = 0; i < 2; i++ )
		out.children[i] = in.children[i];
	for( int i = 0; i < 3; i++ )
	{
		out.mins[i] = in.mins[i];
		out.maxs[i] = in.maxs[i];
	}
	out.firstface = in.firstface;
	out.numfaces = in.numfaces;
}

static void LeafFromDisk( const dleaf_t &in, dleaf32_t &out )
{
	out.contents = in.contents;
	out.visofs = in.visofs;
	for( int i = 0; i < 3; i++ )
	{
		out.mins[i] = in.mins[i];
		out.maxs[i] = in.maxs[i];
	}
	out.firstmarksurface = in.firstmarksurface;
	out.nummarksurfaces = in.nummarksurfaces;
	memcpy( out.ambient_level, in.ambient_level, sizeof( out.ambient_level ));
}

static void FaceFromDisk( const dface_t &in, dface32_t &out )
{
	out.planenum = in.planenum;
	out.side = in.side;
	out.firstedge = in.firstedge;
	out.numedges = in.numedges;
	out.texinfo = in.texinfo;
	for( int i = 0; i < MAXLIGHTMAPS; i++ )
		out.styles[i] = in.styles[i];
	out.lightofs = in.lightofs;
}

static void EdgeFromDisk( const dedge_t &in, dedge32_t &out )
{
	out.v[0] = in.v[0];
	out.v[1] = in.v[1];
}

static void MarkFaceFromDisk( const dmarkface_t &in, dmarkface32_t &out )
{
	out = in;
}

static void ClipNodeFromDisk( const dclipnode_t &in, dclipnode32_t &out )
{
	out.planenum = in.planenum;
	out.children[0] = in.children[0];
	out.children[1] = in.children[1];
}

static void WorldLightFromDisk( const dworldlight_t &in, dworldlight32_t &out )
{
	out.emittype = in.emittype;
	out.style = in.style;
	out.flags = in.flags;
	out.falloff = in.falloff;
	for( int i = 0; i < 3; i++ )
	{
		out.origin[i] = in.origin[i];
		out.intensity[i] = in.intensity[i];
		out.normal[i] = in.normal[i];
	}
	out.stopdot = in.stopdot;
	out.stopdot2 = in.stopdot2;
	out.fade = in.fade;
	out.radius = in.radius;
	out.leafnum = in.leafnum;
	out.facenum = in.facenum;
	out.modelnumber = in.modelnumber;
}

static void LeafSampleFromDisk( const dleafsample_t &in, dleafsample32_t &out )
{
	out.ambient = in.ambient;
	for( int i = 0; i < 3; i++ )
		out.origin[i] = in.origin[i];
	out.leafnum = in.leafnum;
}

static int CopyLumpClipnodes( const dlump_t &l )
{
	// BSP30 files with too many clipnodes for 16-bit store them as 32-bit
	const bool wide = g_bsp32 || ( l.filelen % sizeof( dclipnode_t )) || ( l.filelen / sizeof( dclipnode_t )) >= BSP30_MAX_CLIPNODES;

	if( wide )
		return CopyArray( l, g_dclipnodes32, MAX_MAP_CLIPNODES32, "clipnodes" );
	return CopyArray16<dclipnode_t>( l, g_dclipnodes32, MAX_MAP_CLIPNODES32, "clipnodes", ClipNodeFromDisk );
}

/*
=============
LoadBSPFile
=============
*/
void LoadBSPFile( const char *filename )
{
	size_t	filesize;

	// load the file header
	header = (dheader_t *)COM_LoadFile( filename, &filesize );
	if( !header ) COM_FatalError( "couldn't load: %s\n", filename );
	if( Lz4Container::IsContainer( header, filesize ))
	{
		std::vector<uint8_t>	unpacked;
		std::string	error;

		if( !Lz4Container::Unpack( header, filesize, unpacked, error ))
			COM_FatalError( "%s: %s\n", filename, error.c_str());

		Mem_Free( header, C_FILESYSTEM );
		filesize = unpacked.size();
		header = (dheader_t *)Mem_Alloc( filesize + 1, C_FILESYSTEM );
		memcpy( header, unpacked.data(), filesize );
		if( g_bspcompress == BSPCOMPRESS_AUTO )
			g_bspcompress = BSPCOMPRESS_LZ4; // keep a packed map packed
	}

	if (filesize < sizeof(dheader_t))
		COM_FatalError("Truncated BSP header: %s\n", filename);
	g_primextdata.clear();

	g_bsp32 = ( header->version == PXB_VERSION );
	if( header->version == (('1'<<24)+('B'<<16)+('X'<<8)+'P'))
		COM_FatalError( "%s was written by an older pxbsp, build the map again\n", filename );
	if( header->version != BSPVERSION && !g_bsp32 )
		COM_FatalError( "%s is version %i, not %i\n", filename, header->version, BSPVERSION );
	MsgDev( D_REPORT, "loading %s\n", filename );

	const dlump_t *lumps = header->lumps;
	g_nummodels = CopyArray( lumps[LUMP_MODELS], g_dmodels, MAX_MAP_MODELS, "models" );
	g_numvertexes = CopyArray( lumps[LUMP_VERTEXES], g_dvertexes, MAX_MAP_VERTS, "vertexes" );
	g_numplanes = CopyArray( lumps[LUMP_PLANES], g_dplanes, MAX_INTERNAL_MAP_PLANES, "planes" );
	g_numtexinfo = CopyArray( lumps[LUMP_TEXINFO], g_texinfo, MAX_INTERNAL_MAP_TEXINFO, "texinfo" );
	g_numsurfedges = CopyArray( lumps[LUMP_SURFEDGES], g_dsurfedges, MAX_MAP_SURFEDGES, "surfedges" );
	g_numleafs = CopyArray16<dleaf_t>( lumps[LUMP_LEAFS], g_dleafs, MAX_MAP_LEAFS, "leafs", LeafFromDisk );
	g_numnodes = CopyArray16<dnode_t>( lumps[LUMP_NODES], g_dnodes, MAX_MAP_NODES, "nodes", NodeFromDisk );
	g_numfaces = CopyArray16<dface_t>( lumps[LUMP_FACES], g_dfaces, MAX_MAP_FACES, "faces", FaceFromDisk );
	g_nummarksurfaces = CopyArray16<dmarkface_t>( lumps[LUMP_MARKSURFACES], g_dmarksurfaces, MAX_MAP_MARKSURFACES, "marksurfaces", MarkFaceFromDisk );
	g_numedges = CopyArray16<dedge_t>( lumps[LUMP_EDGES], g_dedges, MAX_MAP_EDGES, "edges", EdgeFromDisk );
	g_numclipnodes = CopyLumpClipnodes( lumps[LUMP_CLIPNODES] );
	g_numvisleafs = g_dmodels[0].visleafs;

	g_texdatasize = CopyLump( LUMP_TEXTURES, g_dtexdata, 1 );
	g_visdatasize = CopyArray( lumps[LUMP_VISIBILITY], g_dvisdata, MAX_MAP_VISIBILITY, "visibility" );
	g_lightdatasize = CopyLump( LUMP_LIGHTING, g_dlightdata, 1 );
	g_entdatasize = CopyArray( lumps[LUMP_ENTITIES], g_dentdata, MAX_MAP_ENTSTRING, "entity" );

	dextrahdr_t *extrahdr = (dextrahdr_t *)((byte *)header + sizeof( dheader_t ));

	if( filesize >= sizeof(dheader_t) + sizeof(dextrahdr_t) && extrahdr->id == IDEXTRAHEADER )
	{
		if( extrahdr->version != EXTRA_VERSION )
			COM_FatalError( "BSP is extra version %i, not %i", extrahdr->version, EXTRA_VERSION );

		g_found_extradata = true;

		const dlump_t &extension = extrahdr->lumps[LUMP_EXTDATA_PRIMEXT];
		if (extension.filelen < 0 || extension.fileofs < 0
			|| !BspExtData::Contains(filesize, extension.fileofs, extension.filelen))
			COM_FatalError("Invalid PrimeXT extension lump in %s\n", filename);
		if (extension.filelen)
		{
			const uint8_t *data = reinterpret_cast<const uint8_t *>(header) + extension.fileofs;
			g_primextdata.assign(data, data + extension.filelen);
		}

		// g-cont. copy the extra lumps
		g_normaldatasize = CopyExtraLump( LUMP_VERTNORMALS, g_dnormaldata, 1, header );
		g_deluxdatasize = CopyExtraLump( LUMP_LIGHTVECS, g_ddeluxdata, 1, header );
		g_numcubemaps = CopyArray( extrahdr->lumps[LUMP_CUBEMAPS], g_dcubemaps, MAX_MAP_CUBEMAPS, "cubemaps" );
		g_numfaceinfo = CopyArray( extrahdr->lumps[LUMP_FACEINFO], g_dfaceinfo, MAX_MAP_FACEINFO, "faceinfo" );
		g_numworldlights = CopyArray16<dworldlight_t>( extrahdr->lumps[LUMP_WORLDLIGHTS], g_dworldlights, MAX_MAP_WORLDLIGHTS, "world lights", WorldLightFromDisk );
		g_numleaflights = CopyArray16<dleafsample_t>( extrahdr->lumps[LUMP_LEAF_LIGHTING], g_dleaflights, MAX_MAP_LEAFLIGHTS, "ambient samples", LeafSampleFromDisk );
		g_shadowdatasize = CopyExtraLump( LUMP_SHADOWMAP, g_dshadowdata, 1, header );
		g_vlightdatasize = CopyExtraLump( LUMP_VERTEX_LIGHT, g_dvlightdata, 1, header );
		g_flightdatasize = CopyExtraLump( LUMP_SURFACE_LIGHT, g_dflightdata, 1, header );
		g_vislightdatasize = CopyExtraLump( LUMP_VISLIGHTDATA, g_dvislightdata, 1, header );
	}

	Mem_Free( header, C_FILESYSTEM ); // everything has been copied out
}

//============================================================================

static void WriteBspLump(dlump_t &lump, void *data, int len)
{
	const int64_t position = lseek(wadfile, 0, SEEK_CUR);
	if (position < 0 || len < 0 || position + ((int64_t(len) + 3) & ~int64_t(3)) > INT32_MAX)
		COM_FatalError("BSP lump exceeds signed 32-bit file size limit\n");
	lump.fileofs = int32_t(position);
	lump.filelen = len;
	if (len) SafeWrite(wadfile, data, len);
	// Padding belongs to the file, not the input allocation.
	uint32_t padding = 0;
	if (len & 3) SafeWrite(wadfile, &padding, 4 - (len & 3));
}

void AddLump( int lumpnum, void *data, int len )
{
	WriteBspLump(header->lumps[lumpnum], data, len);
}

static void AddExtraLump( int lumpnum, void *data, int len, dextrahdr_t *header )
{
	WriteBspLump(header->lumps[lumpnum], data, len);
}

static void CheckBSP30Limit( const char *name, int count, int limit )
{
	if( count > limit )
		COM_FatalError( "%d %s exceed the BSP30 limit of %d. Build the map with pxbsp -format pxwm\n", count, name, limit );
}

// Model lighting lumps store the styles as bytes. PXWM worlds do not use these
// lumps, a style that does not fit only has to keep its slot there.
void NarrowStyles( uint8_t *out, const lstyle_t *in )
{
	for( int i = 0; i < MAXLIGHTMAPS; i++ )
		out[i] = (uint8_t)Q_min( in[i], in[i] == LS_NONE ? LS_NONE : LS_UNUSED );
}

// write records that BSP30 stores with 16-bit fields
template<typename Disk, typename T, typename Convert>
static void AddArray16( dlump_t &lump, T *data, int count, const char *name, int limit, Convert convert )
{
	if( g_bsp32 )
	{
		WriteBspLump( lump, data, count * sizeof( T ));
		return;
	}

	CheckBSP30Limit( name, count, limit );
	std::vector<Disk> disk( count );
	if( count ) memset( disk.data(), 0, count * sizeof( Disk ));
	for( int i = 0; i < count; i++ )
		convert( data[i], disk[i] );
	WriteBspLump( lump, disk.data(), count * sizeof( Disk ));
}

static void NodeToDisk( const dnode32_t &in, dnode_t &out )
{
	CheckBSP30Limit( "planes", in.planenum + 1, BSP30_MAX_PLANES );

	out.planenum = in.planenum;
	for( int i = 0; i < 2; i++ )
		out.children[i] = (int16_t)in.children[i];
	for( int i = 0; i < 3; i++ )
	{
		out.mins[i] = (int16_t)in.mins[i];
		out.maxs[i] = (int16_t)in.maxs[i];
	}
	out.firstface = (uint16_t)in.firstface;
	out.numfaces = (uint16_t)in.numfaces;
}

static void LeafToDisk( const dleaf32_t &in, dleaf_t &out )
{
	out.contents = in.contents;
	out.visofs = in.visofs;
	for( int i = 0; i < 3; i++ )
	{
		out.mins[i] = (int16_t)in.mins[i];
		out.maxs[i] = (int16_t)in.maxs[i];
	}
	out.firstmarksurface = (uint16_t)in.firstmarksurface;
	out.nummarksurfaces = (uint16_t)in.nummarksurfaces;
	memcpy( out.ambient_level, in.ambient_level, sizeof( out.ambient_level ));
}

static void FaceToDisk( const dface32_t &in, dface_t &out )
{
	CheckBSP30Limit( "planes", in.planenum + 1, BSP30_MAX_PLANES );
	CheckBSP30Limit( "texinfo", in.texinfo + 1, BSP30_MAX_TEXINFO );

	out.planenum = (uint16_t)in.planenum;
	out.side = (int16_t)in.side;
	out.firstedge = in.firstedge;
	out.numedges = (int16_t)in.numedges;
	out.texinfo = (int16_t)in.texinfo;
	for( int i = 0; i < MAXLIGHTMAPS; i++ )
	{
		CheckBSP30Limit( "light styles", in.styles[i], BSP30_MAX_LIGHTSTYLES );
		out.styles[i] = (uint8_t)in.styles[i];
	}
	out.lightofs = in.lightofs;
}

static void EdgeToDisk( const dedge32_t &in, dedge_t &out )
{
	out.v[0] = (uint16_t)in.v[0];
	out.v[1] = (uint16_t)in.v[1];
}

static void MarkFaceToDisk( const dmarkface32_t &in, dmarkface_t &out )
{
	out = (dmarkface_t)in;
}

static void ClipNodeToDisk( const dclipnode32_t &in, dclipnode_t &out )
{
	out.planenum = in.planenum;
	out.children[0] = (int16_t)in.children[0];
	out.children[1] = (int16_t)in.children[1];
}

static void WorldLightToDisk( const dworldlight32_t &in, dworldlight_t &out )
{
	CheckBSP30Limit( "light styles", in.style, BSP30_MAX_LIGHTSTYLES );
	out.emittype = in.emittype;
	out.style = (uint8_t)in.style;
	out.flags = in.flags;
	out.falloff = in.falloff;
	for( int i = 0; i < 3; i++ )
	{
		out.origin[i] = (int16_t)in.origin[i];
		out.intensity[i] = in.intensity[i];
		out.normal[i] = in.normal[i];
	}
	out.stopdot = in.stopdot;
	out.stopdot2 = in.stopdot2;
	out.fade = in.fade;
	out.radius = in.radius;
	out.leafnum = (int16_t)in.leafnum;
	out.facenum = (uint16_t)in.facenum;
	out.modelnumber = (int16_t)in.modelnumber;
}

static void LeafSampleToDisk( const dleafsample32_t &in, dleafsample_t &out )
{
	out.ambient = in.ambient;
	for( int i = 0; i < 3; i++ )
		out.origin[i] = (int16_t)in.origin[i];
	out.leafnum = (int16_t)in.leafnum;
}

static void AddLumpClipnodes( int lumpnum )
{
	if( g_numclipnodes < BSP30_MAX_CLIPNODES )
		AddArray16<dclipnode_t>( header->lumps[lumpnum], g_dclipnodes32, g_numclipnodes, "clipnodes", BSP30_MAX_CLIPNODES, ClipNodeToDisk );
	else AddLump( lumpnum, g_dclipnodes32, g_numclipnodes * sizeof( dclipnode32_t ));
}

/*
=============
ParseMapFormat
=============
*/
bool ParseMapFormat( const char *name )
{
	if( !Q_stricmp( name, "pxwm" ))
		g_mapformat = MAPFORMAT_PXWM;
	else if( !Q_stricmp( name, "bsp30" ))
		g_mapformat = MAPFORMAT_BSP30;
	else return false;

	return true;
}

/*
=============
CheckFormatOption

handles "-format <fmt>" and "-format=<fmt>"
=============
*/
bool CheckFormatOption( int argc, char **argv, int &i )
{
	const char	*name;

	if( !Q_strncmp( argv[i], "-format=", 8 ))
		name = argv[i] + 8;
	else if( !Q_strcmp( argv[i], "-format" ))
		name = ( i + 1 < argc ) ? argv[++i] : "";
	else return false;

	if( !ParseMapFormat( name ))
		COM_FatalError( "unknown output format \"%s\", use bsp30 or pxwm\n", name );

	return true;
}

/*
=============
CheckCompressOption

handles "-lz4" and "-nolz4"
=============
*/
bool CheckCompressOption( const char *arg )
{
	if( !Q_strcmp( arg, "-lz4" ))
		g_bspcompress = BSPCOMPRESS_LZ4;
	else if( !Q_strcmp( arg, "-nolz4" ))
		g_bspcompress = BSPCOMPRESS_NONE;
	else return false;

	return true;
}

/*
=============
PackBSPFile
=============
*/
static void PackBSPFile( const char *filename )
{
	std::vector<uint8_t>	data, packed;
	std::string	error;

	if( g_compatibility_mode == CompatibilityMode::GoldSrc )
	{
		MsgDev( D_ERROR, "%s is not packed, GoldSrc can't load LZ4 maps\n", filename );
		return;
	}

	if( !Lz4Container::ReadFile( filename, data, error )
		|| !Lz4Container::Pack( data.data(), data.size(), packed, error )
		|| !Lz4Container::WriteFile( filename, packed, error ))
		COM_FatalError( "%s: %s\n", filename, error.c_str());

	Msg( "packed %s with LZ4: %s of %s\n", filename, Q_memprint( packed.size()), Q_memprint( data.size()));
}

/*
=============
SetMapSource

map name of the command line without extension, .pxwm and .bsp select the format
=============
*/
void SetMapSource( const char *arg, char *source, size_t size )
{
	const char	*ext;

	Q_strncpy( source, COM_ExpandArg( arg ), size );
	ext = COM_FileExtension( source );

	if( g_mapformat == MAPFORMAT_AUTO )
	{
		if( !Q_stricmp( ext, "pxwm" ) || !Q_stricmp( ext, "pxb" ))
			g_mapformat = MAPFORMAT_PXWM;
		else if( !Q_stricmp( ext, "bsp" ))
			g_mapformat = MAPFORMAT_BSP30;
	}

	COM_StripExtension( source );
}

/*
=============
IsPXWMSource

true when the previous compile step was made for a PXWM map
=============
*/
bool IsPXWMSource( const char *source )
{
	std::error_code	ec, ec_bsp;

	if( g_mapformat != MAPFORMAT_AUTO )
		return ( g_mapformat == MAPFORMAT_PXWM );

	const std::string	name = source;
	const auto	bsp = std::filesystem::last_write_time( name + ".bsp", ec_bsp );
	const auto	pxb = std::filesystem::last_write_time( name + ".pxb", ec );

	if( ec ) // finished map without its bake file
		return ec_bsp && COM_FileExists( va( "%s.pxwm", source ));

	return ec_bsp || pxb >= bsp;
}

/*
=============
HasPXWMBakeFile

pxcsg already writes a .pxb, but only pxbsp adds the leafs and faces
=============
*/
bool HasPXWMBakeFile( const char *source )
{
	dheader_t	hdr;
	bool	result = false;
	FILE	*f = fopen( va( "%s.pxb", source ), "rb" );

	if( !f ) return false;

	if( fread( &hdr, sizeof( hdr ), 1, f ) == 1 )
		result = ( hdr.lumps[LUMP_LEAFS].filelen > 0 );
	fclose( f );

	return result;
}

/*
=============
WriteBSPFile

Swaps the bsp file in place, so it should not be referenced again
=============
*/
void WriteBSPFile( const char *filename )
{		
	dextrahdr_t	outextrahdr;
	dextrahdr_t	*extrahdr;

	header = &outheader;
	memset( header, 0, sizeof( dheader_t ));
	extrahdr = &outextrahdr;
	memset( extrahdr, 0, sizeof( dextrahdr_t ));
	
	header->version = g_bsp32 ? PXB_VERSION : BSPVERSION;
	extrahdr->id = IDEXTRAHEADER;
	extrahdr->version = EXTRA_VERSION;

	// Explicit map-origin marker: the extended header itself is also written
	// for GoldSrc-compatibility BSPs, so the game must not infer PrimeXT from
	// its presence alone. Vanilla/GoldSrc maps intentionally lack this chunk.
	uint8_t mapFormat[4] = {};
	const bool isPrimeXTMap = (g_compatibility_mode == CompatibilityMode::PrimeXT);
	if (isPrimeXTMap)
	{
		BspExtData::Write32(mapFormat, BspExtData::MapFlagPrimeXT);
		SetPrimeXTChunk(BspExtData::MapFormatChunk, BspExtData::MapFormatVersion, mapFormat, sizeof(mapFormat));
	}
	else
	{
		SetPrimeXTChunk(BspExtData::MapFormatChunk, BspExtData::MapFormatVersion, nullptr, 0);
	}
	
	// pxcsg does not know the output format yet and writes a BSP without faces
	if( !g_bsp32 && g_numfaces )
	{
		CheckBSP30Limit( "vertexes", g_numvertexes, BSP30_MAX_VERTS );
		CheckBSP30Limit( "models", g_nummodels, BSP30_MAX_MODELS );
		CheckBSP30Limit( "bytes of entity text", g_entdatasize, BSP30_MAX_ENTSTRING );
	}

	wadfile = SafeOpenWrite( filename );
	SafeWrite( wadfile, header, sizeof( dheader_t ));		// overwritten later
	SafeWrite( wadfile, extrahdr, sizeof( dextrahdr_t ));	// overwritten later

	AddLump( LUMP_PLANES, g_dplanes, g_numplanes * sizeof( dplane_t ));
	AddArray16<dleaf_t>( header->lumps[LUMP_LEAFS], g_dleafs, g_numleafs, "leafs", BSP30_MAX_LEAFS, LeafToDisk );
	AddLump( LUMP_VERTEXES, g_dvertexes, g_numvertexes * sizeof( dvertex_t ));
	AddArray16<dnode_t>( header->lumps[LUMP_NODES], g_dnodes, g_numnodes, "nodes", BSP30_MAX_NODES, NodeToDisk );
	AddLump( LUMP_TEXINFO, g_texinfo, g_numtexinfo * sizeof( dtexinfo_t ));
	AddArray16<dface_t>( header->lumps[LUMP_FACES], g_dfaces, g_numfaces, "faces", BSP30_MAX_FACES, FaceToDisk );
	AddArray16<dmarkface_t>( header->lumps[LUMP_MARKSURFACES], g_dmarksurfaces, g_nummarksurfaces, "marksurfaces", BSP30_MAX_MARKSURFACES, MarkFaceToDisk );
	AddLump( LUMP_SURFEDGES, g_dsurfedges, g_numsurfedges * sizeof( dsurfedge_t ));
	AddArray16<dedge_t>( header->lumps[LUMP_EDGES], g_dedges, g_numedges, "edges", MAX_MAP_EDGES, EdgeToDisk );
	AddLump( LUMP_MODELS, g_dmodels, g_nummodels * sizeof( dmodel_t ));
	AddLumpClipnodes( LUMP_CLIPNODES );

	AddLump( LUMP_LIGHTING, g_dlightdata, g_lightdatasize );
	AddLump( LUMP_VISIBILITY, g_dvisdata, g_visdatasize );
	AddLump( LUMP_ENTITIES, g_dentdata, g_entdatasize );
	AddLump( LUMP_TEXTURES, g_dtexdata, g_texdatasize );

	AddExtraLump( LUMP_VERTNORMALS,  g_dnormaldata,   g_normaldatasize,                           extrahdr );
	AddExtraLump( LUMP_LIGHTVECS,    g_ddeluxdata,    g_deluxdatasize,                            extrahdr );
	AddExtraLump( LUMP_CUBEMAPS,     g_dcubemaps,     g_numcubemaps * sizeof( dcubemap_t ),       extrahdr );
	AddExtraLump( LUMP_FACEINFO,     g_dfaceinfo,     g_numfaceinfo * sizeof( dfaceinfo_t ),      extrahdr );
	AddArray16<dworldlight_t>( extrahdr->lumps[LUMP_WORLDLIGHTS], g_dworldlights, g_numworldlights, "world lights", BSP30_MAX_WORLDLIGHTS, WorldLightToDisk );
	AddExtraLump( LUMP_SHADOWMAP,    g_dshadowdata,   g_shadowdatasize,                           extrahdr );
	AddArray16<dleafsample_t>( extrahdr->lumps[LUMP_LEAF_LIGHTING], g_dleaflights, g_numleaflights, "ambient samples", MAX_MAP_LEAFLIGHTS, LeafSampleToDisk );
	AddExtraLump( LUMP_VERTEX_LIGHT, g_dvlightdata,   g_vlightdatasize,                           extrahdr );
	AddExtraLump( LUMP_SURFACE_LIGHT,g_dflightdata,   g_flightdatasize,                           extrahdr );
	if( !g_bsp32 ) // only used by the BSP30 renderer
		AddExtraLump( LUMP_VISLIGHTDATA, g_dvislightdata, g_vislightdatasize, extrahdr );
	AddExtraLump( LUMP_EXTDATA_PRIMEXT, g_primextdata.data(), int(g_primextdata.size()), extrahdr );

	lseek( wadfile, 0, SEEK_SET );
	SafeWrite( wadfile, header, sizeof( dheader_t ));
	SafeWrite( wadfile, extrahdr, sizeof( dextrahdr_t ));

	close( wadfile );
	g_primextdata.clear();

	// a .pxb is only read by the next tool
	if( g_bspcompress == BSPCOMPRESS_LZ4 && !g_bsp32 )
		PackBSPFile( filename );

	if( g_dvislightdata ) Mem_Free( g_dvislightdata );
	if( g_dlightdata ) Mem_Free( g_dlightdata );
	if( g_ddeluxdata ) Mem_Free( g_ddeluxdata );
	if( g_dshadowdata ) Mem_Free( g_dshadowdata );
	if( g_dvlightdata ) Mem_Free( g_dvlightdata );
	if( g_dflightdata ) Mem_Free( g_dflightdata );
	if( g_dnormaldata ) Mem_Free( g_dnormaldata );
	if( g_dtexdata ) Mem_Free( g_dtexdata );

	g_dvislightdata = NULL;
	g_dlightdata = NULL;
	g_ddeluxdata = NULL;
	g_dshadowdata = NULL;
	g_dvlightdata = NULL;
	g_dflightdata = NULL;
	g_dnormaldata = NULL;
	g_dtexdata = NULL;
}

//============================================================================

#define ENTRIES(a)		(sizeof(a)/sizeof(*(a)))
#define ENTRYSIZE(a)	(sizeof(*(a)))

constexpr int BLOCK_WIDTH_GOLDSRC = 128;
constexpr int BLOCK_HEIGHT_GOLDSRC = 128;

struct lightmapblock_t
{
	lightmapblock_t *next;
	bool used;
	int allocated[BLOCK_WIDTH_GOLDSRC];
};

static void GetFaceExtentsSpecial(int facenum, int mins_out[2], int maxs_out[2])
{
	dface32_t *f;
	dtexinfo_t *tex;
	float mins[2], maxs[2];
	int bmins[2], bmaxs[2];

	f = &g_dfaces[facenum];
	mins[0] = mins[1] = 999999;
	maxs[0] = maxs[1] = -999999;
	tex = &g_texinfo[f->texinfo];

	for (int i = 0; i < f->numedges; i++)
	{
		dvertex_t *v;
		int e = g_dsurfedges[f->firstedge + i];
		if (e >= 0) {
			v = &g_dvertexes[g_dedges[e].v[0]];
		}
		else {
			v = &g_dvertexes[g_dedges[-e].v[1]];
		}
		for (int j = 0; j < 2; j++)
		{
			auto calculatePointVecsProduct = [](const float *point, const float *vecs) {
				double val, tmp;
				val = (double)point[0] * (double)vecs[0];
				tmp = (double)point[1] * (double)vecs[1];
				val = val + tmp;
				tmp = (double)point[2] * (double)vecs[2];
				val = val + tmp;
				val = val + (double)vecs[3];
				return (float)val;
			};

			float val = calculatePointVecsProduct(v->point, tex->vecs[j]);
			if (val < mins[j])
			{
				mins[j] = val;
			}
			if (val > maxs[j])
			{
				maxs[j] = val;
			}
		}
	}

	for (int i = 0; i < 2; i++)
	{
		bmins[i] = (int)floor(mins[i] / TEXTURE_STEP);
		bmaxs[i] = (int)ceil(maxs[i] / TEXTURE_STEP);
	}

	for (int i = 0; i < 2; i++)
	{
		mins_out[i] = bmins[i];
		maxs_out[i] = bmaxs[i];
	}
}

static void DoAllocBlock(lightmapblock_t *blocks, int w, int h)
{
	if (w < 1 || h < 1) {
		COM_FatalError("DoAllocBlock: internal error");
	}

	for (lightmapblock_t *block = blocks; block; block = block->next)
	{
		int x, y;
		int best = BLOCK_HEIGHT_GOLDSRC;
		for (int i = 0; i < BLOCK_WIDTH_GOLDSRC - w; i++)
		{
			int j, best2 = 0;
			for (j = 0; j < w; j++)
			{
				if (block->allocated[i + j] >= best)
					break;
				if (block->allocated[i + j] > best2)
					best2 = block->allocated[i + j];
			}
			if (j == w)
			{
				x = i;
				y = best = best2;
			}
		}

		if (best + h <= BLOCK_HEIGHT_GOLDSRC)
		{
			block->used = true;
			for (int i = 0; i < w; i++)
			{
				block->allocated[x + i] = best + h;
			}
			return;
		}

		if (!block->next)
		{
			// need to allocate a new block
			if (!block->used)
			{
				MsgDev(D_WARN, "CountBlocks: invalid extents %dx%d", w, h);
				return;
			}
			block->next = (lightmapblock_t *)malloc(sizeof(lightmapblock_t));
			ASSERT(block->next != NULL);
			memset(block->next, 0, sizeof(lightmapblock_t));
		}
	}
}

static int CountBlocks()
{
	lightmapblock_t *blocks = (lightmapblock_t *)malloc(sizeof(lightmapblock_t));
	ASSERT(blocks != NULL);
	memset(blocks, 0, sizeof(lightmapblock_t));

	for (int k = 0; k < g_numfaces; k++)
	{
		vec3_t point;
		int extents[2];
		int bmins[2], bmaxs[2];
		dface32_t *f = &g_dfaces[k];
		const char *texname = GetTextureByTexinfo(f->texinfo);

		if (!Q_strncmp(texname, "sky", 3) // sky, no lightmap allocation
			|| !Q_strncmp(texname, "!", 1) || !Q_strnicmp(texname, "water", 5) || !Q_strnicmp(texname, "laser", 5) // water, no lightmap allocation
			|| (g_texinfo[f->texinfo].flags & TEX_SPECIAL) // AAATRIGGER or something related
			)
		{
			continue;
		}

		GetFaceExtentsSpecial(k, bmins, bmaxs);
		for (int i = 0; i < 2; i++) {
			extents[i] = (bmaxs[i] - bmins[i]) * TEXTURE_STEP;
		}

		VectorClear(point);
		if (f->numedges > 0)
		{
			int e = g_dsurfedges[f->firstedge];
			dvertex_t *v = &g_dvertexes[g_dedges[abs(e)].v[e >= 0 ? 0 : 1]];
			VectorCopy(v->point, point);
		}

		if (extents[0] < 0 || extents[1] < 0 || extents[0] > Q_max(512, MAX_SURFACE_EXTENT * TEXTURE_STEP) || extents[1] > Q_max(512, MAX_SURFACE_EXTENT * TEXTURE_STEP))
			// the default restriction from the engine is 512, but place 'max (512, MAX_SURFACE_EXTENT * TEXTURE_STEP)' here in case someone raise the limit
		{
			MsgDev(D_WARN, "Bad surface extents %d/%d at position (%.0f,%.0f,%.0f)", extents[0], extents[1], point[0], point[1], point[2]);
			continue;
		}
		DoAllocBlock(blocks, (extents[0] / TEXTURE_STEP) + 1, (extents[1] / TEXTURE_STEP) + 1);
	}

	int count = 0;
	for (lightmapblock_t *next = nullptr; blocks; blocks = next)
	{
		if (blocks->used) {
			count++;
		}
		next = blocks->next;
		free(blocks);
	}
	return count;
}

// =====================================================================================
//  ArrayUsage
//      blah
// =====================================================================================
static int ArrayUsage( const char *szItem, const int items, const int maxitems, const int itemsize )
{
	float	percentage = maxitems ? items * 100.0 / maxitems : 0.0;

	Msg("%-13s %7i/%-7i %8i/%-8i (%4.1f%%)\n", szItem, items, maxitems, items * itemsize, maxitems * itemsize, percentage );

	return items * itemsize;
}

// =====================================================================================
//  GlobUsage
//      pritn out global ussage line in chart
// =====================================================================================
static int GlobUsage( const char *szItem, const int itemstorage, const int maxstorage )
{
	float	percentage = maxstorage ? itemstorage * 100.0 / maxstorage : 0.0;

	Msg("%-13s    [variable]   %8i/%-8i (%4.1f%%)\n", szItem, itemstorage, maxstorage, percentage );

	return itemstorage;
}

/*
=============
PrintBSPFileSizes

Dumps info about current file
=============
*/
void PrintBSPFileSizes(bool goldsrcCompatibility)
{
	int	numtextures = g_texdatasize ? ((dmiptexlump_t*)g_dtexdata)->nummiptex : 0;
	int	totalmemory = 0;

	Msg("\n");
	Msg("Object names  Objects/Maxobjs  Memory / Maxmem  Fullness\n");
	Msg("------------  ---------------  ---------------  --------\n");

	totalmemory += ArrayUsage("models", g_nummodels, goldsrcCompatibility ? 400 : ENTRIES(g_dmodels), ENTRYSIZE(g_dmodels));
	totalmemory += ArrayUsage("planes", g_numplanes, goldsrcCompatibility ? 32767 : (g_bsp32 ? ENTRIES(g_dplanes) : BSP30_MAX_PLANES), ENTRYSIZE(g_dplanes));
	totalmemory += ArrayUsage("vertexes", g_numvertexes, (g_bsp32 ? ENTRIES(g_dvertexes) : BSP30_MAX_VERTS), ENTRYSIZE(g_dvertexes));
	totalmemory += ArrayUsage("nodes", g_numnodes, (g_bsp32 ? ENTRIES(g_dnodes) : BSP30_MAX_NODES), ENTRYSIZE(g_dnodes));
	totalmemory += ArrayUsage("texinfos", g_numtexinfo, goldsrcCompatibility ? 8192 : (g_bsp32 ? ENTRIES(g_texinfo) : BSP30_MAX_TEXINFO), ENTRYSIZE(g_texinfo));
	totalmemory += ArrayUsage("faces", g_numfaces, (g_bsp32 ? ENTRIES(g_dfaces) : BSP30_MAX_FACES), ENTRYSIZE(g_dfaces));
	totalmemory += ArrayUsage("clipnodes", g_numclipnodes, (g_bsp32 ? ENTRIES(g_dclipnodes32) : BSP30_MAX_CLIPNODES), ENTRYSIZE(g_dclipnodes32));
	totalmemory += ArrayUsage("leaves", g_numleafs, goldsrcCompatibility ? 8192 : (g_bsp32 ? ENTRIES(g_dleafs) : BSP30_MAX_LEAFS), ENTRYSIZE(g_dleafs));
	totalmemory += ArrayUsage("marksurfaces", g_nummarksurfaces, (g_bsp32 ? ENTRIES(g_dmarksurfaces) : BSP30_MAX_MARKSURFACES), ENTRYSIZE(g_dmarksurfaces));
	totalmemory += ArrayUsage("surfedges", g_numsurfedges, goldsrcCompatibility ? 512000 : ENTRIES(g_dsurfedges), ENTRYSIZE(g_dsurfedges));
	totalmemory += ArrayUsage("edges", g_numedges, goldsrcCompatibility ? 256000 : ENTRIES(g_dedges), ENTRYSIZE(g_dedges));

	if (goldsrcCompatibility) {
		// alloc block limit presented only for GoldSrc engine
		ArrayUsage("alloc block", CountBlocks(), 64, 0);
	}

	totalmemory += GlobUsage("texdata", g_texdatasize, MAX_MAP_MIPTEX);
	totalmemory += GlobUsage("lightdata", g_lightdatasize, MAX_MAP_LIGHTING);
	totalmemory += GlobUsage("visdata", g_visdatasize, sizeof(g_dvisdata));
	totalmemory += GlobUsage("entdata", g_entdatasize, sizeof(g_dentdata));

	if (g_found_extradata)
	{
		totalmemory += GlobUsage("normals", g_normaldatasize, MAX_MAP_LIGHTING);
		totalmemory += GlobUsage("deluxdata", g_deluxdatasize, MAX_MAP_LIGHTING);
		totalmemory += ArrayUsage("cubemaps", g_numcubemaps, ENTRIES(g_dcubemaps), ENTRYSIZE(g_dcubemaps));
		totalmemory += ArrayUsage("faceinfo", g_numfaceinfo, ENTRIES(g_dfaceinfo), ENTRYSIZE(g_dfaceinfo));
		totalmemory += ArrayUsage("direct lights", g_numworldlights, (g_bsp32 ? ENTRIES(g_dworldlights) : BSP30_MAX_WORLDLIGHTS), ENTRYSIZE(g_dworldlights));
		totalmemory += ArrayUsage("ambient cubes", g_numleaflights, ENTRIES(g_dleaflights), ENTRYSIZE(g_dleaflights));
		totalmemory += GlobUsage("occlusion", g_shadowdatasize, MAX_MAP_LIGHTING / 3);
		totalmemory += GlobUsage("vertexlight", g_vlightdatasize, MAX_MAP_LIGHTING);
		totalmemory += GlobUsage("vislightdata", g_vislightdatasize, MAX_MAP_VISLIGHTDATA);
	}

	Msg("=== Total BSP file data space used: %s ===\n", Q_memprint(totalmemory));
}

int GetSurfaceExtent( const dtexinfo_t *tex )
{
	ASSERT( tex != NULL );

	if( FBitSet( tex->flags, TEX_EXTRA_LIGHTMAP ))
		return MAX_EXTRA_EXTENTS;

	if( tex->faceinfo == -1 )
		return MAX_SURFACE_EXTENT;

	int max_extent = g_dfaceinfo[tex->faceinfo].max_extent;

	// check bounds
	if( max_extent >= MIN_CUSTOM_SURFACE_EXTENT && max_extent <= MAX_CUSTOM_SURFACE_EXTENT )
		return max_extent;

	return MAX_SURFACE_EXTENT;
}

int GetSurfaceExtent( const dface32_t *f )
{
	ASSERT( f != NULL );

	return GetSurfaceExtent( &g_texinfo[f->texinfo] );
}

int GetTextureStep( const dtexinfo_t *tex, bool force )
{
	ASSERT( tex != NULL );

	if( !force && FBitSet( tex->flags, TEX_WORLD_LUXELS ))
		return 1;

	if( FBitSet( tex->flags, TEX_EXTRA_LIGHTMAP ))
		return TEXTURE_EXTRA_STEP;

	if( tex->faceinfo == -1 )
		return TEXTURE_STEP;

	int texture_step = g_dfaceinfo[tex->faceinfo].texture_step;

	// check bounds
	if( texture_step >= MIN_CUSTOM_TEXTURE_STEP && texture_step <= MAX_CUSTOM_TEXTURE_STEP )
		return texture_step;

	return TEXTURE_STEP;
}

int GetTextureStep( const dface32_t *f, bool force )
{
	ASSERT( f != NULL );

	return GetTextureStep( &g_texinfo[f->texinfo], force );
}

word GetSurfaceGroupId( const dtexinfo_t *tex )
{
	ASSERT( tex != NULL );

	if( tex->faceinfo == -1 )
		return 0;

	return (word)g_dfaceinfo[tex->faceinfo].groupid;
}

word GetSurfaceGroupId( const dface32_t *f )
{
	ASSERT( f != NULL );

	return GetSurfaceGroupId( &g_texinfo[f->texinfo] );
}

const char *GetTextureByTexinfo( int texinfo )
{
	if( texinfo != -1 )
	{
		dtexinfo_t *info = &g_texinfo[texinfo];
		int ofs = ((dmiptexlump_t*)g_dtexdata)->dataofs[info->miptex];
		miptex_t *miptex = (miptex_t*)(&g_dtexdata[ofs]);

		return miptex->name;
	}

	return "";
}

const char *ContentsToString( int type )
{
	switch( type )
	{
	case CONTENTS_EMPTY:
		return "EMPTY";
	case CONTENTS_SOLID:
		return "SOLID";
	case CONTENTS_WATER:
		return "WATER";
	case CONTENTS_SLIME:
		return "SLIME";
	case CONTENTS_LAVA:
		return "LAVA";
	case CONTENTS_SKY:
		return "SKY";
	case CONTENTS_ORIGIN:
		return "ORIGIN";
	case CONTENTS_TRANSLUCENT:
		return "TRANSLUCENT";
	default:
		return "UNKNOWN";
	}
}

int GetFaceContents( const char *name )
{
	if( !Q_strnicmp( name, "SKY", 3 ))
		return CONTENTS_SKY;

	if( name[0] == '!' || name[0] == '*' )
	{
		if( !Q_strnicmp( name + 1, "lava", 4 ))
			return CONTENTS_LAVA;
		else if( !Q_strnicmp( name + 1, "slime", 5 ))
			return CONTENTS_SLIME;
		return CONTENTS_WATER; // otherwise it's water
	}

	if( !Q_strnicmp( name, "water", 5 ))
		return CONTENTS_WATER;

	return CONTENTS_SOLID;
}

void MakeAxial( float normal[3] )
{
	int	i, type;

	for( type = 0; type < 3; type++ )
	{
		if( fabs( normal[type] ) > 0.9999f )
			break;
	}

	// make positive and pure axial
	for( i = 0; i < 3 && type != 3; i++ )
	{
		if( i == type )
			normal[i] = 1.0f;
		else normal[i] = 0.0f;
	}
}

void LightMatrixFromTexMatrix( const dtexinfo_t *tx, float lmvecs[2][4] )
{
	vec_t	lmscale = TEXTURE_STEP;

	if( tx->faceinfo != -1 )
	{
		int	texture_step = g_dfaceinfo[tx->faceinfo].texture_step;

		// check bounds
		if( texture_step >= MIN_CUSTOM_TEXTURE_STEP && texture_step <= MAX_CUSTOM_TEXTURE_STEP )
			lmscale = texture_step;
	}

	// copy texmatrix into lightmap matrix fisrt
	for( int i = 0; i < 2; i++ )
	{
		for( int j = 0; j < 4; j++ )
		{
			lmvecs[i][j] = tx->vecs[i][j];
		}
	}

	if( !FBitSet( tx->flags, TEX_WORLD_LUXELS ))
		return; // just use texmatrix

	VectorNormalize2( lmvecs[0] );
	VectorNormalize2( lmvecs[1] );

	if( FBitSet( tx->flags, TEX_AXIAL_LUXELS ))
	{
		MakeAxial( lmvecs[0] );
		MakeAxial( lmvecs[1] );
	}

	// put the lighting origin at center the poly
	VectorScale( lmvecs[0], (1.0 / lmscale), lmvecs[0] );
	VectorScale( lmvecs[1], -(1.0 / lmscale), lmvecs[1] );

	lmvecs[0][3] = lmscale * 0.5;
	lmvecs[1][3] = -lmscale * 0.5;
}

/*
=================
MapPlaneTypeForNormal
=================
*/
int MapPlaneTypeForNormal( const vec3_t normal )
{
	vec_t	ax, ay, az;

	ax = fabs( normal[0] );
	ay = fabs( normal[1] );
	az = fabs( normal[2] );

	if(( ax > 1.0 - DIR_EPSILON ) && ( ay < DIR_EPSILON ) && ( az < DIR_EPSILON ))
		return PLANE_X;

	if(( ay > 1.0 - DIR_EPSILON ) && ( az < DIR_EPSILON ) && ( ax < DIR_EPSILON ))
		return PLANE_Y;

	if(( az > 1.0 - DIR_EPSILON ) && ( ax < DIR_EPSILON ) && ( ay < DIR_EPSILON ))
		return PLANE_Z;

	return PLANE_NONAXIAL;
}

/*
================
SnapNormal
================
*/
int SnapNormal( vec3_t normal )
{
	int	type = MapPlaneTypeForNormal( normal );
	bool	renormalize = false;

	// snap normal to nearest axial if possible
	if( type <= PLANE_LAST_AXIAL )
	{
		for( int i = 0; i < 3; i++ )
		{
			if( i == type )
				normal[i] = normal[i] > 0 ? 1 : -1;
			else normal[i] = 0;
		}
		renormalize = true;
	}
	else
	{
		for( int i = 0; i < 3; i++ )
		{
			if( fabs( fabs( normal[i] ) - 0.707106 ) < DIR_EPSILON )
			{
				normal[i] = normal[i] > 0 ? 0.707106 : -0.707106;
				renormalize = true;
			}
		}
	}

	if( renormalize )
		VectorNormalize( normal );

	return type;
}

void StripTrailing( char *e )
{
	char	*s;

	s = e + Q_strlen( e ) - 1;

	while( s >= e && *s <= 32 )
	{
		*s = 0;
		s--;
	}
}

/*
================
InsertLinkBefore
================
*/
void InsertLinkBefore( epair_t *e, entity_t *mapent )
{
	e->next = NULL;

	if( mapent->epairs != NULL )
	{
		e->prev = mapent->tail;
		mapent->tail->next = e;
		mapent->tail = e;
	}
	else
	{
		mapent->epairs = mapent->tail = e;
		e->prev = NULL;
	}
}

/*
================
UnlinkEpair
================
*/
void UnlinkEpair( epair_t *e, entity_t *mapent )
{
	if( e->prev ) e->prev->next = e->next;
	else mapent->epairs = e->next;

	if( e->next ) e->next->prev = e->prev;
	else mapent->tail = e->prev;

	e->prev = e->next = e;
}

/*
=================
ParseEpair
=================
*/
epair_t *ParseEpair( void )
{
	const char	*ext;
	epair_t		*e;

	e = (epair_t *)Mem_Alloc( sizeof( epair_t ), C_EPAIR );

	if( Q_strlen( token ) >= ( MAX_KEY - 1 ))
		COM_FatalError( "ParseEpair: 'key' token too long\n" );

	e->key = copystring( token );
	GetToken( false );

	if( Q_strlen( token ) >= ( MAX_VALUE - 1 ))
		COM_FatalError( "ParseEpair: 'value' token too long\n" );
	ext = COM_FileExtension( token );

	if( !Q_stricmp( ext, "wav" ) || !Q_stricmp( ext, "mdl" ) || !Q_stricmp( ext, "bsp" )) 
		COM_FixSlashes( token );
	e->value = copystring( token );

	// strip trailing spaces
	StripTrailing( e->key );
	StripTrailing( e->value );

	return e;
}

/*
=================
ParseEpair
=================
*/
void CopyEpairs( entity_t *dst, entity_t *src )
{
	epair_t	*ep, *ep2;

	for( ep = src->epairs; ep; ep = ep->next )
	{
		ep2 = (epair_t *)Mem_Alloc( sizeof( epair_t ), C_EPAIR );
		ep2->key = copystring( ep->key );
		ep2->value = copystring( ep->value );
		InsertLinkBefore( ep2, dst );
	}
}

/*
================
ParseEntity
================
*/
bool ParseEntity( void )
{
	entity_t	*mapent;
	epair_t	*e;

	if( !GetToken( true ))
		return false;

	if( Q_strcmp( token, "{" ))
	{
		if( g_numentities == 0 )
			COM_FatalError( "ParseEntity: '{' not found\n" );
		else return false;	// probably entity string is broken at the end
	}

	if( g_numentities == MAX_MAP_ENTITIES )
		COM_FatalError( "MAX_MAP_ENTITIES limit exceeded\n" );

	mapent = &g_entities[g_numentities];
	g_numentities++;

	do
	{
		if( !GetToken( true ))
			COM_FatalError( "ParseEntity: EOF without closing brace\n" );

		if( !Q_strcmp( token, "}" ))
			break;

		e = ParseEpair();
		InsertLinkBefore( e, mapent );

	} while( 1 );

	return true;
}

/*
================
ParseEntities

Parses the dentdata string into entities
================
*/
void ParseEntities( void )
{
	ParseFromMemory( g_dentdata, g_entdatasize );
	g_numentities = 0;

	while( ParseEntity( ));
}

/*
================
FreeEntity

release all the entity data
================
*/
void FreeEntity( entity_t *mapent )
{
	epair_t	*ep, *next;

	for( ep = mapent->epairs; ep != NULL; ep = next )
	{
		next = ep->next;
		freestring( ep->key );
		freestring( ep->value );
		Mem_Free( ep, C_EPAIR );
	}

	if( mapent->cache ) Mem_Free( mapent->cache );
	mapent->epairs = mapent->tail = NULL;
	mapent->cache = NULL;
}

/*
================
FreeEntities

release all the dynamically allocated data
================
*/
void FreeEntities( void )
{
	for( int i = 0; i < g_numentities; i++ )
	{
		FreeEntity( &g_entities[i] );
	}
}

/*
================
UnparseEntities

Generates the dentdata string from all the entities
================
*/
void UnparseEntities( void )
{
	char	*buf, *end;
	char	line[2048];
	char	key[1024], value[1024];
	epair_t	*ep;

	buf = g_dentdata;
	end = buf;
	*end = 0;

	for( int i = 0; i < g_numentities; i++ )
	{
		entity_t	*ent = &g_entities[i];
		if( !ent->epairs ) continue;	// ent got removed

		Q_strcat( end, "{\n" );
		end += 2;

		for( ep = ent->epairs; ep; ep = ep->next )
		{
			Q_strncpy( key, ep->key, sizeof( key ));
			StripTrailing( key );
			Q_strncpy( value, ep->value, sizeof( value ));
			StripTrailing( value );

			Q_snprintf( line, sizeof( line ), "\"%s\" \"%s\"\n", key, value );
			Q_strcat( end, line );
			end += Q_strlen( line );
		}

		Q_strcat( end, "}\n" );
		end += 2;

		if( end > ( buf + MAX_MAP_ENTSTRING ))
			COM_FatalError( "Entity text too long\n" );
	}

	g_entdatasize = end - buf + 1; // write term
}

void RemoveKey( entity_t *ent, const char *key )
{
	epair_t	*ep;

	for( ep = ent->epairs; ep; ep = ep->next )
	{
		if( !Q_strcmp( ep->key, key ))
		{
			freestring( ep->key );
			freestring( ep->value );
			UnlinkEpair( ep, ent );
			Mem_Free( ep, C_EPAIR );
			return;
		}
	}
}

void RenameKey( entity_t *ent, const char *key, const char *name )
{
	epair_t	*ep;

	for( ep = ent->epairs; ep; ep = ep->next )
	{
		if( !Q_strcmp( ep->key, key ))
		{
			freestring( ep->key );
			ep->key = copystring( name );
			return;
		}
	}
	// otherwise we using SetKeyValue as well
}

void SetKeyValue( entity_t *ent, const char *key, const char *value )
{
	epair_t	*ep;

	for( ep = ent->epairs; ep; ep = ep->next )
	{
		if( !Q_strcmp( ep->key, key ))
		{
			freestring( ep->value );
			ep->value = copystring( value );
			return;
		}
	}

	ep = (epair_t *)Mem_Alloc( sizeof( epair_t ), C_EPAIR );
	ep->key = copystring( key );
	ep->value = copystring( value );
	InsertLinkBefore( ep, ent );
}

char *ValueForKey( entity_t *ent, const char *key, bool check )
{
	epair_t	*ep;

	for( ep = ent->epairs; ep; ep = ep->next )
	{
		if( !Q_strcmp( ep->key, key ))
			return ep->value;
	}

	if( check )
		return NULL;
	return "";
}

vec_t FloatForKey( entity_t *ent, const char *key )
{
	return atof( ValueForKey( ent, key ));
}

int IntForKey( entity_t *ent, const char *key )
{
	return atoi( ValueForKey( ent, key ));
}

bool BoolForKey( entity_t *ent, const char *key )
{
	if( atoi( ValueForKey( ent, key )))
		return true;
	return false;
}

int GetVectorForKey( entity_t *ent, const char *key, vec3_t vec )
{
	double	v1, v2, v3;
	int	count;
	char	*k;

	k = ValueForKey( ent, key );

	// scanf into doubles, then assign, so it is vec_t size independent
	v1 = v2 = v3 = 0;

	count = sscanf( k, "%lf %lf %lf", &v1, &v2, &v3 );

	vec[0] = v1;
	vec[1] = v2;
	vec[2] = v3;

	return count;
}

void SetVectorForKey( entity_t *ent, const char *key, vec3_t vec, bool precise )
{
	char	string[64];

	if( precise ) Q_snprintf( string, sizeof( string ), "%.2f %.2f %.2f", vec[0], vec[1], vec[2] );
	else Q_snprintf( string, sizeof( string ), "%i %i %i", (int)vec[0], (int)vec[1], (int)vec[2] );

	SetKeyValue( ent, key, string );
}

/*
================
EntityForModel

returns entity addy for given modelnum
================
*/
entity_t *EntityForModel( const int modnum )
{
	char	name[16];

	Q_snprintf( name, sizeof( name ), "*%i", modnum );

	// search the entities for one using modnum
	for( int i = 0; i < g_numentities; i++ )
	{
		const char *s = ValueForKey( &g_entities[i], "model" );
		if( !Q_strcmp( s, name )) return &g_entities[i];
	}

	return &g_entities[0];
}

// =====================================================================================
//  ModelForEntity
//      returns model addy for given entity
// =====================================================================================
dmodel_t *ModelForEntity( entity_t *ent )
{
	const char *s = ValueForKey( ent, "model" );

	if( *s != '*' ) return NULL;	// non-bmodel
	int modnum = atoi( s + 1 );

	if( modnum < 1 || modnum >= g_nummodels )
		return NULL;

	return &g_dmodels[modnum];
}

/*
==================
FindTargetEntity
==================
*/
entity_t *FindTargetEntity( const char *target )
{
	for( int i = 0; i < g_numentities; i++ )
	{
		char *n = ValueForKey( &g_entities[i], "targetname" );
		if( !Q_strcmp( n, target ))
			return &g_entities[i];
	}
	return NULL;
}

/*
===============================================================================

	ENTITY LINKING

===============================================================================
*/
/*
===============
ClearLink

ClearLink is used for new headnodes
===============
*/
void ClearLink( link_t *l )
{
	l->prev = l->next = l;
}

/*
===============
RemoveLink

remove link from chain
===============
*/
void RemoveLink( link_t *l )
{
	l->next->prev = l->prev;
	l->prev->next = l->next;
}

/*
===============
InsertLinkBefore

kept trigger and solid entities seperate
===============
*/
void InsertLinkBefore( link_t *l, link_t *before )
{
	l->next = before;
	l->prev = before->prev;
	l->prev->next = l;
	l->next->prev = l;
}

/*
===============
CreateAreaNode

builds a uniformly subdivided tree for the given world size
===============
*/
areanode_t *CreateAreaNode( aabb_tree_t *tree, int depth, int maxdepth, vec3_t mins, vec3_t maxs )
{
	vec3_t		mins1, maxs1;
	vec3_t		mins2, maxs2;
	areanode_t	*anode;
	vec3_t		size;
 
	anode = &tree->areanodes[tree->numareanodes];
	tree->numareanodes++;

	ClearLink( &anode->solid_edicts );
	
	if( depth == Q_min( maxdepth, AREA_MAX_DEPTH ))
	{
		anode->axis = -1;
		anode->children[0] = anode->children[1] = NULL;
		return anode;
	}
	
	VectorSubtract( maxs, mins, size );
	if( size[0] > size[1] )
		anode->axis = 0;
	else anode->axis = 1;
	
	anode->dist = 0.5f * ( maxs[anode->axis] + mins[anode->axis] );
	VectorCopy( mins, mins1 );	
	VectorCopy( mins, mins2 );	
	VectorCopy( maxs, maxs1 );	
	VectorCopy( maxs, maxs2 );	
	
	maxs1[anode->axis] = mins2[anode->axis] = anode->dist;
	anode->children[0] = CreateAreaNode( tree, depth+1, maxdepth, mins2, maxs2 );
	anode->children[1] = CreateAreaNode( tree, depth+1, maxdepth, mins1, maxs1 );

	return anode;
}
