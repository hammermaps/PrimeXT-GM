/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
****/

#include "csg.h"
#include "crashhandler.h"
#include "compatibility_mode.h"
#include "app_info.h"
#include "build_info.h"
#include "pxwm_export.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <vector>

// default compiler settings
#define DEFAULT_ONLYENTS		false
#define DEFAULT_NULLIFYTRIGGER	true
#define DEFAULT_WADTEXTURES		true
#define DEFAULT_NOCLIP			false
#define DEFAULT_COMPAT_MODE		CompatibilityMode::PrimeXT
//#define ENABLE_TESTMAP

// actual compiler settings
bool		g_onlyents = DEFAULT_ONLYENTS;
bool		g_wadtextures = DEFAULT_WADTEXTURES;
bool		g_nullifytrigger = DEFAULT_NULLIFYTRIGGER;
bool		g_noclip = DEFAULT_NOCLIP;
vec_t		g_csgepsilon = CSGCHOP_EPSILON;
size_t		g_compatibility_mode = DEFAULT_COMPAT_MODE;

static FILE	*out_surfaces[MAX_MAP_HULLS];
static FILE	*out_detbrush[MAX_MAP_HULLS];
vec3_t		world_mins, world_maxs, world_size;
struct pxwm_csg_face_t
{
	int planenum = 0;
	int texinfo = 0;
	int model = 0; // 0 = worldspawn, >0 = brush entity submodel *N
	std::vector<std::array<double, 3>> points;
};
static std::vector<pxwm_csg_face_t> g_pxwm_faces;
static bool g_format_pxwm = false;	// set after the map was loaded
static bool g_collect_pxwm_faces = false;
static int g_pxwm_collect_model = 0;
static FILE	*test_mapfile = NULL;

//======================================================================
/*
===========
EmitFace
===========
*/
void EmitFace( int hull, const bface_t *f, int detaillevel )
{
	// don't write out the discardable faces
	if( FBitSet( f->flags, FSIDE_SKIP ))
		return;

	ThreadLock();

	fprintf( out_surfaces[hull], "%i %i %i %i %i\n", detaillevel, f->planenum, f->texinfo, f->contents[0], f->w->numpoints );

	for( int i = 0; i < f->w->numpoints; i++ )
	{
		fprintf( out_surfaces[hull], "%5.8f %5.8f %5.8f\n", f->w->p[i][0], f->w->p[i][1], f->w->p[i][2] );
	}

	// put in an extra line break
	fprintf( out_surfaces[hull], "\n" );

	if( hull == 0 && g_collect_pxwm_faces && f->w && f->w->numpoints >= 3 )
	{
		pxwm_csg_face_t face;
		face.planenum = f->planenum;
		face.texinfo = f->texinfo;
		face.model = g_pxwm_collect_model;
		face.points.reserve( f->w->numpoints );
		for( int i = 0; i < f->w->numpoints; i++ )
			face.points.push_back({ double(f->w->p[i][0]), double(f->w->p[i][1]), double(f->w->p[i][2]) });
		g_pxwm_faces.push_back( std::move( face ));
	}

	ThreadUnlock ();
}

/*
===========
EmitDetailBrush
===========
*/
void EmitDetailBrush( int hull, const bface_t *faces )
{
	ThreadLock();

	fprintf( out_detbrush[hull], "0\n" );

	for( const bface_t *f = faces; f != NULL; f = f->next )
	{
		fprintf( out_detbrush[hull], "%i %u\n", f->planenum, f->w->numpoints );

		for( int i = 0; i < f->w->numpoints; i++ )
		{
			fprintf( out_detbrush[hull], "%5.8f %5.8f %5.8f\n", f->w->p[i][0], f->w->p[i][1], f->w->p[i][2] );
		}
	}

	// write end marker
	fprintf( out_detbrush[hull], "-1 -1\n" );

	ThreadUnlock();
}

/*
============
EmitPlanes
============
*/
void EmitPlanes( void )
{
	dplane_t	*dp;
	plane_t	*mp;

	g_numplanes = g_nummapplanes;
	mp = g_mapplanes;
	dp = g_dplanes;

	for( int i = 0; i < g_nummapplanes; i++, mp++, dp++ )
	{
		VectorCopy( mp->normal, dp->normal );
		dp->dist = mp->dist;
		dp->type = mp->type;
	}
}

