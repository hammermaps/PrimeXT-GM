// g++ -std=c++17 -fsanitize=address,undefined -fno-sanitize-recover tests/locus_math_test.cpp -o locus_math_test && ./locus_math_test
#include "../server/locus_math.h"
#include <cassert>
#include <iostream>

static bool Near( float a, float b ) { return std::fabs( a - b ) < 0.001f; }

int main()
{
	using namespace locus;
	for( const char *text : { "1", "-1", ".5", "-.5", "+2", "0 0 1" } ) assert( IsNumber( text ));
	for( const char *text : { "", "-", "*locus", "name", "..", "-a", "." } ) assert( !IsNumber( text ));
	assert( RangeSeparator( "1..5" ) && RangeSeparator( "a..b" ) && !RangeSeparator( "1.5" ) && !RangeSeparator( "..5" ));

	float v[3];
	const auto low = []( float a, float ) { return a; };
	const auto high = []( float, float b ) { return b; };
	ReadRandomVector( "1 2 3 .. 4 5 6", v, low ); assert( v[0] == 1 && v[1] == 2 && v[2] == 3 );
	ReadRandomVector( "1 2 3 .. 4 5 6", v, high ); assert( v[0] == 4 && v[1] == 5 && v[2] == 6 );
	ReadRandomVector( "4 -2 3..1 5  -6", v, high ); assert( v[0] == 4 && v[1] == 5 && v[2] == 3 );
	ReadRandomVector( " 7  8", v, high ); assert( v[0] == 7 && v[1] == 8 && v[2] == 0 );

	assert( Clamp( 5, 0, 10, CLAMP_WRAP ) == 5 && Clamp( -1, 0, 10, CLAMP_NEAREST ) == 0 && Clamp( 11, 0, 10, CLAMP_NEAREST ) == 10 );
	assert( Clamp( 5, 1, 4, CLAMP_WRAP ) == 2 && Clamp( 7, 1, 4, CLAMP_WRAP ) == 4 && Clamp( 0, 1, 4, CLAMP_WRAP ) == 3 && Clamp( -2, 1, 4, CLAMP_WRAP ) == 1 );
	assert( Clamp( 11, 0, 10, CLAMP_BOUNCE ) == 9 && Clamp( -1, 0, 10, CLAMP_BOUNCE ) == 1 && Clamp( 23, 0, 10, CLAMP_BOUNCE ) == 3 && Clamp( -23, 0, 10, CLAMP_BOUNCE ) == 3 );
	for( int policy = 0; policy < 3; policy++ )	// must end with a value
	{
		assert( Clamp( 7, 3, 3, policy ) == 3 && Clamp( 1, 3, 3, policy ) == 3 );
		assert( std::isfinite( Clamp( 1e30f, 0, 1, policy )) && std::isfinite( Clamp( INFINITY, 0, 1, policy )) && std::isfinite( Clamp( NAN, 0, 1, policy )));
		assert( std::isfinite( Clamp( 5, 10, 0, policy )));
	}

	assert( Cast( 2.5f, CAST_ROUND ) == 3 && Cast( -2.5f, CAST_FLOOR ) == -3 && Cast( 2.1f, CAST_CEIL ) == 3 && Cast( -2.9f, CAST_TRUNC ) == -2 && Cast( 2.5f, CAST_NONE ) == 2.5f );

	const struct { int mode; float in, out; } transforms[] = { { 0, 3, 3 }, { 1, 0.25f, 0.75f }, { 2, 3, -3 }, { 3, 4, 0.25f }, { 4, 3, 9 }, { 5, 2, 0.25f }, { 6, 9, 3 },
		{ 7, 60, 0.5f }, { 8, 30, 0.5f }, { 9, 45, 1 }, { 10, 0.5f, 60 }, { 11, 0.5f, 30 }, { 12, 1, 45 }, { 10, 5, 0 } };
	for( const auto &t : transforms ) { float x = t.in; assert( Transform( x, t.mode ) && Near( x, t.out )); }
	for( int mode : { 3, 5 } ) { float x = 0; assert( !Transform( x, mode )); }
	float negative = -1; assert( !Transform( negative, TRANSFORM_SQUARE_ROOT ));

	const struct { int op; float a, b, out; } operations[] = { { 0, 1, 2, 3 }, { 1, 1, 2, -1 }, { 2, 3, 2, 6 }, { 3, 3, 2, 1.5f }, { 4, 7, 4, 3 }, { 5, 7, 4, 4 }, { 6, 7, 4, 7 } };
	for( const auto &o : operations ) { float x = o.a; assert( Operate( x, o.b, o.op ) && x == o.out ); }
	for( int op : { 3, 4, 99 } ) { float x = 1; assert( !Operate( x, 0, op )); }
	std::cout << "locus_math_test: ok\n";
}
