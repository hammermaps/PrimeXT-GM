/*
env_warpball_templated.cpp - teleport effect of templates/warpball.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "env_warpball.h"
#include "key_reader.h"
#include "locus.h"
#include "warpball.h"

class CEnvWarpBallTemplated : public CEnvWarpBall
{
	DECLARE_CLASS( CEnvWarpBallTemplated, CEnvWarpBall );
public:
	void Precache( void ) override
	{
		if( const warpball_t *warpball = Find( ))
			Warpballs_Precache( *warpball );
		else
			ALERT( at_error, "%s \"%s\": there is no template \"%s\" in templates/warpball.json\n", GetClassname(), GetTargetname(), STRING( m_iszWarpball ));
	}
	void KeyValue( KeyValueData *pkvd ) override
	{
		if( !ReadStringKey( pkvd, "warpball_template", m_iszWarpball ) && !ReadStringKey( pkvd, "simulated_classname", m_iszSimulatedClass ))
			BaseClass::KeyValue( pkvd );
	}
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		const warpball_t *warpball = Find();
		if( !warpball || !TryCalcLocus_Place( this, pActivator, pev->message, vecOrigin ))
			return;
		Warpballs_Play( *warpball, vecOrigin, this );
		pev->nextthink = gpGlobals->time + pev->frags;	// fires the target
	}

	DECLARE_DATADESC();

private:
	const warpball_t *Find( void ) const { return Warpballs_Find( m_iszWarpball, FStringNull( m_iszSimulatedClass ) ? NULL : STRING( m_iszSimulatedClass )); }

	string_t	m_iszWarpball = iStringNull;
	string_t	m_iszSimulatedClass = iStringNull;
};

LINK_ENTITY_TO_CLASS( env_warpball_templated, CEnvWarpBallTemplated );

BEGIN_DATADESC( CEnvWarpBallTemplated )
	DEFINE_KEYFIELD( m_iszWarpball, FIELD_STRING, "warpball_template" ),
	DEFINE_KEYFIELD( m_iszSimulatedClass, FIELD_STRING, "simulated_classname" ),
	DEFINE_FIELD( vecOrigin, FIELD_POSITION_VECTOR ),
END_DATADESC()
