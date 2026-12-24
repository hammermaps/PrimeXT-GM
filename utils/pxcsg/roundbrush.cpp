/*
roundbrush.cpp - turns box brushes into round solids
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

The mapper draws a box and sets "_round" on its entity, the box becomes a
column, pipe, arch, gateway, ball or dome of the same size. All parts are real
convex brushes, so CSG, clipping hulls and lighting need no special cases.
*/

#include "csg.h"
#include <algorithm>
#include <vector>

#define ROUND_TOLERANCE		0.5	// automatic segments: greatest distance to the exact curve
#define ROUND_MIN_SEGMENTS		8
#define ROUND_MAX_SEGMENTS		64
#define ROUND_MAX_BALL_SEGMENTS	24	// a ball is one brush with segments^2 / 2 sides
#define ROUND_DEFAULT_WALL		16.0
#define ROUND_MIN_SIZE		1.0

namespace
{
	enum RoundShape
	{
		SHAPE_NONE = 0,
		SHAPE_CYLINDER,
		SHAPE_PIPE,
		SHAPE_ARCH,
		SHAPE_GATE,
		SHAPE_BALL,
		SHAPE_DOME
	};

	struct Vec
	{
		vec_t	x, y, z;

		Vec operator+( const Vec &v ) const { return { x + v.x, y + v.y, z + v.z }; }
		Vec operator-( const Vec &v ) const { return { x - v.x, y - v.y, z - v.z }; }
		Vec operator*( vec_t s ) const { return { x * s, y * s, z * s }; }
	};

	vec_t Dot( const Vec &a, const Vec &b ) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	Vec Cross( const Vec &a, const Vec &b ) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
	vec_t Length( const Vec &v ) { return sqrt( Dot( v, v )); }
	Vec Normalize( const Vec &v ) { const vec_t len = Length( v ); return len > 0.0 ? v * ( 1.0 / len ) : v; }
	Vec FromArray( const vec_t *v ) { return { v[0], v[1], v[2] }; }
	void ToArray( const Vec &v, vec_t *out ) { out[0] = v.x; out[1] = v.y; out[2] = v.z; }

	struct Point2
	{
		vec_t	u, w;
	};

	// The box with its own axes. Index 0 and 1 span the cross section, 2 is the
	// axis of the shape.
	struct Box
	{
		Vec		center;
		Vec		axis[3];
		vec_t		half[3];
		const side_t	*side[3][2];	// [axis][negative, positive]

		Vec Point( const Point2 &p, vec_t z ) const
		{
			return center + axis[0] * p.u + axis[1] * p.w + axis[2] * z;
		}
	};

	// Texture of a flat side which gets wrapped around a curve. The mapping of the
	// side stays valid at the start point, from there it follows the curve.
	struct Wrap
	{
		const side_t	*side;
		vec_t		along[2];
		vec_t		across[2];
		vec_t		start[2];

		Wrap( const side_t *source, const Vec &origin, const Vec &tangent, const Vec &axis ) : side( source )
		{
			for( int i = 0; i < 2; i++ )
			{
				const Vec v = FromArray( source->vecs[i] );
				along[i] = Dot( v, tangent );
				across[i] = Dot( v, axis );
				start[i] = Dot( v, origin ) + source->vecs[i][3];
			}
		}

		// a closed curve needs a whole number of repetitions, otherwise it has a seam
		void Close( vec_t length )
		{
			int	size[2] = { 0, 0 };

			TEX_GetSize( side->name, &size[0], &size[1] );
			for( int i = 0; i < 2; i++ )
			{
				const vec_t count = size[i] > 0 ? length * along[i] / size[i] : 0.0;
				if( fabs( count ) < 0.01 )
					continue;
				const vec_t whole = Q_max( 1.0, floor( fabs( count ) + 0.5 ));
				along[i] *= whole / fabs( count );
			}
		}

		// center: point of the facet, reached after s units along and m units across the curve
		void Apply( side_t *out, const Vec &center, const Vec &tangent, const Vec &axis, vec_t s, vec_t m, vec_t stretch = 1.0 ) const
		{
			for( int i = 0; i < 2; i++ )
			{
				const Vec v = tangent * ( along[i] * stretch ) + axis * across[i];
				ToArray( v, out->vecs[i] );
				out->vecs[i][3] = start[i] + s * along[i] + m * across[i] - Dot( center, v );
			}
		}
	};

	class Builder
	{
	public:
		Builder( mapent_t *mapent, const brush_t &source ) : m_mapent( mapent ), m_source( source ) {}