/*
==================
WriteMapKeyValues

test.map key-values
==================
*/
void WriteMapKeyValues( mapent_t *ent )
{
	char	key[1024], value[1024];
	epair_t	*ep;

	if( !test_mapfile ) return;

	for( ep = ent->epairs; ep; ep = ep->next )
	{
		Q_strncpy( key, ep->key, sizeof( key ));
		StripTrailing( key );
		Q_strncpy( value, ep->value, sizeof( value ));
		StripTrailing( value );
		fprintf( test_mapfile, "\"%s\" \"%s\"\n", key, value );
	}
}

void WriteMapFace( bface_t *f )
{
	dtexinfo_t	*tx = NULL;
	char		texname[64];
	texvecs_t	valve;

	if( !test_mapfile ) return;

	fprintf( test_mapfile, "  " );

	// write three plane points
	fprintf( test_mapfile, "( %g %g %g ) ", f->w->p[0][0], f->w->p[0][1], f->w->p[0][2] );
	fprintf( test_mapfile, "( %g %g %g ) ", f->w->p[1][0], f->w->p[1][1], f->w->p[1][2] );
	fprintf( test_mapfile, "( %g %g %g ) ", f->w->p[2][0], f->w->p[2][1], f->w->p[2][2] );

	if( f->texinfo != -1 )
	{
		vec_t	length;
		vec3_t	axis;

		tx = &g_texinfo[f->texinfo];

		for( int i = 0; i < 2; i++ )
		{
			for( int j = 0; j < 3; j++ )
				axis[j] = tx->vecs[i][j];
			length = VectorNormalize( axis );

			// avoid division by 0
			if( length != 0.0 )
				valve.scale[i] = 1.0 / length;
			else valve.scale[i] = 0.0;

			valve.shift[i] = tx->vecs[i][3];
			if( !i ) VectorCopy( axis, valve.UAxis );
			else VectorCopy( axis, valve.VAxis );
		}

		Q_strncpy(texname, TEX_GetMiptexNameByHash(tx->miptex), sizeof(texname));
	}
	else
	{
		TextureAxisFromNormal( f->plane->normal, valve.UAxis, valve.VAxis, false );
		valve.shift[0] = valve.shift[1] = 0.0f;
		valve.scale[0] = valve.scale[1] = 1.0f;

		if( FBitSet( f->flags, FSIDE_SKIP ))
			Q_strcpy( texname, "SKIP" );
		else if( FBitSet( f->flags, FSIDE_SOLIDHINT ))
			Q_strcpy( texname, "SOLIDHINT" );
		else if( FBitSet( f->flags, FSIDE_HINT ))
			Q_strcpy( texname, "HINT" );
		else Q_strcpy( texname, "NULL" ); // fallback
	}

	fprintf( test_mapfile, "%s [ ", texname );
	fprintf( test_mapfile, "%g ", valve.UAxis[0] );
	fprintf( test_mapfile, "%g ", valve.UAxis[1] );
	fprintf( test_mapfile, "%g ", valve.UAxis[2] );
	fprintf( test_mapfile, "%g ", valve.shift[0] );
	fprintf( test_mapfile, "] [ " );
	fprintf( test_mapfile, "%g ", valve.VAxis[0] );
	fprintf( test_mapfile, "%g ", valve.VAxis[1] );
	fprintf( test_mapfile, "%g ", valve.VAxis[2] );
	fprintf( test_mapfile, "%g ", valve.shift[1] );
	fprintf( test_mapfile, "] 0 " ); // rotate (unused)
	fprintf( test_mapfile, "%g ", valve.scale[0] );
	fprintf( test_mapfile, "%g ", valve.scale[1] );
	fprintf( test_mapfile, "\n" );
}

/*
==================
WriteMapBrushes

test.map brushes
==================
*/
void WriteMapBrushes( brush_t *b, bface_t *outside )
{
//	outside = b->hull[0].faces;

	if( !outside || !test_mapfile )
		return; // no faces?

	ThreadLock();

	fprintf( test_mapfile, " {\n" );

	for( bface_t *f = outside; f != NULL; f = f->next )
	{
		if( WindingArea( f->w ) <= 0.0 )
			continue;

		// write face
		WriteMapFace( f );
	}

	fprintf( test_mapfile, " }\n" );

	ThreadUnlock();
}

