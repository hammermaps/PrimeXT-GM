/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
***/

#include "player_entity.h"

// Takes abilities away from the player and gives them back.
class CPlayerCapabilities : public CPointEntity
{
	DECLARE_CLASS( CPlayerCapabilities, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

private:
	enum { DISABLE = -1, NO_CHANGE = 0, ENABLE, TOGGLE, COPY_INPUT };

	int	m_iSettings[7];	// in the order of g_abilities
};

static const struct
{
	const char	*key;
	int		ability;
} g_abilities[] =
{
	{ "attack_capability", PLAYER_SUPPRESS_ATTACK },
	{ "jump_capability", PLAYER_SUPPRESS_JUMP },
	{ "duck_capability", PLAYER_SUPPRESS_DUCK },
	{ "use_capability", PLAYER_SUPPRESS_USE },
	{ "stepsound_capability", PLAYER_SUPPRESS_STEP_SOUND },
	{ "movement_capability", PLAYER_SUPPRESS_MOVEMENT },
	{ "save_capability", PLAYER_SUPPRESS_SAVE },
};

LINK_ENTITY_TO_CLASS( player_capabilities, CPlayerCapabilities );

BEGIN_DATADESC( CPlayerCapabilities )
	DEFINE_AUTO_ARRAY( m_iSettings, FIELD_INTEGER ),
END_DATADESC()

void CPlayerCapabilities::KeyValue( KeyValueData *pkvd )
{
	static_assert( ARRAYSIZE( g_abilities ) == ARRAYSIZE( m_iSettings ), "one setting for each ability" );
	for( size_t i = 0; i < ARRAYSIZE( g_abilities ); i++ )
	{
		if( ReadKey( pkvd, g_abilities[i].key, m_iSettings[i] ))
			return;
	}
	BaseClass::KeyValue( pkvd );
}

void CPlayerCapabilities::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBasePlayer *pPlayer = UTIL_TargetPlayer( pActivator );
	if( !pPlayer )
		return;

	int suppressed = pPlayer->m_iSuppressed;
	for( size_t i = 0; i < ARRAYSIZE( g_abilities ); i++ )
	{
		int setting = m_iSettings[i];
		if( setting == COPY_INPUT )
			setting = useType == USE_OFF ? DISABLE : useType == USE_ON ? ENABLE : TOGGLE;

		switch( setting )
		{
		case DISABLE: suppressed |= g_abilities[i].ability; break;
		case ENABLE: suppressed &= ~g_abilities[i].ability; break;
		case TOGGLE: suppressed ^= g_abilities[i].ability; break;
		}
	}
	pPlayer->SetSuppressed( suppressed );
}