		void Begin()
		{
			m_brush = AllocBrush( m_mapent );
			m_brush->originalentitynum = m_source.originalentitynum;
			m_brush->originalbrushnum = m_source.originalbrushnum;
			m_brush->entitynum = m_source.entitynum;
			m_brush->flags = m_source.flags;
			m_brush->detaillevel = m_source.detaillevel;
			m_brush->contents = m_source.contents;
		}

		// the plane contains three points, inside is any point within the brush
		side_t *Side( const side_t *source, const Vec &a, const Vec &b, const Vec &c, const Vec &inside )
		{
			side_t	*side = AllocSide( m_brush );

			*side = *source;
			ToArray( b, side->planepts[1] );
			// same order as in a map file: ( p0 - p1 ) x ( p2 - p1 ) points outwards
			const bool outwards = Dot( Cross( a - b, c - b ), inside - b ) < 0.0;
			ToArray( outwards ? a : c, side->planepts[0] );
			ToArray( outwards ? c : a, side->planepts[2] );
			return side;
		}

		// touches the next part, never visible
		void Seam( const side_t *source, const Vec &a, const Vec &b, const Vec &c, const Vec &inside )
		{
			side_t	*side = Side( source, a, b, c, inside );

			Q_strncpy( side->name, "NULL", sizeof( side->name ));
			SetBits( side->flags, FSIDE_NODRAW );
		}

	private:
		mapent_t		*m_mapent;
		const brush_t	&m_source;
		brush_t		*m_brush = nullptr;
	};

	// One edge of a convex cross section
	struct Edge
	{
		Point2		from;
		const side_t	*flat = nullptr;	// keeps the mapping of this side
		const Wrap	*wrap = nullptr;	// follows the curve
		vec_t		s = 0.0;		// distance along the curve at the center of the edge
		bool		reverse = false;	// the edge runs against the curve
	};

	void Extrude( Builder &builder, const Box &box, const std::vector<Edge> &edges )
	{
		Point2 middle = { 0.0, 0.0 };
		for( const Edge &edge : edges )
		{
			middle.u += edge.from.u / edges.size();
			middle.w += edge.from.w / edges.size();
		}
		const Vec inside = box.Point( middle, 0.0 );

		builder.Begin();
		for( size_t i = 0; i < edges.size(); i++ )
		{
			const Edge &edge = edges[i];
			const Point2 &next = edges[( i + 1 ) % edges.size()].from;
			const Vec a = box.Point( edge.from, -box.half[2] );
			const Vec b = box.Point( next, -box.half[2] );
			const Vec c = box.Point( next, box.half[2] );

			if( edge.wrap )
			{
				side_t *side = builder.Side( edge.wrap->side, a, b, c, inside );
				const Vec center = ( box.Point( edge.from, 0.0 ) + box.Point( next, 0.0 )) * 0.5;
				edge.wrap->Apply( side, center, Normalize( edge.reverse ? a - b : b - a ), box.axis[2], edge.s, 0.0 );
			}
			else if( edge.flat )
				builder.Side( edge.flat, a, b, c, inside );
			else builder.Seam( box.side[0][0], a, b, c, inside );
		}

		for( int end = 0; end < 2; end++ )
		{
			const vec_t z = end ? box.half[2] : -box.half[2];
			builder.Side( box.side[2][end], box.Point( { 1.0, 0.0 }, z ), box.Point( { 0.0, 0.0 }, z ), box.Point( { 0.0, 1.0 }, z ), inside );
		}
	}

