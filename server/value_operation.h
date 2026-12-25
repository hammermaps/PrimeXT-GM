/*
value_operation.h - comparing and changing values in map logic, independent of the engine
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>

namespace logic
{
	// values of the key testtype
	enum { TEST_EQUAL = 0, TEST_GREATER_EQUAL, TEST_GREATER, TEST_LESS_EQUAL, TEST_LESS, TEST_NOT_EQUAL };

	template<typename T>
	inline bool Compare( T a, T b, int test )
	{
		switch( test )
		{
		case TEST_EQUAL: return a == b;
		case TEST_GREATER_EQUAL: return a >= b;
		case TEST_GREATER: return a > b;
		case TEST_LESS_EQUAL: return a <= b;
		case TEST_LESS: return a < b;
		case TEST_NOT_EQUAL: return a != b;
		default: return false;
		}
	}

	// values of the key m_iszValueType, the same as in Sven Co-op and halflife-featureful
	enum
	{
		VALUE_REPLACE = 0, VALUE_ADD, VALUE_MUL, VALUE_SUB, VALUE_DIV, VALUE_AND, VALUE_OR,
		VALUE_APPEND = 11, VALUE_MOD, VALUE_XOR, VALUE_CLEAR_BITS = 15, VALUE_POW,
		VALUE_MIN = 30, VALUE_MAX,
	};

	// all operations return false if there is no result
	inline bool Change( float &value, float operand, int operation )
	{
		float result = value;

		switch( operation )
		{
		case VALUE_REPLACE: result = operand; break;
		case VALUE_ADD: result += operand; break;
		case VALUE_SUB: result -= operand; break;
		case VALUE_MUL: result *= operand; break;
		case VALUE_DIV: result /= operand; break;
		case VALUE_MOD: result = std::fmod( result, operand ); break;
		case VALUE_POW: result = std::pow( result, operand ); break;
		case VALUE_MIN: result = std::min( result, operand ); break;
		case VALUE_MAX: result = std::max( result, operand ); break;
		default: return false;
		}

		if( !std::isfinite( result ))
			return false;
		value = result;
		return true;
	}

	inline bool Change( int &value, int operand, int operation )
	{
		int64_t result = value;

		switch( operation )
		{
		case VALUE_REPLACE: result = operand; break;
		case VALUE_ADD: result += operand; break;
		case VALUE_SUB: result -= operand; break;
		case VALUE_MUL: result *= operand; break;
		case VALUE_DIV: if( !operand ) return false; result /= operand; break;
		case VALUE_MOD: if( !operand ) return false; result %= operand; break;
		case VALUE_AND: result &= operand; break;
		case VALUE_OR: result |= operand; break;
		case VALUE_XOR: result ^= operand; break;
		case VALUE_CLEAR_BITS: result &= ~(int64_t)operand; break;
		case VALUE_MIN: result = std::min( value, operand ); break;
		case VALUE_MAX: result = std::max( value, operand ); break;
		case VALUE_POW:
		{
			const double power = std::pow( (double)value, (double)operand );
			if( !( std::fabs( power ) <= INT_MAX ))
				return false;
			result = (int64_t)power;
			break;
		}
		default: return false;
		}

		if( result < INT_MIN || result > INT_MAX )
			return false;
		value = (int)result;
		return true;
	}

	inline int ToInteger( float value )
	{
		if( !( std::fabs( value ) < 2147483648.0f ))
			return value > 0.0f ? INT_MAX : value < 0.0f ? INT_MIN : 0;
		return (int)value;
	}

	// random numbers that are the same again after loading a saved game, the seed is saved
	inline float ScheduledRandom( int &seed, float low, float high )
	{
		const uint32_t next = (uint32_t)seed * 1664525u + 1013904223u;
		seed = (int)next;
		return low + ( high - low ) * (( next >> 8 ) / 16777216.0f );
	}

	inline int ScheduledRandom( int &seed, int low, int high )
	{
		return std::min( high, low + (int)ScheduledRandom( seed, 0.0f, (float)( high - low + 1 )));
	}
}
