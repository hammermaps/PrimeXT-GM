// Brightness of the flashlight: g++ -std=c++17 -fsanitize=address tests/flashlight_flicker_test.cpp -o flashlight_flicker_test && ./flashlight_flicker_test
#include <assert.h>
#include <stdio.h>
#include "../client/render/flashlight_flicker.h"

int main()
{
	const float step = 0.01f;
	float low = 10.0f, high = 0.0f;
	int flickers = 0;
	bool flickering = false;

	for( int i = 0; i < 360000; i++ )	// one hour
	{
		const float time = i * step;
		const bool now = flashlight::Flicker( time, 1 ) < 1.0f;
		if( now )
			flickering = true;
		else if( time - floorf( time / flashlight::FLICKER_SLOT ) * flashlight::FLICKER_SLOT < step && flickering )
		{
			flickers++;
			flickering = false;
		}

		const float light = flashlight::Brightness( time, 1, 1.0f, 1.0f );
		assert( light > 0.1f && light <= 1.0f + flashlight::UNREST );
		if( !now )
		{
			low = light < low ? light : low;
			high = light > high ? light : high;
		}
		assert( flashlight::Brightness( time, 1, 1.0f, 0.0f ) == 1.0f );
	}

	// noticeable but slight, and not often
	assert( low < 0.95f && low >= 1.0f - flashlight::UNREST );
	assert( high > 1.05f );
	assert( flickers > 60 && flickers < 200 );

	// dims steadily as the battery runs out
	float previous = 2.0f;
	for( int battery = 100; battery >= 0; battery-- )
	{
		const float light = flashlight::Brightness( 1.0f, 1, battery / 100.0f, 0.0f );
		assert( light <= previous );
		previous = light;
	}
	assert( previous < 0.1f );

	printf( "flashlight flicker: ok (%.2f to %.2f, %d flickers per hour)\n", low, high, flickers );
	return 0;
}