	// Splits a box brush into its axes. Turned boxes are fine, other brushes are not.
	bool ReadBox( const std::vector<side_t> &sides, int wanted, Box &box )
	{
		Vec	normals[6];
		vec_t	dists[6];
		int	pairs[3][2];
		int	numpairs = 0;

		if( sides.size() != 6 )
			return false;

		for( int i = 0; i < 6; i++ )
		{
			const Vec p1 = FromArray( sides[i].planepts[1] );
			normals[i] = Normalize( Cross( FromArray( sides[i].planepts[0] ) - p1, FromArray( sides[i].planepts[2] ) - p1 ));
			dists[i] = Dot( normals[i], p1 );
			if( Length( normals[i] ) < 0.5 )
				return false;
		}

		for( int i = 0; i < 6; i++ )
		{
			for( int j = i + 1; j < 6; j++ )
			{
				const vec_t dot = Dot( normals[i], normals[j] );
				if( dot < -0.9999 )
				{
					if( numpairs == 3 )
						return false;
					pairs[numpairs][0] = i;
					pairs[numpairs++][1] = j;
				}
				else if( fabs( dot ) > 0.001 )
					return false; // not a right angle
			}
		}
		if( numpairs != 3 )
			return false;

		// order: the pair which is closest to the wanted axis is the axis of the shape
		auto component = []( const Vec &v, int n ) { return n == 0 ? v.x : ( n == 1 ? v.y : v.z ); };
		auto closest = [&]( int first, int n )
		{
			int best = first;
			for( int i = first + 1; i < 3; i++ )
				if( fabs( component( normals[pairs[i][0]], n )) > fabs( component( normals[pairs[best][0]], n )) + 0.001 )
					best = i;
			std::swap( pairs[first], pairs[best] );
		};
		closest( 0, wanted );
		// a lying shape has its height in the second axis of the cross section
		closest( 1, wanted == 2 ? 0 : ( wanted == 0 ? 1 : 0 ));

		const int order[3] = { 1, 2, 0 };
		const int positive[3] = { wanted == 2 ? 0 : ( wanted == 0 ? 1 : 0 ), wanted == 2 ? 1 : 2, wanted };
		box.center = { 0.0, 0.0, 0.0 };
		for( int i = 0; i < 3; i++ )
		{
			int lo = pairs[order[i]][0], hi = pairs[order[i]][1];
			if( component( normals[hi], positive[i] ) < component( normals[lo], positive[i] ))
				std::swap( lo, hi );
			box.axis[i] = normals[hi];
			box.half[i] = ( dists[hi] + dists[lo] ) * 0.5;
			box.center = box.center + normals[hi] * (( dists[hi] - dists[lo] ) * 0.5 );
			box.side[i][0] = &sides[lo];
			box.side[i][1] = &sides[hi];
			if( box.half[i] * 2.0 < ROUND_MIN_SIZE )
				return false;
		}
		return true;
	}

	int CountSegments( int wanted, vec_t radius, int limit )
	{
		vec_t count = wanted;
		if( wanted <= 0 )
			count = radius > ROUND_TOLERANCE ? M_PI / acos( 1.0 - ROUND_TOLERANCE / radius ) : 0.0;
		// a multiple of four touches all sides of the box
		return bound( ROUND_MIN_SEGMENTS, int( ceil( count / 4.0 - 0.001 )) * 4, limit );
	}

	// part of an ellipse with the distance along it
	struct Curve
	{
		std::vector<Point2>	points;
		std::vector<vec_t>	lengths;	// at the points

		Curve( const Point2 &center, vec_t ru, vec_t rw, vec_t turn, int segments )
		{
			for( int i = 0; i <= segments; i++ )
			{
				vec_t c = cos( turn * i / segments ), s = sin( turn * i / segments );
				// exact values, so that neighbors meet without gaps
				if( fabs( c ) < 1e-9 ) c = 0.0;
				if( fabs( s ) < 1e-9 ) s = 0.0;
				const Point2 p = { center.u + ru * c, center.w + rw * s };
				lengths.push_back( i ? lengths.back() + hypot( p.u - points.back().u, p.w - points.back().w ) : 0.0 );
				points.push_back( p );
			}
		}

		vec_t Middle( int i ) const { return ( lengths[i] + lengths[i + 1] ) * 0.5; }
		vec_t Total() const { return lengths.back(); }
	};

	Edge CurveEdge( const Curve &curve, int i, const Wrap &wrap, bool reverse )
	{
		Edge edge;
		edge.from = curve.points[reverse ? i + 1 : i];
		edge.wrap = &wrap;
		edge.s = curve.Middle( i );
		edge.reverse = reverse;
		return edge;
	}

	Edge FlatEdge( const Point2 &from, const side_t *side )
	{
		Edge edge;
		edge.from = from;
		edge.flat = side;
		return edge;
	}

