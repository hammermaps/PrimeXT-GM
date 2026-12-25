// gcc -std=c11 -g -fsanitize=address,undefined -Ixash3d/engine/client/sound tests/mouth_curve_test.c -lm -o mouth_curve_test && ./mouth_curve_test
#include "../xash3d/engine/client/sound/mouth_curve.c"
#include <assert.h>
#include <stdio.h>

#define SECONDS 4
static short s_sound[96000 * SECONDS * 2];
static signed char s_sound8[11025 * SECONDS];
static float s_work[SECONDS * MOUTH_CURVE_RATE * 2];
static unsigned char s_curve[8][SECONDS * MOUTH_CURVE_RATE];

// one second each: a vowel, silence, an "s" with the same loudness, a vowel with half of the loudness
static int MakeSound( int rate, int channels, double volume )
{
	for( int i = 0; i < rate * SECONDS; i++ )
	{
		const double t = i / (double)rate;
		double x = 0.0;

		if( t < 1.0 || t >= 3.0 )
			x = ( sin( 2 * PI * 150 * t ) + sin( 2 * PI * 600 * t ) + 0.5 * sin( 2 * PI * 1050 * t )) * ( t < 1.0 ? 0.4 : 0.2 );
		else if( t >= 2.0 )
			x = 0.9 * sin( 2 * PI * 4800 * t );
		for( int c = 0; c < channels; c++ )
			s_sound[i * channels + c] = (short)( x * volume * 32000 );
	}
	return rate * SECONDS;
}

static double Mean( const unsigned char *curve, double from, double to )
{
	double sum = 0.0;
	int count = 0;
	for( int i = (int)( from * MOUTH_CURVE_RATE ); i < to * MOUTH_CURVE_RATE; i++, count++ )
		sum += curve[i] / 255.0;
	return sum / count;
}

int main( void )
{
	static const struct { int rate, channels; double volume; } kinds[] = { { 11025, 1, 0.5 }, { 22050, 1, 0.5 }, { 44100, 1, 0.5 }, { 44100, 2, 0.5 }, { 96000, 1, 0.5 }, { 11025, 1, 0.1 } };

	assert( MouthCurve_Length( 0, 11025 ) == 0 && MouthCurve_Length( 100, 0 ) == 0 && MouthCurve_Length( 1, 11025 ) == 1 && MouthCurve_Length( 11025, 11025 ) == 100 );
	MouthCurve_Build( s_sound, 2, 1, 11025, 0, s_work, s_curve[0] );	// must not touch anything

	for( int k = 0; k < 6; k++ )
	{
		const int samples = MakeSound( kinds[k].rate, kinds[k].channels, kinds[k].volume );
		assert( MouthCurve_Length( samples, kinds[k].rate ) == SECONDS * MOUTH_CURVE_RATE );
		MouthCurve_Build( s_sound, 2, kinds[k].channels, kinds[k].rate, samples, s_work, s_curve[k] );

		printf( "%5d Hz %d ch volume %.1f: vowel %.2f silence %.2f s %.2f quiet vowel %.2f\n", kinds[k].rate, kinds[k].channels, kinds[k].volume,
			Mean( s_curve[k], 0.2, 1 ), Mean( s_curve[k], 1.5, 2 ), Mean( s_curve[k], 2.3, 3 ), Mean( s_curve[k], 3.2, 4 ));
		assert( Mean( s_curve[k], 0.2, 1 ) > 0.95 );	// also in a quiet recording
		assert( Mean( s_curve[k], 1.5, 2 ) < 0.01 );
		assert( Mean( s_curve[k], 2.3, 3 ) < 0.15 );
		assert( Mean( s_curve[k], 3.2, 4 ) > 0.4 && Mean( s_curve[k], 3.2, 4 ) < 0.7 );
		for( int i = 0; i < SECONDS * MOUTH_CURVE_RATE; i++ )
			assert( abs( s_curve[k][i] - s_curve[0][i] ) < 20 );	// the same movement in all formats
	}

	// 8 bit
	MakeSound( 11025, 1, 0.5 );
	for( int i = 0; i < 11025 * SECONDS; i++ )
		s_sound8[i] = s_sound[i] / 256;
	MouthCurve_Build( s_sound8, 1, 1, 11025, 11025 * SECONDS, s_work, s_curve[7] );
	for( int i = 0; i < SECONDS * MOUTH_CURVE_RATE; i++ )
		assert( abs( s_curve[7][i] - s_curve[0][i] ) < 12 );

	// noise of a silent recording must not move the mouth
	for( int i = 0; i < 11025 * SECONDS; i++ )
		s_sound[i] = rand() % 65 - 32;
	MouthCurve_Build( s_sound, 2, 1, 11025, 11025 * SECONDS, s_work, s_curve[0] );
	assert( Mean( s_curve[0], 0, SECONDS ) < 0.02 );

	puts( "mouth_curve_test: ok" );
	return 0;
}
