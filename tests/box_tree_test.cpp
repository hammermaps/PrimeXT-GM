// Standalone: g++ -std=c++17 -fsanitize=address tests/box_tree_test.cpp -o box_tree_test && ./box_tree_test
#include "../client/render/box_tree.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>

namespace
{
	bool Overlaps( const float amins[3], const float amaxs[3], const float bmins[3], const float bmaxs[3] )
	{
		for( int a = 0; a < 3; ++a )
		{
			if( amins[a] > bmaxs[a] || amaxs[a] < bmins[a] )
				return false;
		}
		return true;
	}

	void Check( std::mt19937 &random, uint32_t count, float range )
	{
		std::uniform_real_distribution<float> pos( -range, range ), size( 0.0f, range * 0.1f );
		std::vector<CBoxTree::box_t> boxes( count );
		for( uint32_t i = 0; i < count; ++i )
		{
			boxes[i].item = i;
			for( int a = 0; a < 3; ++a )
			{
				// whole numbers give many equal distances
				boxes[i].mins[a] = std::floor( pos( random ));
				boxes[i].maxs[a] = boxes[i].mins[a] + std::floor( size( random ));
			}
		}

		CBoxTree tree;
		tree.Build( boxes );
		for( int n = 0; n < 200; ++n )
		{
			float mins[3], maxs[3], point[3];
			for( int a = 0; a < 3; ++a )
			{
				point[a] = std::floor( pos( random ));
				mins[a] = pos( random );
				maxs[a] = mins[a] + size( random ) * 4.0f;
			}

			auto culled = [&]( const float *bmins, const float *bmaxs ) { return !Overlaps( bmins, bmaxs, mins, maxs ); };
			std::vector<uint32_t> found, expected;
			tree.Collect( culled, found );
			std::sort( found.begin(), found.end( ));
			assert( std::adjacent_find( found.begin(), found.end( )) == found.end( ));
			found.erase( std::remove_if( found.begin(), found.end(),
				[&]( uint32_t i ) { return culled( boxes[i].mins, boxes[i].maxs ); } ), found.end( ));

			float best = 3.4e38f, tree_best = 3.4e38f;
			uint32_t item = ~0u, tree_item = ~0u;
			for( uint32_t i = 0; i < count; ++i )
			{
				if( !culled( boxes[i].mins, boxes[i].maxs ))
					expected.push_back( i );
				const float dist = CBoxTree::DistanceSqr( boxes[i].mins, boxes[i].maxs, point );
				if( dist < best )
				{
					best = dist;
					item = i;
				}
			}
			tree.Nearest( point, [&]( uint32_t i, float dist )
			{
				if( dist < tree_best || ( dist == tree_best && i < tree_item ))
				{
					tree_best = dist;
					tree_item = i;
				}
				return tree_best;
			} );
			assert( found == expected );
			assert( item == tree_item && best == tree_best );
		}
	}
}

int main()
{
	std::mt19937 random( 1 );
	for( uint32_t count : { 0u, 1u, 2u, 8u, 9u, 17u, 1000u, 5000u } )
	{
		Check( random, count, 100.0f );
		Check( random, count, 30000.0f );
	}
	Check( random, 3000, 1.0f ); // nearly all boxes are equal
	std::cout << "PASS: box tree gives the same boxes and closest box as a loop over all\n";
}