	void BuildCylinder( Builder &builder, const Box &box, int segments, vec_t taper )
	{
		const Curve curve( { 0.0, 0.0 }, box.half[0], box.half[1], M_PI * 2.0, segments );
		Wrap wrap( box.side[0][1], box.Point( { box.half[0], 0.0 }, 0.0 ), box.axis[1], box.axis[2] );
		wrap.Close( curve.Total( ));

		if( taper == 1.0 )
		{
			std::vector<Edge> edges;
			for( int i = 0; i < segments; i++ )
				edges.push_back( CurveEdge( curve, i, wrap, false ));
			Extrude( builder, box, edges );
			return;
		}

		const bool pointed = taper * Q_min( box.half[0], box.half[1] ) < ROUND_MIN_SIZE;
		const vec_t scale = pointed ? 0.0 : taper;
		const vec_t lo = -box.half[2], hi = box.half[2];
		builder.Begin();
		for( int i = 0; i < segments; i++ )
		{
			const Point2 &p = curve.points[i], &q = curve.points[i + 1];
			const Vec a = box.Point( p, lo ), b = box.Point( q, lo );
			const Vec a2 = box.Point( { p.u * scale, p.w * scale }, hi );
			const Vec b2 = box.Point( { q.u * scale, q.w * scale }, hi );
			const Vec bottom = ( a + b ) * 0.5, top = ( a2 + b2 ) * 0.5;
			const Vec tangent = Normalize( b - a );
			Vec slope = top - bottom;
			slope = Normalize( slope - tangent * Dot( slope, tangent ));
			side_t *side = builder.Side( wrap.side, a, b, a2, box.center );
			// halfway up the texture has the width of the facet
			wrap.Apply( side, ( bottom + top ) * 0.5, tangent, slope, curve.Middle( i ), 0.0, 2.0 / ( 1.0 + scale ));
		}
		for( int end = 0; end < ( pointed ? 1 : 2 ); end++ )
		{
			const vec_t z = end ? hi : lo;
			builder.Side( box.side[2][end], box.Point( { 1.0, 0.0 }, z ), box.Point( { 0.0, 0.0 }, z ), box.Point( { 0.0, 1.0 }, z ), box.center );
		}
	}

	// a closed pipe, or the half of it which stands on the floor
	void BuildPipe( Builder &builder, const Box &box, int segments, vec_t wall, bool half )
	{
		const Point2 center = { 0.0, half ? -box.half[1] : 0.0 };
		const vec_t height = half ? box.half[1] * 2.0 : box.half[1];
		const vec_t turn = half ? M_PI : M_PI * 2.0;
		const int count = half ? segments / 2 : segments;
		const Curve outer( center, box.half[0], height, turn, count );
		const Curve inner( center, box.half[0] - wall, height - wall, turn, count );
		Wrap outside( box.side[0][1], box.Point( outer.points[0], 0.0 ), box.axis[1], box.axis[2] );
		Wrap inside( box.side[0][0], box.Point( inner.points[0], 0.0 ), box.axis[1], box.axis[2] );

		if( !half )
		{
			outside.Close( outer.Total( ));
			inside.Close( inner.Total( ));
		}

		for( int i = 0; i < count; i++ )
		{
			std::vector<Edge> edges;
			edges.push_back( CurveEdge( outer, i, outside, false ));
			edges.push_back( FlatEdge( outer.points[i + 1], half && i == count - 1 ? box.side[1][0] : nullptr ));
			edges.push_back( CurveEdge( inner, i, inside, true ));
			edges.push_back( FlatEdge( inner.points[i], half && i == 0 ? box.side[1][0] : nullptr ));
			Extrude( builder, box, edges );
		}
	}

	// the box with a round opening
	void BuildGate( Builder &builder, const Box &box, int segments, vec_t wall )
	{
		const vec_t hu = box.half[0], hw = box.half[1];
		const vec_t radius = hu - wall, height = hw * 2.0 - wall;
		const vec_t rise = Q_min( radius, height );	// straight sides below the curve
		const vec_t spring = -hw + height - rise;
		const int count = segments / 2;
		const Curve curve( { 0.0, spring }, radius, rise, M_PI, count );
		const Wrap inside( box.side[0][0], box.Point( curve.points[0], 0.0 ), box.axis[1], box.axis[2] );

		for( int s = 0; s < 2; s++ )
		{
			const vec_t sign = s ? 1.0 : -1.0;
			std::vector<Edge> edges;
			edges.push_back( FlatEdge( { sign * hu, -hw }, box.side[1][0] ));
			edges.push_back( FlatEdge( { sign * radius, -hw }, box.side[0][!s] ));
			edges.push_back( FlatEdge( { sign * radius, hw }, box.side[1][1] ));
			edges.push_back( FlatEdge( { sign * hu, hw }, box.side[0][s] ));
			Extrude( builder, box, edges );
		}

		for( int i = 0; i < count; i++ )
		{
			const Point2 &p = curve.points[i], &q = curve.points[i + 1];
			std::vector<Edge> edges;
			edges.push_back( CurveEdge( curve, i, inside, true ));
			edges.push_back( FlatEdge( p, nullptr ));
			edges.push_back( FlatEdge( { p.u, hw }, box.side[1][1] ));
			edges.push_back( FlatEdge( { q.u, hw }, nullptr ));
			Extrude( builder, box, edges );
		}
	}

