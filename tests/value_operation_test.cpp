// g++ -std=c++17 -fsanitize=address,undefined tests/value_operation_test.cpp -o value_operation_test && ./value_operation_test
#include "../server/value_operation.h"
#include <cassert>
#include <cstdio>

using namespace logic;

static float F( float a, float b, int op, bool ok = true ) { const bool r = Change( a, b, op ); assert( r == ok ); return a; }
static int I( int a, int b, int op, bool ok = true ) { const bool r = Change( a, b, op ); assert( r == ok ); return a; }

int main()
{
	assert( Compare( 1, 1, TEST_EQUAL ) && !Compare( 1, 2, TEST_EQUAL ) && Compare( 1, 2, TEST_NOT_EQUAL ));
	assert( Compare( 2, 1, TEST_GREATER ) && !Compare( 1, 1, TEST_GREATER ) && Compare( 1, 1, TEST_GREATER_EQUAL ));
	assert( Compare( 1, 2, TEST_LESS ) && !Compare( 1, 1, TEST_LESS ) && Compare( 1, 1, TEST_LESS_EQUAL ) && !Compare( 1, 1, 77 ));

	assert( F( 5, 2, VALUE_REPLACE ) == 2 && F( 5, 2, VALUE_ADD ) == 7 && F( 5, 2, VALUE_SUB ) == 3 && F( 5, 2, VALUE_MUL ) == 10 );
	assert( F( 5, 2, VALUE_DIV ) == 2.5f && F( 5.5f, 2, VALUE_MOD ) == 1.5f && F( 5, 2, VALUE_POW ) == 25 && F( 5, 2, VALUE_MIN ) == 2 && F( 5, 2, VALUE_MAX ) == 5 );
	assert( F( 5, 0, VALUE_DIV, false ) == 5 && F( 5, 0, VALUE_MOD, false ) == 5 && F( -1, 0.5f, VALUE_POW, false ) == -1 && F( 5, 1, VALUE_AND, false ) == 5 );

	assert( I( 6, 3, VALUE_AND ) == 2 && I( 6, 3, VALUE_OR ) == 7 && I( 6, 3, VALUE_XOR ) == 5 && I( 7, 2, VALUE_CLEAR_BITS ) == 5 );
	assert( I( 7, 2, VALUE_DIV ) == 3 && I( 7, 2, VALUE_MOD ) == 1 && I( 7, 2, VALUE_POW ) == 49 && I( 7, 2, VALUE_MIN ) == 2 && I( 7, 2, VALUE_MAX ) == 7 );
	assert( I( 7, 0, VALUE_DIV, false ) == 7 && I( 7, 0, VALUE_MOD, false ) == 7 && I( 7, 1, VALUE_APPEND, false ) == 7 );
	assert( I( INT_MIN, -1, VALUE_DIV, false ) == INT_MIN && I( INT_MIN, -1, VALUE_MOD ) == 0 && I( INT_MAX, 1, VALUE_ADD, false ) == INT_MAX );
	assert( I( 0, -1, VALUE_POW, false ) == 0 && I( 10, 20, VALUE_POW, false ) == 10 );
	assert( ToInteger( 3.9f ) == 3 && ToInteger( 1e20f ) == INT_MAX && ToInteger( -1e20f ) == INT_MIN && ToInteger( NAN ) == 0 );

	int seed = 42, again = 42, count[4] = {};
	for( int i = 0; i < 40000; i++ )
	{
		const int value = ScheduledRandom( seed, 0, 3 );
		assert( value >= 0 && value <= 3 && value == ScheduledRandom( again, 0, 3 ));
		count[value]++;
	}
	for( int c : count )
		assert( c > 9500 && c < 10500 );
	for( int i = 0; i < 1000; i++ )
	{
		const float value = ScheduledRandom( seed, 2.0f, 3.0f );
		assert( value >= 2.0f && value < 3.0f + 1e-6f );
	}
	assert( ScheduledRandom( seed, 5, 5 ) == 5 );
	std::puts( "value_operation_test: ok" );
}