//======================================================================
/*
============
ProcessModels
============
*/
void ProcessModels( const char *source )
{
	char	name[1024];
	int	i;

	// open surface and detail files
	for( i = 0; i < MAX_MAP_HULLS; i++ )
	{
		Q_snprintf( name, sizeof( name ), "%s.p%i", source, i );
		out_surfaces[i] = fopen( name, "w" );
		if( !out_surfaces[i] ) COM_FatalError( "couldn't open %s\n", name );

		Q_snprintf( name, sizeof( name ), "%s.b%i", source, i );
		out_detbrush[i] = fopen( name, "w" );
		if( !out_detbrush[i] ) COM_FatalError( "couldn't open %s\n", name );
	}

	// DEBUG: write test map
	Q_snprintf( name, sizeof( name ), "%s_csg.map", source );
#ifdef ENABLE_TESTMAP
	test_mapfile = fopen( name, "w" );
#endif

	for( i = 0; i < g_mapentities.Count(); i++ )
	{
		mapent_t *ent = &g_mapentities[i];

		if( !ent->epairs ) continue; // ent got removed

		if( test_mapfile )
		{
			fprintf( test_mapfile, "{\n" );
			WriteMapKeyValues( ent );
		}

		g_collect_pxwm_faces = g_format_pxwm && ent->numbrushes > 0;
		g_pxwm_collect_model = 0;
		if( g_format_pxwm && ent->numbrushes > 0 )
		{
			const char *model = ValueForKey( (entity_t *)ent, "model" );
			if( model && model[0] == '*' )
				g_pxwm_collect_model = atoi( model + 1 );
		}

		if( ent->numbrushes )
		{
			ChopEntityBrushes( ent );

			// write end of model marker
			for( int j = 0; j < MAX_MAP_HULLS; j++ )
			{
				if( j != 0 && VectorIsNull( g_hull_size[j][0] ) && VectorIsNull( g_hull_size[j][1] ))
					continue;

				fprintf( out_surfaces[j], "-1 -1 -1 -1 -1\n" );
				fprintf( out_detbrush[j], "-1\n" );
			}
		}

		if( test_mapfile )
			fprintf( test_mapfile, "}\n" );

		g_collect_pxwm_faces = false;
	}

	// close surface and detail files
	for( i = 0; i < MAX_MAP_HULLS; i++ )
	{
		fclose( out_surfaces[i] );
		fclose( out_detbrush[i] );
	}

	if( test_mapfile )
		fclose( test_mapfile );
	EmitPlanes(); // VHLT compatible (P2 compilers will be ignore it)

	Msg( "\n" );
}

/*
============
WriteHullSizes
============
*/
void WriteHullSizes( const char *source )
{
	float	x1, y1, z1;
	float	x2, y2, z2;
	char	path[1024];
	FILE	*f;

	Q_snprintf( path, sizeof( path ), "%s.hsz", source );
	f = fopen( path, "w" );
	if( !f ) COM_FatalError( "couldn't open %s\n", path );

	// g-cont. may be better store these sizes as keyvalues in worldspawn so engine can read them too
	for( int i = 0; i < MAX_MAP_HULLS; i++ )
	{
		x1 = g_hull_size[i][0][0];
		y1 = g_hull_size[i][0][1];
		z1 = g_hull_size[i][0][2];
		x2 = g_hull_size[i][1][0];
		y2 = g_hull_size[i][1][1];
		z2 = g_hull_size[i][1][2];
		fprintf( f, "%g %g %g %g %g %g\n", x1, y1, z1, x2, y2, z2 );
	}

	fclose( f );
}

/*
============
WriteMapPlanes
============
*/
void WriteMapPlanes( const char *source )
{
	char	path[1024];
	size_t	len;
	FILE	*f;

	Q_snprintf( path, sizeof( path ), "%s.pln", source );
	f = fopen( path, "wb" );
	if( !f ) COM_FatalError( "couldn't open %s\n", path );

	len = g_nummapplanes * sizeof( plane_t );

	if( fwrite( g_mapplanes, 1, len, f ) != len )
		COM_FatalError( "failed to store mapplanes\n" );

	fclose( f );
}

//======================================================================
/*
============
SetModelNumbers
============
*/
void SetModelNumbers( void )
{
	char	value[10];

	for( int mod = 1, i = 1; i < g_mapentities.Count(); i++ )
	{
		if( g_mapentities[i].numbrushes <= 0 )
			continue;

		Q_snprintf( value, sizeof( value ), "*%i", mod++ );
		SetKeyValue( (entity_t *)&g_mapentities[i], "model", value );
	}
}

// number of a switchable style, skips the mark for an unused slot
static int SwitchedLightStyle( int index )
{
	const int	style = 32 + index;
	return ( style >= LS_NONE ) ? style + 1 : style;
}

