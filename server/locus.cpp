/*
locus.cpp - values that map logic asks from other entities: positions, directions, numbers and colors
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include <cmath>
#include <string>

namespace
{
	// entities can ask each other in a circle
	class CDepthGuard
	{
	public:
		CDepthGuard() { s_depth++; }
		~CDepthGuard() { s_depth--; }
		bool TooDeep() const { return s_depth > 32; }
	private:
		static int s_depth;
	};
	int CDepthGuard::s_depth = 0;

	void Report( CBaseEntity *asker, const char *kind, const char *text, const char *reason )
	{
		ALERT( at_error, "%s \"%s\": %s \"%s\" %s\n", asker ? asker->GetClassname() : "entity", asker ? asker->GetTargetname() : "", kind, text, reason );
	}

	// calls ask( entity ) for the entity with this name
	template<typename Ask>
	bool AskEntity( CBaseEntity *asker, CBaseEntity *locus, const char *kind, const char *text, Ask &&ask )
	{
		const CDepthGuard guard;
		if( guard.TooDeep( ))
		{
			Report( asker, kind, text, "is part of a circle" );
			return false;
		}

		CBaseEntity *entity = *text ? UTIL_FindEntityByTargetname( NULL, text, locus ) : NULL;
		if( !entity )
		{
			Report( asker, kind, text, "is no value and no entity" );
			return false;
		}
		return ask( entity );
	}

	bool ReadVectorValue( const char *text, Vector &result )
	{
		if( !locus::IsNumber( text ))
			return false;
		float values[3];
		locus::ReadRandomVector( text, values, []( float min, float max ) { return RANDOM_FLOAT( min, max ); });
		result = Vector( values[0], values[1], values[2] );
		return true;
	}
}

bool TryCalcLocus_Position( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result )
{
	return ReadVectorValue( text, result ) || AskEntity( asker, locus, "position", text,
		[&]( CBaseEntity *entity ) { return entity->CalcPosition( locus, &result ); });
}

bool TryCalcLocus_Velocity( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result )
{
	return ReadVectorValue( text, result ) || AskEntity( asker, locus, "velocity", text,
		[&]( CBaseEntity *entity ) { return entity->CalcVelocity( locus, &result ); });
}

bool TryCalcLocus_Color( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result )
{
	return ReadVectorValue( text, result ) || AskEntity( asker, locus, "color", text,
		[&]( CBaseEntity *entity ) { result = entity->pev->rendercolor; return true; });
}

bool TryCalcLocus_Vector( CBaseEntity *asker, CBaseEntity *locus, const char *text, Vector &result, int type )
{
	switch( type )
	{
	case LOCUS_POSITION: return TryCalcLocus_Position( asker, locus, text, result );
	case LOCUS_COLOR: return TryCalcLocus_Color( asker, locus, text, result );
	default: return TryCalcLocus_Velocity( asker, locus, text, result );
	}
}

static bool CalcSingleRatio( CBaseEntity *asker, CBaseEntity *locus, const char *text, float &result )
{
	if( locus::IsNumber( text ))
	{
		result = Q_atof( text );
		return true;
	}
	return AskEntity( asker, locus, "number", text, [&]( CBaseEntity *entity ) { return entity->CalcRatio( locus, &result ); });
}

bool TryCalcLocus_Ratio( CBaseEntity *asker, CBaseEntity *locus, const char *text, float &result )
{
	const char *separator = locus::RangeSeparator( text );
	if( !separator )
		return CalcSingleRatio( asker, locus, text, result );

	float min, max;
	const std::string first( text, separator - text );
	if( !CalcSingleRatio( asker, locus, first.c_str(), min ) || !CalcSingleRatio( asker, locus, separator + 2, max ))
		return false;
	result = RANDOM_FLOAT( Q_min( min, max ), Q_max( min, max ));
	return true;
}

bool Locus_Clamp( CBaseEntity *asker, CBaseEntity *locus, float &value, string_t min, string_t max, int policy )
{
	float low = 0.0f, high = 0.0f;
	if( !FStringNull( min ) && !TryCalcLocus_Ratio( asker, locus, STRING( min ), low ))
		return false;
	if( !FStringNull( max ) && !TryCalcLocus_Ratio( asker, locus, STRING( max ), high ))
		return false;

	if( !FStringNull( min ) && !FStringNull( max ))
		value = locus::Clamp( value, low, high, policy );
	else if( !FStringNull( min ))
		value = Q_max( value, low );
	else if( !FStringNull( max ))
		value = Q_min( value, high );
	return true;
}

bool Locus_Attachment( CBaseEntity *asker, CBaseEntity *entity, int number, Vector &origin, Vector &angles )
{
	if( UTIL_GetModelType( entity->pev->modelindex ) != mod_studio )
	{
		Report( asker, "entity", entity->GetDebugName(), "has no model with attachments" );
		return false;
	}
	GET_ATTACHMENT( entity->edict(), number, origin, angles );
	return true;
}
