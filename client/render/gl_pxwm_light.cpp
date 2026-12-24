/*
gl_pxwm_light.cpp - CPU lightmap sampling and ambient probes of PXWM worlds
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

BSP30 lights studio models from the lightmap below them and from the ambient
probes of the leaf they stand in. PXWM has neither nodes nor leafs: rays are
traced against a bounding volume hierarchy of the lit triangles and probes are
looked up by the box of the convex space they belong to.
*/

#include "hud.h"
#include "utils.h"
#include "gl_local.h"
#include "gl_pxwm.h"
#include "gl_pxwm_light.h"
#include "box_tree.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace
{
	struct LightTriangle
	{
		Vector	v0, e1, e2;
		int		mesh;
		uint32_t	index[3];
	};

	struct BvhNode
	{
		Vector	mins, maxs;
		uint32_t	first = 0;	// first triangle or left child
		uint32_t	count = 0;	// 0 = inner node, children are first and first + 1
	};

	struct LightBvh
	{
		std::vector<LightTriangle> tris;
		std::vector<BvhNode> nodes;
	};

	struct LightMesh
	{
		int		page = -1;
		int		deluxe = -1;
		uint16_t	styles[MAXLIGHTMAPS];
		bool		sky = false;
		std::vector<pxwm_light_vertex_t> vertices;
	};

	std::vector<pxwm_light_page_t> g_pages;
	std::vector<LightMesh> g_meshes;
	std::map<int, LightBvh> g_models;	// by submodel number, 0 is the world
	std::vector<pxwm::AmbientGroup> g_groups;
	CBoxTree g_groupTree;
	std::vector<pxwm::AmbientProbe> g_probes;

	void TriangleBounds( const LightTriangle &tri, Vector &mins, Vector &maxs )
	{
		AddPointToBounds( tri.v0, mins, maxs );
		AddPointToBounds( tri.v0 + tri.e1, mins, maxs );
		AddPointToBounds( tri.v0 + tri.e2, mins, maxs );
	}

	void BuildNode( LightBvh &bvh, uint32_t node, uint32_t first, uint32_t count )
	{
		Vector mins, maxs, cmins, cmaxs;
		ClearBounds( mins, maxs );
		ClearBounds( cmins, cmaxs );
		for( uint32_t i = first; i < first + count; ++i )
		{
			const LightTriangle &tri = bvh.tris[i];
			TriangleBounds( tri, mins, maxs );
			AddPointToBounds( tri.v0 + ( tri.e1 + tri.e2 ) * ( 1.0f / 3.0f ), cmins, cmaxs );
		}
		bvh.nodes[node].mins = mins;
		bvh.nodes[node].maxs = maxs;
		bvh.nodes[node].first = first;
		bvh.nodes[node].count = count;
		if( count <= 4 )
			return;

		const Vector size = cmaxs - cmins;
		int axis = 0;
		if( size[1] > size[axis] ) axis = 1;
		if( size[2] > size[axis] ) axis = 2;

		// the median split always halves the range, so the depth stays logarithmic
		const uint32_t half = count / 2;
		std::nth_element( bvh.tris.begin() + first, bvh.tris.begin() + first + half, bvh.tris.begin() + first + count,
			[axis]( const LightTriangle &a, const LightTriangle &b )
			{
				return a.v0[axis] * 3.0f + a.e1[axis] + a.e2[axis] < b.v0[axis] * 3.0f + b.e1[axis] + b.e2[axis];
			} );

		const uint32_t child = uint32_t( bvh.nodes.size( ));
		bvh.nodes.resize( child + 2 );
		bvh.nodes[node].first = child;
		bvh.nodes[node].count = 0;
		BuildNode( bvh, child, first, half );
		BuildNode( bvh, child + 1, first + half, count - half );
	}

	bool RayHitsBox( const BvhNode &node, const Vector &start, const Vector &delta, float limit )
	{
		float tmin = 0.0f, tmax = limit;
		for( int a = 0; a < 3; ++a )
		{
			const float lo = node.mins[a] - 0.1f, hi = node.maxs[a] + 0.1f;
			if( std::fabs( delta[a] ) < 1e-9f )
			{
				if( start[a] < lo || start[a] > hi )
					return false;
				continue;
			}
			float t0 = ( lo - start[a] ) / delta[a];
			float t1 = ( hi - start[a] ) / delta[a];
			if( t0 > t1 ) std::swap( t0, t1 );
			tmin = Q_max( tmin, t0 );
			tmax = Q_min( tmax, t1 );
			if( tmin > tmax )
				return false;
		}
		return true;
	}

	bool RayHitsTriangle( const LightTriangle &tri, const Vector &start, const Vector &delta, float limit, float &t, float &u, float &v )
	{
		const Vector p = CrossProduct( delta, tri.e2 );
		const float det = DotProduct( tri.e1, p );
		if( std::fabs( det ) < 1e-12f )
			return false;
		const float inv = 1.0f / det;
		const Vector s = start - tri.v0;
		u = DotProduct( s, p ) * inv;
		if( u < -1e-4f || u > 1.0001f )
			return false;
		const Vector q = CrossProduct( s, tri.e1 );
		v = DotProduct( delta, q ) * inv;
		if( v < -1e-4f || u + v > 1.0001f )
			return false;
		t = DotProduct( tri.e2, q ) * inv;
		return t >= 0.0f && t < limit;
	}

	const byte *Texel( const pxwm_light_page_t &page, float s, float t )
	{
		const int x = bound( 0, int( std::floor( s * page.width )), page.width - 1 );
		const int y = bound( 0, int( std::floor( t * page.height )), page.height - 1 );
		return &page.rgb[( size_t( y ) * page.width + x ) * 3];
	}

	// Average color of the luxels covered by the triangle's lightmap box.
	void AverageColor( const pxwm_light_page_t &page, const LightMesh &mesh, const LightTriangle &tri, int style, Vector &out )
	{
		float lo[2] = { 1.0f, 1.0f }, hi[2] = { 0.0f, 0.0f };
		for( uint32_t index : tri.index )
		{
			for( int j = 0; j < 2; ++j )
			{
				lo[j] = Q_min( lo[j], mesh.vertices[index].uv[style * 2 + j] );
				hi[j] = Q_max( hi[j], mesh.vertices[index].uv[style * 2 + j] );
			}
		}
		const int x0 = bound( 0, int( lo[0] * page.width ), page.width - 1 ), x1 = bound( x0, int( hi[0] * page.width ), page.width - 1 );
		const int y0 = bound( 0, int( lo[1] * page.height ), page.height - 1 ), y1 = bound( y0, int( hi[1] * page.height ), page.height - 1 );
		// 16 samples per axis are plenty for an average
		const int step_x = Q_max( 1, ( x1 - x0 + 1 ) / 16 ), step_y = Q_max( 1, ( y1 - y0 + 1 ) / 16 );
		int count = 0;
		out = g_vecZero;
		for( int y = y0; y <= y1; y += step_y )
		{
			for( int x = x0; x <= x1; x += step_x, ++count )
			{
				const byte *rgb = &page.rgb[( size_t( y ) * page.width + x ) * 3];
				for( int c = 0; c < 3; ++c )
					out[c] += R_LightToTexGamma( rgb[c] );
			}
		}
		out *= 1.0f / Q_max( count, 1 );
	}
}