/*
============
SetLightStyles
============
*/
void SetLightStyles( void )
{
	char	value[10];
	static char	lighttargets[MAX_SWITCHED_LIGHTS][64];
	bool	newtexlight = false;
	int		i, j, stylenum = 0;
	const int	maxstyles = g_format_pxwm ? MAX_SWITCHED_LIGHTS : MAX_SWITCHED_LIGHTS_BSP30;
	const char	*hint = g_format_pxwm ? "" : " Build the map with pxcsg -format pxwm";

	memset( lighttargets, 0, sizeof( lighttargets ));

	// any light that is controlled (has a targetname)
	// must have a unique style number generated for it
	for( i = 1; i < g_mapentities.Count(); i++ )
	{
		mapent_t	*e = &g_mapentities[i];
		const char	*classname = ValueForKey( (entity_t *)e, "classname" );
		const char	*t = NULL;

		if( Q_strcmp( classname, "light" ) != 0 &&
			Q_strcmp( classname, "light_spot" ) != 0 &&
			Q_strcmp( classname, "light_environment" ) != 0)
		{
			// if it's not a normal light entity, allocate it a new style if necessary.
			// xash func_light (a simple prefab for switchable texlight)
			if( !Q_strcmp( classname, "func_light" ))
			{
				// func_light always has style -1
				t = "-1";
			}
			else
			{
				// if it's not a normal light entity, allocate it a new style if necessary.
				t = ValueForKey( (entity_t *)e, "style" );
			}

			int style = atoi( t );

			// ignore std styles (may be some settings in quake)
			if( style >= 0 && style <= 20 )
				continue;

			if(( style == -1 || style == -2 ) && stylenum == maxstyles )
				COM_FatalError( "more than %i switchable lights.%s\n", maxstyles, hint );

			switch( style )
			{
			case -1:	// normal switchable texlight
				Q_snprintf( value, sizeof( value ), "%i", SwitchedLightStyle( stylenum ));
				SetKeyValue( (entity_t *)e, "style", value );
				stylenum++;
				continue;
			case -2:	// backwards switchable texlight
				Q_snprintf( value, sizeof( value ), "%i", -SwitchedLightStyle( stylenum ));
				SetKeyValue( (entity_t *)e, "style", value );
				stylenum++;
				continue;
			case -3:	// (HACK) a piggyback texlight: switched on and off by triggering a real light that has the same name
				SetKeyValue( (entity_t *)e, "style", "0" ); // just in case the level designer didn't give it a name
				newtexlight = true;
				// don't 'continue', fall out
			}
		}

		t = ValueForKey( (entity_t *)e, "targetname" );

		if( CheckKey( (entity_t *)e, "zhlt_usestyle" ))
		{
			t = ValueForKey( (entity_t *)e, "zhlt_usestyle" );

			if( !Q_stricmp( t, "NULL" ))
				t = "";
		}

		// if no custom style specified
		if( !t[0] )
		{
#ifdef HLCSG_SKYFIXEDSTYLE
			if( BoolForKey( (entity_t *)e, "_sky" ) || !Q_strcmp( classname, "light_environment" ))
			{
				Q_snprintf( value, sizeof( value ), "%i", LS_SKY );
				SetKeyValue( (entity_t *)e, "style", value );
			}
#endif
			continue;
		}

		// find this targetname
		for( j = 0; j < stylenum; j++ )
		{
			if( !Q_strcmp( lighttargets[j], t ))
				break;
		}

		if( j == stylenum )
		{
			if( stylenum == maxstyles )
				COM_FatalError( "more than %i switchable lights.%s\n", maxstyles, hint );
			Q_strncpy( lighttargets[j], t, sizeof( lighttargets[0] ));
			stylenum++;
		}

		Q_snprintf( value, sizeof( value ), "%i", SwitchedLightStyle( j ));
		SetKeyValue( (entity_t *)e, "style", value );
	}
}

