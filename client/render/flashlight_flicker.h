/*
flashlight_flicker.h - brightness of the flashlight over the time
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <math.h>
#include <stdint.h>

// Everything follows from the time, there is no state: each lamp (seed) has its own
// slight unrest, now and then a short flicker, and it dims before the battery is empty.
namespace flashlight
{
constexpr float FLICKER_SLOT = 12.0f;	// seconds with at most one flicker
constexpr float FLICKER_CHANCE = 0.4f;	// so one in about 30 seconds
constexpr float LOW_BATTERY = 0.25f;	// share of the battery where it starts to dim
constexpr float UNREST = 0.08f;		// share of the brightness which wanders

inline float Random( uint32_t a, uint32_t b )
{
	uint32_t h = a * 0x8da6b343u ^ b * 0xd8163841u;
	h ^= h >> 16;
	h *= 0x7feb352du;
	h ^= h >> 15;
	h *= 0x846ca68bu;
	h ^= h >> 16;
	return ( h >> 8 ) / 16777216.0f;
}

// smooth values between 0 and 1
inline float Noise( float time, uint32_t seed )
{
	const float whole = floorf( time );
	float part = time - whole;
	part = part * part * ( 3.0f - 2.0f * part );
	const uint32_t i = static_cast<uint32_t>( whole );
	return Random( i, seed ) * ( 1.0f - part ) + Random( i + 1, seed ) * part;
}

// 1, or less while the lamp flickers
inline float Flicker( float time, uint32_t seed )
{
	const uint32_t slot = static_cast<uint32_t>( time / FLICKER_SLOT );
	if( Random( slot, seed + 11 ) >= FLICKER_CHANCE )
		return 1.0f;

	const float length = 0.15f + 0.45f * Random( slot, seed + 12 );
	const float start = slot * FLICKER_SLOT + Random( slot, seed + 13 ) * ( FLICKER_SLOT - length );
	if( time < start || time >= start + length )
		return 1.0f;

	// hard steps, as with a loose contact
	const float value = Random( static_cast<uint32_t>(( time - start ) * 22.0f ), seed + slot * 31 );
	return value < 0.5f ? 0.2f + value : 1.0f;
}

// factor of the brightness; battery from 0 to 1
inline float Brightness( float time, uint32_t seed, float battery, float strength )
{
	time = time > 0.0f ? time : 0.0f;
	const float unrest = Noise( time * 2.3f, seed ) * 0.65f + Noise( time * 9.0f, seed + 1 ) * 0.35f - 0.5f;
	float light = 1.0f + unrest * 2.0f * UNREST * strength;
	light *= 1.0f - ( 1.0f - Flicker( time, seed )) * ( strength < 1.0f ? strength : 1.0f );

	if( battery < LOW_BATTERY )
	{
		const float left = battery > 0.0f ? battery / LOW_BATTERY : 0.0f;
		light *= 0.08f + 0.92f * powf( left, 0.8f );
	}
	return light > 0.0f ? light : 0.0f;
}
}
