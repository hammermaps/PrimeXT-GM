/*
trigger_changevalue.cpp - changes a key of other entities
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"
#include "saverestore.h"
#include "value_operation.h"

#define SF_CHANGEVALUE_NO_X	BIT( 0 )	// the next bits are Y and Z

class CTriggerChangeValue : public CPointEntity
{
	DECLARE_CLASS( CTriggerChangeValue, CPointEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	enum { SOURCE_TEXT = 0, SOURCE_NUMBER, SOURCE_POSITION, SOURCE_VELOCITY };

	struct source_t
	{
		char	text[1024];
		Vector	vector;
		float	number;
		int	integer;
	};

	bool GetSource( CBaseEntity *activator, source_t &source );
	void Change( CBaseEntity *entity, const source_t &source );

	string_t	m_key = 0;
	string_t	m_value = 0;
	int	m_operation = 0;
};

LINK_ENTITY_TO_CLASS( trigger_changevalue, CTriggerChangeValue );

BEGIN_DATADESC( CTriggerChangeValue )
	DEFINE_KEYFIELD( m_key, FIELD_STRING, "m_iszValueName" ),
	DEFINE_KEYFIELD( m_value, FIELD_STRING, "m_iszNewValue" ),
	DEFINE_KEYFIELD( m_operation, FIELD_INTEGER, "m_iszValueType" ),
END_DATADESC()

void CTriggerChangeValue::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "m_iszValueName" ))
		m_key = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszNewValue" ))
		m_value = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszValueType" ))
		m_operation = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "value_type" ))
		pev->impulse = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerChangeValue::Spawn( void )
{
	Precache();
	BaseClass::Spawn();
	if( FStringNull( m_key ))
		ALERT( at_error, "trigger_changevalue \"%s\" has no key\n", GetTargetname( ));
}

void CTriggerChangeValue::Precache( void )
{
	if( FStrEq( STRING( m_key ), "model" ) && !FStringNull( m_value ) && STRING( m_value )[0] != '*' )
		PRECACHE_MODEL( STRING( m_value ));
}

bool CTriggerChangeValue::GetSource( CBaseEntity *activator, source_t &source )
{
	const char *text = STRING( m_value );

	switch( pev->impulse )
	{
	case SOURCE_NUMBER:
		if( !TryCalcLocus_Ratio( this, activator, text, source.number ))
			return false;
		source.vector = Vector( source.number, source.number, source.number );
		Q_snprintf( source.text, sizeof( source.text ), "%.9g", source.number );
		break;
	case SOURCE_POSITION:
	case SOURCE_VELOCITY:
		if( !( pev->impulse == SOURCE_POSITION ? TryCalcLocus_Position( this, activator, text, source.vector ) : TryCalcLocus_Velocity( this, activator, text, source.vector )))
			return false;
		source.number = source.vector.x;
		Q_snprintf( source.text, sizeof( source.text ), "%.9g %.9g %.9g", source.vector.x, source.vector.y, source.vector.z );
		break;
	default:
		Q_strncpy( source.text, text, sizeof( source.text ));
		source.number = Q_atof( text );
		source.vector = g_vecZero;
		if( sscanf( text, "%f %f %f", &source.vector.x, &source.vector.y, &source.vector.z ) < 2 )
			source.vector = Vector( source.number, source.number, source.number );
		// not over float, which would change big numbers
		source.integer = Q_atoi( text );
		return true;
	}

	source.integer = logic::ToInteger( source.number );
	return true;
}

void CTriggerChangeValue::Change( CBaseEntity *entity, const source_t &source )
{
	char key[256], value[1024];
	Q_strncpy( key, STRING( m_key ), sizeof( key ));
	Q_strncpy( value, source.text, sizeof( value ));

	const TYPEDESCRIPTION *field = UTIL_FindEntvarsField( key );
	const void *data = field ? (const byte *)entity->pev + field->fieldOffset : NULL;
	bool success = true;
	Vector vector = g_vecZero;

	switch( field ? field->fieldType : FIELD_VOID )
	{
	case FIELD_FLOAT:
	case FIELD_TIME:
	{
		float number = *(const float *)data;
		success = logic::Change( number, source.number, m_operation );
		Q_snprintf( value, sizeof( value ), "%.9g", number );
		break;
	}
	case FIELD_INTEGER:
	{
		int number = *(const int *)data;
		success = logic::Change( number, source.integer, m_operation );
		Q_snprintf( value, sizeof( value ), "%d", number );
		break;
	}
	case FIELD_VECTOR:
	case FIELD_POSITION_VECTOR:
	{
		vector = *(const Vector *)data;
		for( int i = 0; i < 3; i++ )
		{
			if( !FBitSet( pev->spawnflags, SF_CHANGEVALUE_NO_X << i ))
				success = logic::Change( vector[i], source.vector[i], m_operation ) && success;
		}
		Q_snprintf( value, sizeof( value ), "%.9g %.9g %.9g", vector.x, vector.y, vector.z );
		break;
	}
	case FIELD_STRING:
	case FIELD_MODELNAME:
	case FIELD_SOUNDNAME:
		if( m_operation == logic::VALUE_APPEND )
			Q_snprintf( value, sizeof( value ), "%s%s", STRING( *(const string_t *)data ), source.text );
		else
			success = m_operation == logic::VALUE_REPLACE;
		break;
	default:
		// only the entity knows this key, its old value cannot be read
		success = m_operation == logic::VALUE_REPLACE;
		break;
	}

	if( !success )
	{
		ALERT( at_error, "trigger_changevalue \"%s\": operation %d with \"%s\" has no result for the key \"%s\" of %s\n",
			GetTargetname(), m_operation, source.text, key, entity->GetClassname( ));
		return;
	}

	if( FStrEq( key, "model" ))
	{
		// keep the size of the entity
		const Vector mins = entity->pev->mins, maxs = entity->pev->maxs;
		SET_MODEL( entity->edict(), STRING( ALLOC_STRING( value )));
		if( value[0] != '*' )
			UTIL_SetSize( entity->pev, mins, maxs );
		return;
	}

	// the entity has these values in its own fields as well
	if( FStrEq( key, "origin" ))
		entity->Teleport( &vector, NULL, NULL );
	else if( FStrEq( key, "velocity" ))
		entity->SetAbsVelocity( vector );
	else if( FStrEq( key, "avelocity" ))
		entity->SetLocalAvelocity( vector );
	else
	{
		KeyValueData pair = {};
		pair.szClassName = (char *)entity->GetClassname();
		pair.szKeyName = key;
		pair.szValue = value;
		DispatchKeyValue( entity->edict(), &pair );
		if( !pair.fHandled )
			ALERT( at_error, "trigger_changevalue \"%s\": %s does not know the key \"%s\"\n", GetTargetname(), entity->GetClassname(), key );
		if( FStrEq( key, "solid" ))
			UTIL_SetOrigin( entity, entity->GetAbsOrigin( ));
	}

	ALERT( at_aiconsole, "trigger_changevalue \"%s\": the key \"%s\" of %s is \"%s\"\n", GetTargetname(), key, entity->GetClassname(), value );
}

void CTriggerChangeValue::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	source_t source;
	if( FStringNull( m_key ) || FStringNull( pev->target ) || !GetSource( pActivator, source ))
		return;

	for( CBaseEntity *entity = NULL; ( entity = UTIL_FindEntityByTargetname( entity, GetTarget(), pActivator )) != NULL; )
		Change( entity, source );

	UTIL_FireTargets( pev->message, pActivator, this, USE_TOGGLE );
}