/*
============
LoadWadValue

don't change "wad" string in 'onlyents' mode
============
*/
void LoadWadValue( void )
{
	mapent_t	mapent[2];
	char	*wadvalue;
	epair_t	*e;

	ParseFromMemory( g_dentdata, g_entdatasize );
	memset( mapent, 0, sizeof( entity_t ));

	if( !GetToken( true ))
	{
		wadvalue = copystring( "" );
	}
	else
	{
		if( Q_strcmp( token, "{" ))
		{
			COM_FatalError( "ParseEntity: { not found\n" );
		}

		while( 1 )
		{
			if( !GetToken( true ))
				COM_FatalError( "ParseEntity: EOF without closing brace\n" );

			if( !Q_strcmp( token, "}" ))
				break;

			e = ParseEpair ();
			e->next = mapent->epairs;
			mapent->epairs = e;
		}

		wadvalue = copystring( ValueForKey( (entity_t *)mapent, "wad" ));
		FreeMapEntity( mapent ); // throw memory
	}

	if( *wadvalue ) MsgDev( D_REPORT, "Wad files required to run the map: \"%s\"\n", wadvalue );
	else MsgDev( D_REPORT, "Wad files required to run the map: (None)\n" );
	SetKeyValue( (entity_t *)&g_mapentities[0], "wad", wadvalue );
	freestring( wadvalue );
}

/*
============
BoundWorld

tell designer about world bounds
============
*/
void BoundWorld( void )
{
	const char	*axis[3] = { "X", "Y", "Z" };
	int	i, j, negative_world_bounds = 0;
	ClearBounds( world_mins, world_maxs );

	for( i = 0; i < g_nummapbrushes; i++ )
	{
		brushhull_t *h = &g_mapbrushes[i].hull[0];

		if( !h->faces ) continue;

		for( j = 0; j < 3; j++ )
		{
			if( h->mins[j] > WORLD_MAXS || h->maxs[j] < WORLD_MINS )
				break;
		}

		if( j != 3 ) continue; // no valid points

		AddPointToBounds( h->mins, world_mins, world_maxs );
		AddPointToBounds( h->maxs, world_mins, world_maxs );
	}

	VectorSubtract( world_maxs, world_mins, world_size );

	for( i = 0; i < 3; i++ )
	{
		if( world_size[i] > WORLD_SIZE )
			MsgDev( D_ERROR, "world is not fit in allowed bounds by %s-axis (%g > %g)\n", axis[i], world_size[i], WORLD_SIZE );
		if( world_size[i] < 0 ) negative_world_bounds++;
	}

	MsgDev( D_INFO, "\n^3World Size:^7 (%.f %.f %.f)\n\n", world_size[0], world_size[1], world_size[2] );
	if( negative_world_bounds ) COM_FatalError( "Negative world bounds\n" );
}

//======================================================================
/*
============
WriteBSP
============
*/
void WriteBSP( const char *source )
{
	char	path[1024];

	Q_snprintf( path, sizeof( path ), "%s.%s", source, g_format_pxwm ? "pxb" : "bsp" );
	g_bsp32 = g_format_pxwm;

	SetModelNumbers ();
	SetLightStyles ();

	if( g_onlyents )
	{
		// restore origins that was created by auto-origin system
		RestoreModelOrigins ();
		LoadWadValue ();
	}
	else WriteMiptex ();

	UnparseMapEntities ();

	// a finished map gets its new entities, WriteBSPFile releases the lighting
	if( g_onlyents && g_format_pxwm )
	{
		std::string	error;

		if( !WritePXWMFile( source, error ))
			COM_FatalError( "PXWM output failed: %s\n", error.c_str());
	}

	WriteBSPFile( path );
}