	void BuildBall( Builder &builder, const Box &box, int segments, bool dome )
	{
		const int rings = dome ? segments / 4 : segments / 2;
		const vec_t base = dome ? -box.half[2] : 0.0;
		const vec_t height = dome ? box.half[2] * 2.0 : box.half[2];
		const vec_t first = dome ? 0.0 : -M_PI * 0.5;
		const Curve equator( { 0.0, 0.0 }, box.half[0], box.half[1], M_PI * 2.0, segments );
		Wrap wrap( box.side[0][1], box.Point( { box.half[0], 0.0 }, base ), box.axis[1], box.axis[2] );
		vec_t m = 0.0;

		wrap.Close( equator.Total( ));
		if( !dome )
			m = -Curve( { 0.0, 0.0 }, ( box.half[0] + box.half[1] ) * 0.5, height, M_PI * 0.5, rings / 2 ).Total();

		builder.Begin();
		for( int r = 0; r < rings; r++ )
		{
			const vec_t a0 = first + ( M_PI * 0.5 - first ) * r / rings;
			const vec_t a1 = first + ( M_PI * 0.5 - first ) * ( r + 1 ) / rings;
			const vec_t c0 = !dome && r == 0 ? 0.0 : cos( a0 );
			const vec_t c1 = r == rings - 1 ? 0.0 : cos( a1 );
			const vec_t z0 = base + height * sin( a0 ), z1 = base + height * sin( a1 );
			const vec_t step = hypot(( c1 - c0 ) * ( box.half[0] + box.half[1] ) * 0.5, z1 - z0 );

			for( int i = 0; i < segments; i++ )
			{
				const Point2 &p = equator.points[i], &q = equator.points[i + 1];
				const Vec a = box.Point( { p.u * c0, p.w * c0 }, z0 ), b = box.Point( { q.u * c0, q.w * c0 }, z0 );
				const Vec c = box.Point( { p.u * c1, p.w * c1 }, z1 ), d = box.Point( { q.u * c1, q.w * c1 }, z1 );
				const Vec tangent = Normalize( box.axis[0] * ( q.u - p.u ) + box.axis[1] * ( q.w - p.w ));
				Vec slope = ( c + d - a - b ) * 0.5;
				slope = Normalize( slope - tangent * Dot( slope, tangent ));
				side_t *side = c0 > 0.0 ? builder.Side( wrap.side, a, b, c, box.center ) : builder.Side( wrap.side, a, c, d, box.center );
				wrap.Apply( side, ( a + b + c + d ) * 0.25, tangent, slope, equator.Middle( i ), m + step * 0.5, 2.0 / ( c0 + c1 ));
			}
			m += step;
		}
		if( dome )
			builder.Side( box.side[2][0], box.Point( { 1.0, 0.0 }, base ), box.Point( { 0.0, 0.0 }, base ), box.Point( { 0.0, 1.0 }, base ), box.center );
	}

	RoundShape ParseShape( const char *name )
	{
		static const struct { const char *name; RoundShape shape; } shapes[] =
		{
			{ "cylinder", SHAPE_CYLINDER }, { "1", SHAPE_CYLINDER },
			{ "pipe", SHAPE_PIPE }, { "arch", SHAPE_ARCH }, { "gate", SHAPE_GATE },
			{ "ball", SHAPE_BALL }, { "dome", SHAPE_DOME },
		};

		if( !name[0] || !Q_stricmp( name, "0" ) || !Q_stricmp( name, "none" ))
			return SHAPE_NONE;
		for( const auto &entry : shapes )
			if( !Q_stricmp( name, entry.name ))
				return entry.shape;
		MsgDev( D_ERROR, "Entity %i: unknown _round shape \"%s\"\n", g_numparsedentities, name );
		return SHAPE_NONE;
	}
}

