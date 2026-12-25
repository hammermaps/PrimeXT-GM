/*
locus_math.h - number and vector rules of the calc_* entities, independent of the engine
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace locus
{
	enum { CLAMP_NEAREST = 0, CLAMP_WRAP, CLAMP_BOUNCE };
	enum { CAST_NONE = 0, CAST_ROUND, CAST_FLOOR, CAST_CEIL, CAST_TRUNC };
	enum { OP_ADD = 0, OP_SUBTRACT, OP_MULTIPLY, OP_DIVIDE, OP_MOD, OP_MIN, OP_MAX };
	enum { TRANSFORM_NONE = 0, TRANSFORM_REVERSED, TRANSFORM_NEGATIVE, TRANSFORM_RECIPROCAL, TRANSFORM_SQUARE, TRANSFORM_INVERSE_SQUARE,
		TRANSFORM_SQUARE_ROOT, TRANSFORM_COS, TRANSFORM_SIN, TRANSFORM_TAN, TRANSFORM_ACOS, TRANSFORM_ASIN, TRANSFORM_ATAN };

	// everything else is the name of an entity
	inline bool IsNumber( const char *text )
	{
		if( *text == '-' || *text == '+' )
			text++;
		if( *text == '.' )
			text++;
		return *text >= '0' && *text <= '9';
	}

	// The second half of a range "a..b", or NULL. The first dot of "1...5" belongs to the number.
	inline const char *RangeSeparator( const char *text )
	{
		const char *dots = strstr( text, ".." );
		return dots && dots != text ? dots : nullptr;
	}

	// reads up to three numbers, missing ones are 0; returns the end of the text that was used
	inline const char *ReadVector( const char *text, float result[3] )
	{
		for( int i = 0; i < 3; i++ )
		{
			char *end;
			result[i] = 0.0f;
			while( *text == ' ' || *text == '\t' )
				text++;
			if( !IsNumber( text ))
				continue;
			result[i] = strtof( text, &end );
			if( *end == '.' && end[-1] == '.' )
				end--;	// "3..1" is a range, not "3." and ".1"
			text = end;
		}
		return text;
	}

	// "x y z" or a random vector between two corners "x y z .. x y z"; random( min, max ) returns a number
	template<typename Random>
	void ReadRandomVector( const char *text, float result[3], Random &&random )
	{
		float other[3];
		text = ReadVector( text, result );
		while( *text == ' ' || *text == '\t' )
			text++;
		if( strncmp( text, "..", 2 ))
			return;

		ReadVector( text + 2, other );
		for( int i = 0; i < 3; i++ )
			result[i] = random( std::min( result[i], other[i] ), std::max( result[i], other[i] ));
	}

	inline float Cast( float value, int mode )
	{
		switch( mode )
		{
		case CAST_ROUND: return std::round( value );
		case CAST_FLOOR: return std::floor( value );
		case CAST_CEIL: return std::ceil( value );
		case CAST_TRUNC: return std::trunc( value );
		default: return value;
		}
	}

	inline float Clamp( float value, float min, float max, int policy )
	{
		if( value >= min && value <= max )
			return value;

		const float range = max - min;
		if( policy == CLAMP_NEAREST || range <= 0.0f || !std::isfinite( value ))
			return value > max && range >= 0.0f ? max : min;

		if( policy == CLAMP_WRAP )
		{
			const float rest = std::fmod( value > max ? value - max : min - value, range );
			if( value > max )
				return rest == 0.0f ? max : min + rest;
			return rest == 0.0f ? min : max - rest;
		}

		// back and forth between both ends
		const float rest = std::fmod( std::fabs( value - min ), range * 2.0f );
		return min + ( rest <= range ? rest : range * 2.0f - rest );
	}

	// false if there is no result, for example for 1 / 0
	inline bool Transform( float &value, int mode )
	{
		const float degrees = 180.0f / 3.14159265358979f;
		const float ratio = std::clamp( value, -1.0f, 1.0f );
		switch( mode )
		{
		case TRANSFORM_REVERSED: value = 1.0f - value; break;
		case TRANSFORM_NEGATIVE: value = -value; break;
		case TRANSFORM_RECIPROCAL: value = 1.0f / value; break;
		case TRANSFORM_SQUARE: value = value * value; break;
		case TRANSFORM_INVERSE_SQUARE: value = 1.0f / ( value * value ); break;
		case TRANSFORM_SQUARE_ROOT: value = std::sqrt( value ); break;
		case TRANSFORM_COS: value = std::cos( value / degrees ); break;
		case TRANSFORM_SIN: value = std::sin( value / degrees ); break;
		case TRANSFORM_TAN: value = std::tan( value / degrees ); break;
		case TRANSFORM_ACOS: value = std::acos( ratio ) * degrees; break;
		case TRANSFORM_ASIN: value = std::asin( ratio ) * degrees; break;
		case TRANSFORM_ATAN: value = std::atan( value ) * degrees; break;
		}
		return std::isfinite( value );
	}

	inline bool Operate( float &value, float operand, int operation )
	{
		switch( operation )
		{
		case OP_ADD: value += operand; break;
		case OP_SUBTRACT: value -= operand; break;
		case OP_MULTIPLY: value *= operand; break;
		case OP_DIVIDE: value /= operand; break;
		case OP_MOD: value = std::fmod( value, operand ); break;
		case OP_MIN: value = std::min( value, operand ); break;
		case OP_MAX: value = std::max( value, operand ); break;
		default: return false;
		}
		return std::isfinite( value );
	}
}