void Pxwm_FreeLighting( void )
{
	g_pages.clear();
	g_meshes.clear();
	g_models.clear();
	g_groups.clear();
	g_groupTree.Clear();
	g_probes.clear();
}

int Pxwm_AddLightPage( const pxwm::LightmapPage &page )
{
	pxwm_light_page_t out;
	out.width = int( page.width );
	out.height = int( page.height );
	out.rgb = page.data;
	g_pages.push_back( std::move( out ));
	return int( g_pages.size( )) - 1;
}

const pxwm_light_page_t *Pxwm_GetLightPage( int page )
{
	return page >= 0 && size_t( page ) < g_pages.size() ? &g_pages[page] : nullptr;
}

void Pxwm_AddLightMesh( int submodel, int page, int deluxe, const uint16_t styles[MAXLIGHTMAPS], bool sky,
	std::vector<pxwm_light_vertex_t> vertices, const std::vector<uint32_t> &indices )
{
	LightMesh mesh;
	mesh.page = page;
	mesh.deluxe = deluxe;
	mesh.sky = sky;
	memcpy( mesh.styles, styles, sizeof( mesh.styles ));
	mesh.vertices = std::move( vertices );

	LightBvh &bvh = g_models[submodel];
	for( size_t i = 0; i + 2 < indices.size(); i += 3 )
	{
		if( Q_max( indices[i], Q_max( indices[i + 1], indices[i + 2] )) >= mesh.vertices.size( ))
			continue;
		LightTriangle tri;
		tri.mesh = int( g_meshes.size( ));
		for( int k = 0; k < 3; ++k )
			tri.index[k] = indices[i + k];
		tri.v0 = mesh.vertices[tri.index[0]].position;
		tri.e1 = mesh.vertices[tri.index[1]].position - tri.v0;
		tri.e2 = mesh.vertices[tri.index[2]].position - tri.v0;
		bvh.tris.push_back( tri );
	}
	g_meshes.push_back( std::move( mesh ));
}

void Pxwm_FinishLighting( const pxwm::World &world )
{
	g_groups = world.ambient_groups;
	std::vector<CBoxTree::box_t> boxes( g_groups.size( ));
	for( size_t i = 0; i < g_groups.size(); ++i )
	{
		memcpy( boxes[i].mins, g_groups[i].mins, sizeof( boxes[i].mins ));
		memcpy( boxes[i].maxs, g_groups[i].maxs, sizeof( boxes[i].maxs ));
		boxes[i].item = uint32_t( i );
	}
	g_groupTree.Build( std::move( boxes ));
	g_probes = world.ambient_probes;
	for( auto &kv : g_models )
	{
		LightBvh &bvh = kv.second;
		if( bvh.tris.empty( ))
			continue;
		bvh.nodes.reserve( bvh.tris.size( ));
		bvh.nodes.resize( 1 );
		BuildNode( bvh, 0, 0, uint32_t( bvh.tris.size( )));
	}
}