/*
============
WritePXWMDirect

Build a provisional PXWM world directly from the CSG worldspawn faces, pxbsp
replaces it. Runs after WriteBSP, which has prepared the entities and textures.
============
*/
static bool WritePXWMDirect( const char *source )
{
	g_numvertexes = 0;
	g_numedges = 0;
	g_numsurfedges = 0;
	g_numfaces = 0;
	g_nummodels = 0;
	memset( g_dmodels, 0, sizeof( g_dmodels ));

	// Initialize brush-submodel bounds for every entity with a model,
	// including invisible brush entities such as triggers whose faces are
	// nodraw and therefore never reach g_pxwm_faces. Their collision/trigger
	// boxes still need valid pxwm_mins/maxs on the entity.
	for( int entnum = 1; entnum < g_mapentities.Count(); ++entnum )
	{
		mapent_t *ent = &g_mapentities[entnum];
		if( !ent->numbrushes )
			continue;
		const char *model = ValueForKey( (entity_t *)ent, "model" );
		if( !model || model[0] != '*' )
			continue;
		const int modelnum = atoi( model + 1 );
		if( modelnum <= 0 || modelnum >= MAX_MAP_MODELS )
			continue;
		if( ent->absmin[0] > ent->absmax[0] || ent->absmin[1] > ent->absmax[1] || ent->absmin[2] > ent->absmax[2] )
			continue;
		for( int a = 0; a < 3; ++a )
		{
			g_dmodels[modelnum].mins[a] = ent->absmin[a];
			g_dmodels[modelnum].maxs[a] = ent->absmax[a];
		}
		if( modelnum + 1 > g_nummodels )
			g_nummodels = modelnum + 1;
	}

	// Emit faces grouped by brush submodel so pxwm_export can map face ranges
	// to entity owner ids via g_dmodels exactly like the BSP30 path. World
	// faces stay in model 0.
	std::vector<pxwm_csg_face_t> sorted_faces = g_pxwm_faces;
	std::stable_sort( sorted_faces.begin(), sorted_faces.end(),
		[]( const pxwm_csg_face_t &a, const pxwm_csg_face_t &b ) { return a.model < b.model; });

	int active_model = -1;
	for( const pxwm_csg_face_t &face : sorted_faces )
	{
		const int n = int(face.points.size());
		if( n < 3 ) continue;
		if( face.planenum < 0 || face.planenum >= g_numplanes )
		{
			Msg( "PXWM: face plane index out of range\n" );
			return false;
		}
		if( face.texinfo < 0 )
			continue; // discardable/nodraw face without a material
		if( face.texinfo >= g_numtexinfo )
		{
			Msg( "PXWM: face texinfo index out of range\n" );
			return false;
		}
		if( g_numfaces >= MAX_MAP_FACES || g_numvertexes + n > MAX_MAP_VERTS
			|| g_numedges + n > MAX_MAP_EDGES || g_numsurfedges + n > MAX_MAP_SURFEDGES )
		{
			Msg( "PXWM: CSG world exceeds the face/vertex/edge arrays of the compiler\n" );
			return false;
		}
		const int model = ( face.model >= 0 && face.model < MAX_MAP_MODELS ) ? face.model : 0;
		if( model != active_model )
		{
			active_model = model;
			g_dmodels[model].firstface = g_numfaces;
			g_dmodels[model].numfaces = 0;
			for( int a = 0; a < 3; ++a )
			{
				g_dmodels[model].mins[a] = face.points[0][a];
				g_dmodels[model].maxs[a] = face.points[0][a];
			}
			if( model + 1 > g_nummodels )
				g_nummodels = model + 1;
		}
		for( int k = 0; k < n; ++k )
		{
			for( int a = 0; a < 3; ++a )
			{
				if( face.points[k][a] < g_dmodels[model].mins[a] )
					g_dmodels[model].mins[a] = face.points[k][a];
				if( face.points[k][a] > g_dmodels[model].maxs[a] )
					g_dmodels[model].maxs[a] = face.points[k][a];
			}
		}
		g_dmodels[model].numfaces++;

		dface32_t &df = g_dfaces[g_numfaces];
		memset( &df, 0, sizeof( df ));
		df.planenum = face.planenum;
		df.side = 0;
		df.texinfo = face.texinfo;
		df.firstedge = g_numsurfedges;
		df.numedges = n;
		df.lightofs = -1;

		const int first_vertex = g_numvertexes;
		for( int k = 0; k < n; k++ )
		{
			dvertex_t &v = g_dvertexes[g_numvertexes++];
			v.point[0] = float(face.points[k][0]);
			v.point[1] = float(face.points[k][1]);
			v.point[2] = float(face.points[k][2]);
		}
		for( int k = 0; k < n; k++ )
		{
			const int e = g_numedges++;
			g_dedges[e].v[0] = first_vertex + k;
			g_dedges[e].v[1] = first_vertex + ((k + 1) % n);
			g_dsurfedges[g_numsurfedges++] = e;
		}
		g_numfaces++;
	}

	std::string error;
	if( !WritePXWMFile( source, error ))
	{
		Msg( "PXWM output failed: %s\n", error.c_str());
		return false;
	}

	return true;
}

//=========================================
/*
============
SetTargetFormat

the command line overrides the "_format" key of the worldspawn
============
*/
static void SetTargetFormat( void )
{
	const char	*key = ValueForKey( (entity_t *)&g_mapentities[0], "_format" );

	if( g_mapformat == MAPFORMAT_AUTO && key[0] && !ParseMapFormat( key ))
		COM_FatalError( "worldspawn has an unknown \"_format\" \"%s\", use bsp30 or pxwm\n", key );

	g_format_pxwm = ( g_mapformat == MAPFORMAT_PXWM );
	Msg( "target format: %s\n", g_format_pxwm ? "pxwm" : "bsp30" );
}