/*
================
RoundEntityBrushes

replaces the boxes of an entity with "_round" by round solids
================
*/
void RoundEntityBrushes( mapent_t *mapent, const char *classname )
{
	entity_t		*ent = (entity_t *)mapent;
	const char	*name = ValueForKey( ent, "_round" );

	if( !name[0] && !Q_stricmp( classname, "func_detail_round" ))
		name = "cylinder";

	const RoundShape shape = ParseShape( name );
	if( shape == SHAPE_NONE )
		return;
	if( !Q_stricmp( classname, "worldspawn" ))
	{
		MsgDev( D_ERROR, "_round is ignored for the worldspawn, use func_detail_round\n" );
		return;
	}

	const bool standing = ( shape == SHAPE_ARCH || shape == SHAPE_GATE );
	const char *axisname = ValueForKey( ent, "_round_axis" );
	const int wanted_segments = IntForKey( ent, "_round_segments" );
	const vec_t wall = CheckKey( ent, "_round_wall" ) ? FloatForKey( ent, "_round_wall" ) : ROUND_DEFAULT_WALL;
	const vec_t taper = CheckKey( ent, "_round_taper" ) ? bound( 0.0, FloatForKey( ent, "_round_taper" ), 1.0 ) : 1.0;
	const bool world = !Q_strncmp( classname, "func_detail", 11 ) || !Q_strcmp( classname, "func_group" );
	int axis = -1;

	if( !Q_stricmp( axisname, "x" )) axis = 0;
	else if( !Q_stricmp( axisname, "y" )) axis = 1;
	else if( !Q_stricmp( axisname, "z" )) axis = 2;

	const int count = mapent->brushes.Count();
	std::vector<bool> replaced( count, false );

	for( int i = 0; i < count; i++ )
	{
		// the array moves when brushes are added
		brush_t	source;
		memcpy( (void *)&source, (void *)&mapent->brushes[i], sizeof( source ));
		memset( (void *)&source.sides, 0, sizeof( source.sides )); // stays with its owner
		std::vector<side_t> sides( &mapent->brushes[i].sides[0], &mapent->brushes[i].sides[0] + mapent->brushes[i].sides.Count( ));
		Box	box;

		// structural round brushes would cut the visibility into slices
		if( world )
			source.detaillevel = Q_max( source.detaillevel, 1 );

		bool valid = source.contents != CONTENTS_ORIGIN && !FBitSet( source.flags, FBRUSH_PATCH );
		if( valid )
		{
			int wanted = axis;
			if( standing && ( wanted < 0 || wanted == 2 ))
			{
				// the way leads through the thin direction
				valid = ReadBox( sides, 0, box );
				wanted = ( valid && box.half[0] < box.half[2] ) ? 1 : 0;
			}
			else if( wanted < 0 )
				wanted = 2;
			valid = valid && ReadBox( sides, wanted, box );

			if( !valid )
				MsgDev( D_ERROR, "Entity %i, Brush %i: only boxes can be rounded\n", source.originalentitynum, source.originalbrushnum );
			else if( shape == SHAPE_PIPE || standing )
			{
				const vec_t height = standing ? box.half[1] * 2.0 : box.half[1];
				if( wall < ROUND_MIN_SIZE || wall > Q_min( box.half[0], height ) - ROUND_MIN_SIZE )
				{
					MsgDev( D_ERROR, "Entity %i, Brush %i: _round_wall %g does not fit into the box\n",
						source.originalentitynum, source.originalbrushnum, (double)wall );
					valid = false;
				}
			}
		}

		if( valid )
		{
			Builder builder( mapent, source );
			vec_t radius = Q_max( box.half[0], standing ? box.half[1] * 2.0 : box.half[1] );

			switch( shape )
			{
			case SHAPE_PIPE:
			case SHAPE_ARCH:
				BuildPipe( builder, box, CountSegments( wanted_segments, radius, ROUND_MAX_SEGMENTS ), wall, standing );
				break;
			case SHAPE_GATE:
				BuildGate( builder, box, CountSegments( wanted_segments, box.half[0] - wall, ROUND_MAX_SEGMENTS ), wall );
				break;
			case SHAPE_BALL:
			case SHAPE_DOME:
				radius = Q_max( radius, box.half[2] );
				BuildBall( builder, box, CountSegments( wanted_segments, radius, ROUND_MAX_BALL_SEGMENTS ), shape == SHAPE_DOME );
				break;
			default:
				BuildCylinder( builder, box, CountSegments( wanted_segments, radius, ROUND_MAX_SEGMENTS ), taper );
				break;
			}
			replaced[i] = true;
		}
	}

	for( int i = count - 1; i >= 0; i-- )
		if( replaced[i] )
			DeleteBrush( mapent, &mapent->brushes[i] );
}