bool Pxwm_HasBakedLighting( void )
{
	return !g_pages.empty();
}

/*
=================
Pxwm_TraceLight

nearest lit surface of one submodel, start and end are in its local space
=================
*/
bool Pxwm_TraceLight( int submodel, const Vector &start, const Vector &end, bool average, pxwm_light_hit_t &hit )
{
	auto it = g_models.find( submodel );
	if( it == g_models.end() || it->second.nodes.empty( ))
		return false;

	const LightBvh &bvh = it->second;
	const Vector delta = end - start;
	float best = 1.0f, best_u = 0.0f, best_v = 0.0f;
	const LightTriangle *best_tri = nullptr;
	uint32_t stack[64];
	int depth = 0;

	stack[depth++] = 0;
	while( depth > 0 )
	{
		const BvhNode &node = bvh.nodes[stack[--depth]];
		if( !RayHitsBox( node, start, delta, best ))
			continue;
		if( !node.count )
		{
			stack[depth++] = node.first;
			stack[depth++] = node.first + 1;
			continue;
		}
		for( uint32_t i = node.first; i < node.first + node.count; ++i )
		{
			float t, u, v;
			if( RayHitsTriangle( bvh.tris[i], start, delta, best, t, u, v ))
			{
				best = t;
				best_u = u;
				best_v = v;
				best_tri = &bvh.tris[i];
			}
		}
	}
	if( !best_tri )
		return false;

	const LightMesh &mesh = g_meshes[best_tri->mesh];
	hit = pxwm_light_hit_t();
	hit.fraction = best;
	hit.sky = mesh.sky;
	memcpy( hit.styles, mesh.styles, sizeof( hit.styles ));
	if( mesh.sky || mesh.page < 0 )
		return true;

	const pxwm_light_vertex_t &a = mesh.vertices[best_tri->index[0]];
	const pxwm_light_vertex_t &b = mesh.vertices[best_tri->index[1]];
	const pxwm_light_vertex_t &c = mesh.vertices[best_tri->index[2]];

	hit.lit = true;
	hit.tangent = a.tangent;
	hit.binormal = a.binormal;
	hit.normal = a.normal;
	for( int map = 0; map < MAXLIGHTMAPS && mesh.styles[map] != LS_NONE; ++map )
	{
		float uv[2];
		for( int j = 0; j < 2; ++j )
		{
			const int n = map * 2 + j;
			uv[j] = a.uv[n] + ( b.uv[n] - a.uv[n] ) * best_u + ( c.uv[n] - a.uv[n] ) * best_v;
		}
		memcpy( hit.color[map], Texel( g_pages[mesh.page], uv[0], uv[1] ), 3 );
		if( mesh.deluxe >= 0 )
		{
			hit.has_deluxe = true;
			memcpy( hit.deluxe[map], Texel( g_pages[mesh.deluxe], uv[0], uv[1] ), 3 );
		}
		if( average )
			AverageColor( g_pages[mesh.page], mesh, *best_tri, map, hit.average[map] );
	}
	return true;
}

/*
=================
Pxwm_SampleAmbient

ambient cube at the given point, same weighting as for the BSP30 leaf probes
=================
*/
bool Pxwm_SampleAmbient( const Vector &point, Vector ambient[6] )
{
	const pxwm::AmbientGroup *best = nullptr;
	float best_volume = 0.0f, best_dist = 0.0f;

	const float origin[3] = { point[0], point[1], point[2] };
	g_groupTree.Nearest( origin, [&]( uint32_t item, float dist )
	{
		const pxwm::AmbientGroup &group = g_groups[item];
		float volume = 1.0f;
		for( int a = 0; a < 3; ++a )
			volume *= Q_max( 1.0f, group.maxs[a] - group.mins[a] );
		// boxes of neighbored leafs may overlap, the smaller one fits tighter
		if( !best || dist < best_dist || ( dist == best_dist && ( volume < best_volume || ( volume == best_volume && &group < best ))))
		{
			best = &group;
			best_dist = dist;
			best_volume = volume;
		}
		return best_dist;
	} );
	if( !best || !best->probe_count )
		return false;

	float total = 0.0f;
	for( int side = 0; side < 6; ++side )
		ambient[side] = g_vecZero;
	for( uint32_t i = best->first_probe; i < best->first_probe + best->probe_count; ++i )
	{
		const pxwm::AmbientProbe &probe = g_probes[i];
		const float factor = 1.0f / (( Vector( probe.origin[0], probe.origin[1], probe.origin[2] ) - point ).LengthSqr() + 1.0f );
		total += factor;
		for( int side = 0; side < 6; ++side )
			for( int c = 0; c < 3; ++c )
				ambient[side][c] += probe.color[side][c] * ( 1.0f / 255.0f ) * factor;
	}
	for( int side = 0; side < 6; ++side )
		ambient[side] *= 1.0f / total;
	return true;
}
