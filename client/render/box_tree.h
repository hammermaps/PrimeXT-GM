/*
box_tree.h - bounding volume hierarchy over axis aligned boxes
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

For data that doesn't move. Queries give the same result as a loop over all boxes.
*/

#ifndef BOX_TREE_H
#define BOX_TREE_H

#include <algorithm>
#include <cstdint>
#include <vector>

class CBoxTree
{
public:
	struct box_t
	{
		float	mins[3];
		float	maxs[3];
		uint32_t	item;	// chosen by the caller
	};

	void Clear( void )
	{
		m_boxes.clear();
		m_nodes.clear();
	}

	void Build( std::vector<box_t> boxes )
	{
		m_boxes = std::move( boxes );
		m_nodes.clear();
		if( m_boxes.empty( ))
			return;
		m_nodes.reserve( m_boxes.size() );
		m_nodes.resize( 1 );
		BuildNode( 0, 0, uint32_t( m_boxes.size( )));
	}

	// culled( mins, maxs ) must also be true for all boxes inside of a culled box.
	// The items are appended without an order, each one has to be tested again.
	template<typename Culled>
	void Collect( const Culled &culled, std::vector<uint32_t> &items ) const
	{
		if( m_nodes.empty( ))
			return;

		uint32_t stack[MAX_DEPTH];
		int depth = 0;
		stack[depth++] = 0;
		while( depth > 0 )
		{
			const node_t &node = m_nodes[stack[--depth]];
			if( culled( node.mins, node.maxs ))
				continue;
			if( !node.count )
			{
				stack[depth++] = node.first + 1;
				stack[depth++] = node.first;
				continue;
			}
			for( uint32_t i = node.first; i < node.first + node.count; ++i )
				items.push_back( m_boxes[i].item );
		}
	}

	// Calls visit( item, distance ) for all boxes that may be the closest one to the point.
	// visit returns the best squared distance so far, equal distances are visited too.
	template<typename Visit>
	void Nearest( const float point[3], const Visit &visit ) const
	{
		if( m_nodes.empty( ))
			return;

		struct entry_t { uint32_t node; float dist; } stack[MAX_DEPTH];
		int depth = 0;
		float best = 3.4e38f;
		stack[depth++] = { 0, DistanceSqr( m_nodes[0].mins, m_nodes[0].maxs, point ) };
		while( depth > 0 )
		{
			const entry_t entry = stack[--depth];
			if( entry.dist > best )
				continue;
			const node_t &node = m_nodes[entry.node];
			if( node.count )
			{
				for( uint32_t i = node.first; i < node.first + node.count; ++i )
				{
					const float dist = DistanceSqr( m_boxes[i].mins, m_boxes[i].maxs, point );
					if( dist <= best )
						best = visit( m_boxes[i].item, dist );
				}
				continue;
			}
			const node_t &a = m_nodes[node.first], &b = m_nodes[node.first + 1];
			const entry_t left = { node.first, DistanceSqr( a.mins, a.maxs, point ) };
			const entry_t right = { node.first + 1, DistanceSqr( b.mins, b.maxs, point ) };
			// the closer child is taken from the stack first
			stack[depth++] = left.dist <= right.dist ? right : left;
			stack[depth++] = left.dist <= right.dist ? left : right;
		}
	}

	static float DistanceSqr( const float mins[3], const float maxs[3], const float point[3] )
	{
		float dist = 0.0f;
		for( int a = 0; a < 3; ++a )
		{
			const float d = std::max( 0.0f, std::max( mins[a] - point[a], point[a] - maxs[a] ));
			dist += d * d;
		}
		return dist;
	}

private:
	static constexpr int MAX_DEPTH = 64;	// each level halves the boxes, 33 are enough for 2^32
	static constexpr uint32_t LEAF_SIZE = 8;

	struct node_t
	{
		float	mins[3];
		float	maxs[3];
		uint32_t	first;	// first box or left child
		uint32_t	count;	// 0 - inner node, children are first and first + 1
	};

	void BuildNode( uint32_t index, uint32_t first, uint32_t count )
	{
		node_t node;
		float cmins[3], cmaxs[3];
		for( int a = 0; a < 3; ++a )
		{
			node.mins[a] = cmins[a] = 3.4e38f;
			node.maxs[a] = cmaxs[a] = -3.4e38f;
			for( uint32_t i = first; i < first + count; ++i )
			{
				const float center = m_boxes[i].mins[a] * 0.5f + m_boxes[i].maxs[a] * 0.5f;
				node.mins[a] = std::min( node.mins[a], m_boxes[i].mins[a] );
				node.maxs[a] = std::max( node.maxs[a], m_boxes[i].maxs[a] );
				cmins[a] = std::min( cmins[a], center );
				cmaxs[a] = std::max( cmaxs[a], center );
			}
		}
		node.first = first;
		node.count = count;
		if( count <= LEAF_SIZE )
		{
			m_nodes[index] = node;
			return;
		}

		int axis = 0;
		for( int a = 1; a < 3; ++a )
		{
			if( cmaxs[a] - cmins[a] > cmaxs[axis] - cmins[axis] )
				axis = a;
		}

		const uint32_t half = count / 2;
		std::nth_element( m_boxes.begin() + first, m_boxes.begin() + first + half, m_boxes.begin() + first + count,
			[axis]( const box_t &a, const box_t &b )
			{
				return a.mins[axis] * 0.5f + a.maxs[axis] * 0.5f < b.mins[axis] * 0.5f + b.maxs[axis] * 0.5f;
			} );

		const uint32_t child = uint32_t( m_nodes.size( ));
		node.first = child;
		node.count = 0;
		m_nodes[index] = node;
		m_nodes.resize( child + 2 );
		BuildNode( child, first, half );
		BuildNode( child + 1, first + half, count - half );
	}

	std::vector<box_t>	m_boxes;
	std::vector<node_t>	m_nodes;
};

#endif // BOX_TREE_H