/*
============
PrintCsgSettings

show compiler settings like ZHLT
============
*/
static void PrintCsgSettings( void )
{
	Msg( "Current %s settings\n", APP_ABBREVIATION );
	Msg( "Name                 |  Setting  |  Default\n" );
	Msg( "---------------------|-----------|-------------------------\n" );
	Msg( "developer             [ %7d ] [ %7d ]\n", GetDeveloperLevel(), DEFAULT_DEVELOPER );
	Msg( "wadtextures           [ %7s ] [ %7s ]\n", g_wadtextures ? "on" : "off", DEFAULT_WADTEXTURES ? "on" : "off" );
	Msg( "nullify trigger       [ %7s ] [ %7s ]\n", g_nullifytrigger ? "on" : "off", DEFAULT_NULLIFYTRIGGER ? "on" : "off" );
	Msg( "noclip                [ %7s ] [ %7s ]\n", g_noclip ? "on" : "off", DEFAULT_NOCLIP ? "on" : "off" );
	Msg( "onlyents              [ %7s ] [ %7s ]\n", g_onlyents ? "on" : "off", DEFAULT_ONLYENTS ? "on" : "off" );
	Msg( "CSG chop epsilon      [ %.6f] [ %.6f]\n", g_csgepsilon, CSGCHOP_EPSILON );
	Msg( "compatibility mode    [ %7s ] [ %7s ]\n", 
		CompatibilityMode::GetString(g_compatibility_mode), CompatibilityMode::GetString(DEFAULT_COMPAT_MODE));
	Msg( "\n" );
}

/*
============
PrintCsgUsage

show compiler usage like ZHLT
============
*/
static void PrintCsgUsage( void )
{
	Msg( "\n-= %s Options =-\n\n", APP_ABBREVIATION );
	Msg( "    -dev #           : compile with developer message (1 - 4). default is %d\n", DEFAULT_DEVELOPER );
	Msg( "    -threads #       : manually specify the number of threads to run\n" );
	Msg( "    -noclip          : don't create clipping hulls\n" );
	Msg( "    -onlyents        : do an entity update from .map to .bsp\n" );
 	Msg( "    -nowadtextures   : include all used textures into bsp\n" );
	Msg( "    -wadinclude file : place textures used from wad specified into bsp\n" );
	Msg( "    -nonullifytrigger: remove 'aaatrigger' visible faces\n" );
	Msg( "    -compat <type>   : enable compatibility mode (goldsrc/xashxt)\n" );
	Msg( "    -epsilon         : CSG chop precision epsilon\n" );
	Msg( "    -format <fmt>    : target format: bsp30 (default) or pxwm, overrides the worldspawn key _format\n" );
	Msg( "    -lz4 / -nolz4    : pack the .bsp with LZ4 or not. default is the state of the loaded .bsp\n" );
	Msg( "    mapfile          : the mapfile to compile\n\n" );
}

/*
============
CheckDeprecatedParameter

checks should be parameter ignored or not
============
*/
static bool CheckDeprecatedParameter(const char *name)
{
	if (!Q_strcmp(name, "-wadautodetect"))
		return true;
	else
		return false;
}

