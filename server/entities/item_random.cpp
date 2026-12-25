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

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "key_reader.h"

#define MAX_RANDOM_ITEMS		16
#define SF_ITEM_RANDOM_PREDETERMINED	BIT( 6 )	// the same result after loading a saved game

// Creates one of several items. The keys are class names, the values say how likely they are.
class CItemRandom : public CPointEntity
{
	DECLARE_CLASS( CItemRandom, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd );
	void Precache( void );
	void Spawn( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	DECLARE_DATADESC();

protected:
	void CreateItem( const Vector &origin, const Vector &angles, string_t target );

private:
	static bool IsNothing( const char *name ) { return FStrEq( name, "info_null" ) || FStrEq( name, "null" ); }

	string_t	m_iszItems[MAX_RANDOM_ITEMS];
	float	m_flProbabilities[MAX_RANDOM_ITEMS];
	int	m_iItems;
	float	m_flChoice;	// 0 to 1, for the predetermined result
};

LINK_ENTITY_TO_CLASS( item_random, CItemRandom );

BEGIN_DATADESC( CItemRandom )
	DEFINE_AUTO_ARRAY( m_iszItems, FIELD_STRING ),
	DEFINE_AUTO_ARRAY( m_flProbabilities, FIELD_FLOAT ),
	DEFINE_FIELD( m_iItems, FIELD_INTEGER ),
	DEFINE_FIELD( m_flChoice, FIELD_FLOAT ),
END_DATADESC()

void CItemRandom::KeyValue( KeyValueData *pkvd )
{
	const char *name = pkvd->szKeyName;
	if( !IsNothing( name ) && Q_strncmp( name, "item_", 5 ) && Q_strncmp( name, "weapon_", 7 ) && Q_strncmp( name, "ammo_", 5 ))
	{
		BaseClass::KeyValue( pkvd );
		return;
	}
	pkvd->fHandled = TRUE;
	const float probability = Q_atof( pkvd->szValue );
	if( probability <= 0.0f )
		return;
	if( m_iItems == MAX_RANDOM_ITEMS )
	{
		ALERT( at_warning, "%s \"%s\": at most %d items\n", GetClassname(), GetTargetname(), MAX_RANDOM_ITEMS );
		return;
	}
	m_iszItems[m_iItems] = ALLOC_STRING( name );
	m_flProbabilities[m_iItems++] = probability;
}

void CItemRandom::Precache( void )
{
	for( int i = 0; i < m_iItems; i++ )
	{
		if( !IsNothing( STRING( m_iszItems[i] )))
			UTIL_PrecacheOther( STRING( m_iszItems[i] ));
	}
}

void CItemRandom::Spawn( void )
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->effects = EF_NODRAW;
	m_flChoice = RANDOM_FLOAT( 0.0f, 1.0f );

	if( FClassnameIs( pev, "item_random" ) && FStringNull( pev->targetname ))
	{
		CreateItem( GetAbsOrigin(), GetAbsAngles(), pev->target );
		UTIL_Remove( this );
	}
}

void CItemRandom::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CreateItem( GetAbsOrigin(), GetAbsAngles(), pev->target );
	UTIL_Remove( this );
}

void CItemRandom::CreateItem( const Vector &origin, const Vector &angles, string_t target )
{
	float sum = 0.0f;
	for( int i = 0; i < m_iItems; i++ )
		sum += m_flProbabilities[i];
	if( sum <= 0.0f )
		return;

	float choice = RANDOM_FLOAT( 0.0f, sum );
	if( FBitSet( pev->spawnflags, SF_ITEM_RANDOM_PREDETERMINED ))
	{
		choice = m_flChoice * sum;
		m_flChoice = RANDOM_FLOAT( 0.0f, 1.0f );
	}

	int index = 0;
	while( index < m_iItems - 1 && choice >= m_flProbabilities[index] )
		choice -= m_flProbabilities[index++];
	const char *name = STRING( m_iszItems[index] );
	if( IsNothing( name ))
		return;

	CBaseEntity *pItem = CBaseEntity::Create( const_cast<char *>( name ), origin, angles );
	if( pItem )
		pItem->pev->target = target;
	else
		ALERT( at_error, "%s \"%s\": there is no entity \"%s\"\n", GetClassname(), GetTargetname(), name );
}

// The list for many places: each one that fires it gets an item.
class CInfoItemRandom : public CItemRandom
{
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		if( !pActivator )
			return;
		const bool isBrush = pActivator->IsBSPModel() != FALSE;
		CreateItem( isBrush ? pActivator->Center() : pActivator->GetAbsOrigin(), pActivator->GetAbsAngles(), isBrush ? iStringNull : pActivator->pev->target );
	}
};

LINK_ENTITY_TO_CLASS( info_item_random, CInfoItemRandom );

class CItemRandomProxy : public CPointEntity
{
	DECLARE_CLASS( CItemRandomProxy, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd )
	{
		if( !ReadStringKey( pkvd, "template", pev->message ))
			BaseClass::KeyValue( pkvd );
	}

	void Spawn( void )
	{
		pev->solid = SOLID_NOT;
		pev->effects = EF_NODRAW;
		if( FStringNull( pev->targetname ))
		{
			SetThink( &CItemRandomProxy::CreateThink );	// the list may come later in the map
			SetNextThink( 0.1f );
		}
	}

	void CreateThink( void ) { Use( this, this, USE_TOGGLE, 0 ); }

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{
		CBaseEntity *pList = FStringNull( pev->message ) ? NULL : UTIL_FindEntityByTargetname( NULL, STRING( pev->message ));
		if( pList && FClassnameIs( pList->pev, "info_item_random" ))
			pList->Use( this, this, USE_TOGGLE, 0 );
		else
			ALERT( at_error, "%s \"%s\": there is no info_item_random \"%s\"\n", GetClassname(), GetTargetname(), STRING( pev->message ));
		UTIL_Remove( this );
	}

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( item_random_proxy, CItemRandomProxy );

BEGIN_DATADESC( CItemRandomProxy )
	DEFINE_FUNCTION( CreateThink ),
END_DATADESC()
