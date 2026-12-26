/*
trigger_change_class.cpp - changes the relationship class of monsters
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "basemonster.h"

class CTriggerChangeClass : public CPointEntity
{
	DECLARE_CLASS( CTriggerChangeClass, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	DECLARE_DATADESC();

private:
	static void ForgetFriends( CBaseMonster *monster );

	int	m_class = 0;
};

LINK_ENTITY_TO_CLASS( trigger_change_class, CTriggerChangeClass );

BEGIN_DATADESC( CTriggerChangeClass )
	DEFINE_KEYFIELD( m_class, FIELD_INTEGER, "classify" ),
END_DATADESC()

void CTriggerChangeClass::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "classify" ))
		m_class = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

// a monster keeps its enemy until it is dead, also when it is a friend now
void CTriggerChangeClass::ForgetFriends( CBaseMonster *monster )
{
	if( monster->m_hEnemy != NULL && monster->IRelationship( monster->m_hEnemy ) <= R_NO )
		monster->m_hEnemy = NULL;
	for( EHANDLE &enemy : monster->m_hOldEnemy )
	{
		if( enemy != NULL && monster->IRelationship( enemy ) <= R_NO )
			enemy = NULL;
	}
}

void CTriggerChangeClass::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	bool changed = false;

	for( EHANDLE &entity : UTIL_FindEntities( GetTarget(), NULL, pActivator ))
	{
		CBaseMonster *monster = entity->IsPlayer() ? NULL : entity->MyMonsterPointer();
		if( !monster )
			continue;
		monster->m_iClass = useType == USE_OFF ? 0 : m_class;
		changed = true;
	}
	if( !changed )
		return;

	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *edict = INDEXENT( i );
		if( !edict || edict->free || !edict->pvPrivateData || !FBitSet( edict->v.flags, FL_MONSTER ))
			continue;
		CBaseEntity *entity = CBaseEntity::Instance( edict );
		if( CBaseMonster *monster = entity ? entity->MyMonsterPointer() : NULL )
			ForgetFriends( monster );
	}
}