/*
============
main
============
*/
int main( int argc, char **argv )
{
	char	source[1024];
	char	mapname[1024];
	double	start, end;
	char	str[64];
	int		i;

	atexit( Sys_CloseLog );
	CrashHandler::Setup();
	source[0] = '\0';

	for( i = 1; i < argc; i++ )
	{
		if (CheckDeprecatedParameter(argv[i]))
		{
			// legacy issues, does nothing
		}
		else if (!Q_strcmp(argv[i], "-compat"))
		{
			i++;
			if (!Q_strcmp(argv[i], "goldsrc")) {
				g_compatibility_mode = CompatibilityMode::GoldSrc;
			}
			else 
			{
				MsgDev(D_ERROR, "\nUnknown compatibility mode parameter \"%s\"\n", argv[i]);
				break;
			}
		}
		else if( !Q_strcmp( argv[i], "-dev" ))
		{
			SetDeveloperLevel( atoi( argv[i+1] ));
			i++;
		}
		else if( !Q_strcmp( argv[i], "-threads" ))
		{
			g_numthreads = atoi( argv[i+1] );
			i++;
		}
		else if( !Q_strcmp( argv[i], "-noclip" ))
		{
			g_noclip = true;
		}
		else if( !Q_strcmp( argv[i], "-onlyents" ))
		{
			g_onlyents = true;
		}
		else if( !Q_strcmp( argv[i], "-nowadtextures" ))
		{
			g_wadtextures = false;
		}
		else if( !Q_strcmp( argv[i], "-wadinclude" ))
		{
			COM_FileBase( argv[i + 1], g_pszWadInclude[g_nWadInclude] );
			g_nWadInclude++;
			i++;
		}
		else if( !Q_strcmp(argv[i], "-nonullifytrigger" ))
		{
			g_nullifytrigger = false;
		}
		else if( !Q_strcmp( argv[i], "-epsilon" ))
		{
			g_csgepsilon = atof( argv[i+1] );
			i++;
		}
		else if( CheckFormatOption( argc, argv, i ))
		{
		}
		else if( CheckCompressOption( argv[i] ))
		{
		}
		else if( argv[i][0] == '-' )
		{
			MsgDev( D_ERROR, "\nUnknown option \"%s\"\n", argv[i] );
			break;
		}
		else if( !source[0] )
		{
			SetMapSource( argv[i], source, sizeof( source ));
		}
		else
		{
			MsgDev( D_ERROR, "\nUnknown option \"%s\"\n", argv[i] );
			break;
		}
	}

	if (i != argc || !source[0])
	{
		if (!source[0]) {
			Msg("no mapfile specified\n");
		}

		PrintCsgUsage();
		exit(1);
	}

	start = I_FloatTime ();

	Sys_InitLog( va( "%s.log", source ));

	Q_snprintf( mapname, sizeof( mapname ), "%s.map", source );

	// trying to extract wadpath from the mapname
	if( Q_stristr( mapname, "maps" ))
	{
		char	temp[1024];

		COM_ExtractFilePath( mapname, temp );
		COM_ExtractFilePath( temp, g_wadpath );
	}

	Msg( "\n%s %s (%s, commit %s, arch %s, platform %s)\n\n", TOOLNAME, VERSIONSTRING, 
		BuildInfo::GetDate(), 
		BuildInfo::GetCommitHash(), 
		BuildInfo::GetArchitecture(), 
		BuildInfo::GetPlatform()
	);

	PrintCsgSettings();

	ThreadSetDefault ();

	// starting base filesystem
	FS_Init( source );

	if( g_onlyents )
	{
		char	bspname[1024];

		// if onlyents, just grab the entites and resave
		g_format_pxwm = IsPXWMSource( source );
		if( g_format_pxwm && !HasPXWMBakeFile( source ))
			COM_FatalError( "%s.pxb is missing or unfinished, run pxbsp first\n", source );
		Q_snprintf( bspname, sizeof( bspname ), "%s.%s", source, g_format_pxwm ? "pxb" : "bsp" );
		LoadBSPFile( bspname );

		// get the new entity data from the map file
		LoadMapFile( mapname );
	}
	else
	{
		// start from scratch
		LoadMapFile( mapname );
		SetTargetFormat();

		// create brushes from map planes
		RunThreadsOnIndividual( g_nummapbrushes, true, CreateBrush );
		MsgDev( D_REPORT, "%5i map planes\n", g_nummapplanes );

		ProcessAutoOrigins();

		DumpBrushPlanes();

		BoundWorld ();

		if( g_format_pxwm )
		{
			// PXWM face collection needs the *N model assignments before
			// ProcessModels emits entity faces; the BSP30 path performs this
			// inside WriteBSP after the surface files have been produced.
			SetModelNumbers();
		}

		ProcessModels ( source );

		WriteHullSizes( source );

		WriteMapPlanes( source );

		MsgDev( D_INFO, "%5i used faces\n", c_outfaces );
	}

	// write it all back out again.
	WriteBSP( source );

	if( g_format_pxwm && !g_onlyents && !WritePXWMDirect( source ))
	{
		CrashHandler::Restore();
		return 1;
	}

	// release dynamically allocated data
	TEX_FreeTextures();
	FreeHullFaces();
	FreeMapEntities();
	FS_Shutdown();
	CrashHandler::Restore();

	// now check for leaks
	SetDeveloperLevel( D_REPORT );
	Mem_Check();

	end = I_FloatTime ();
	Q_timestring((int)( end - start ), str );
	Msg( "%s elapsed\n", str );

	return 0;
}