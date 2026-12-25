/*
env_soundmark.cpp - tells monsters about a sound or a smell
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "soundent.h"

#define SF_SOUNDMARK_FIREONCE	BIT( 0 )

class CEnvSoundMark : public CPointEntity
{
	DECLARE_CLASS( CEnvSoundMark, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	DECLARE_DATADESC();

private:
	int			m_type = 0;
	int			m_radius = 0;
	float		m_duration = 0.0f;
	string_t	m_position = 0;	// entity or coordinates
};

LINK_ENTITY_TO_CLASS( env_soundmark, CEnvSoundMark );

BEGIN_DATADESC( CEnvSoundMark )
	DEFINE_KEYFIELD( m_type, FIELD_INTEGER, "type" ),
	DEFINE_KEYFIELD( m_radius, FIELD_INTEGER, "radius" ),
	DEFINE_KEYFIELD( m_duration, FIELD_FLOAT, "duration" ),
	DEFINE_KEYFIELD( m_position, FIELD_STRING, "position" ),
END_DATADESC()

void CEnvSoundMark::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "type" ))
		m_type = atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "radius" ))
		m_radius = atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "duration" ))
		m_duration = atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "position" ))
		m_position = ALLOC_STRING( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CEnvSoundMark::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	Vector position = GetAbsOrigin();
	if( !FStringNull( m_position ))
	{
		const char *text = STRING( m_position );
		if( CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, text, pActivator ))
			position = target->Center();
		else if( sscanf( text, "%f %f %f", &position.x, &position.y, &position.z ) != 3 )
		{
			ALERT( at_warning, "env_soundmark \"%s\": no entity \"%s\"\n", GetTargetname(), text );
			return;
		}
	}

	CSoundEnt::InsertSound( m_type ? m_type : bits_SOUND_DANGER, position, m_radius > 0 ? m_radius : 384, m_duration > 0.0f ? m_duration : 0.3f );
	if( FBitSet( pev->spawnflags, SF_SOUNDMARK_FIREONCE ))
		UTIL_Remove( this );
}
