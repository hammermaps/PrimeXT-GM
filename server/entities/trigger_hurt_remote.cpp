/*
trigger_hurt_remote.cpp - hurts or heals entities by name or class at any distance
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"

#define SF_HURT_KILL		BIT( 0 )
#define SF_HURT_CONSTANT		BIT( 1 )
#define SF_HURT_START_ON		BIT( 2 )
#define SF_HURT_ARMOR		BIT( 3 )
#define SF_HURT_CORPSES		BIT( 4 )
#define SF_HURT_IGNORE_ARMOR		BIT( 8 )
#define SF_HURT_NO_PUNCH		BIT( 9 )

class CTriggerHurtRemote : public CPointEntity
{
	DECLARE_CLASS( CTriggerHurtRemote, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Spawn( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	STATE GetState( void ) override { return m_active ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	void HurtThink( void );
	void SetActive( bool active );
	void HurtAll( void );
	void Hurt( CBaseEntity *entity );

	EHANDLE	m_hActivator;
	BOOL	m_active = FALSE;

	string_t	m_targetClass = 0;
	float	m_delay = 0.0f;
	int	m_damageType = 0;
	int	m_gibPolicy = 0;
	float	m_minHealth = 0.0f;
	float	m_armorDamage = 0.0f;
};

LINK_ENTITY_TO_CLASS( trigger_hurt_remote, CTriggerHurtRemote );

BEGIN_DATADESC( CTriggerHurtRemote )
	DEFINE_KEYFIELD( m_targetClass, FIELD_STRING, "targetclass" ),
	DEFINE_KEYFIELD( m_delay, FIELD_FLOAT, "delay" ),
	DEFINE_KEYFIELD( m_damageType, FIELD_INTEGER, "damagetype" ),
	DEFINE_KEYFIELD( m_gibPolicy, FIELD_INTEGER, "gib_policy" ),
	DEFINE_KEYFIELD( m_minHealth, FIELD_FLOAT, "min_health" ),
	DEFINE_KEYFIELD( m_armorDamage, FIELD_FLOAT, "armordmg" ),
	DEFINE_FIELD( m_hActivator, FIELD_EHANDLE ),
	DEFINE_FIELD( m_active, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( HurtThink ),
END_DATADESC()

void CTriggerHurtRemote::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "targetclass" ))
		m_targetClass = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "delay" ))
		m_delay = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "damagetype" ))
		m_damageType = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "gib_policy" ))
		m_gibPolicy = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "min_health" ))
		m_minHealth = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "armordmg" ))
		m_armorDamage = Q_atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CTriggerHurtRemote::Spawn( void )
{
	BaseClass::Spawn();
	if( FBitSet( pev->spawnflags, SF_HURT_CONSTANT ) && FBitSet( pev->spawnflags, SF_HURT_START_ON ))
		SetActive( true );
}

void CTriggerHurtRemote::SetActive( bool active )
{
	m_active = active;
	if( active )
	{
		SetThink( &CTriggerHurtRemote::HurtThink );
		SetNextThink( 0.1f );
	}
	else
	{
		SetThink( NULL );
		DontThink();
	}
}

void CTriggerHurtRemote::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !FBitSet( pev->spawnflags, SF_HURT_CONSTANT ))
	{
		m_hActivator = pActivator;
		if( useType != USE_OFF )
			HurtAll();
	}
	else if( ShouldToggle( useType, m_active ))
	{
		m_hActivator = m_active ? NULL : pActivator;
		SetActive( !m_active );
	}
}

void CTriggerHurtRemote::HurtThink( void )
{
	SetNextThink( m_delay > 0.0f ? m_delay : 0.1f );
	HurtAll();
}

void CTriggerHurtRemote::HurtAll( void )
{
	for( const std::vector<EHANDLE> &list : { UTIL_FindEntities( GetTarget(), NULL, m_hActivator ), UTIL_FindEntities( NULL, STRING( m_targetClass )) })
	{
		for( EHANDLE entity : list )
		{
			if( entity != NULL )
				Hurt( entity );
		}
	}
}

void CTriggerHurtRemote::Hurt( CBaseEntity *entity )
{
	if( !entity->IsAlive() && !FBitSet( pev->spawnflags, SF_HURT_CORPSES ))
		return;

	CBasePlayer *player = entity->IsPlayer() ? (CBasePlayer *)entity : NULL;
	const bool all = FBitSet( pev->spawnflags, SF_HURT_KILL );

	if( player && FBitSet( pev->spawnflags, SF_HURT_ARMOR ))
	{
		if( m_armorDamage < 0.0f )
			player->TakeArmor( -m_armorDamage );
		else
			player->pev->armorvalue = Q_max( player->pev->armorvalue - m_armorDamage, 0.0f );
	}

	if( pev->dmg < 0.0f )
	{
		entity->TakeHealth( all ? Q_max( entity->pev->max_health - entity->pev->health, 0.0f ) : -pev->dmg, DMG_GENERIC );
		return;
	}

	entvars_t *attacker = m_hActivator != NULL ? m_hActivator->pev : pev;
	const float armor = entity->pev->armorvalue;
	const Vector punch = entity->pev->punchangle, velocity = entity->GetAbsVelocity();
	const bool ignoreArmor = player && ( all || FBitSet( pev->spawnflags, SF_HURT_IGNORE_ARMOR ));

	if( ignoreArmor )
		player->pev->armorvalue = 0.0f;

	if( all && m_minHealth <= 0.0f && entity->IsAlive( ))
		UTIL_KillEntity( entity, entity->pev, attacker, player == NULL );
	else
	{
		float damage = all ? Q_max( entity->pev->health, 1.0f ) : pev->dmg;
		if( m_minHealth > 0.0f )
		{
			const float limit = entity->pev->health - m_minHealth;
			damage = Q_min( damage, player ? player->GetDamageForHealth( limit, m_damageType ) : limit );
		}
		if( damage > 0.0f )
			entity->TakeDamage( entity->pev, attacker, damage, m_damageType | ( m_gibPolicy == 1 ? DMG_ALWAYSGIB : m_gibPolicy == 2 ? DMG_NEVERGIB : 0 ));
	}

	if( player )
	{
		if( ignoreArmor && player->IsAlive( ))
			player->pev->armorvalue = armor;
		if( FBitSet( pev->spawnflags, SF_HURT_NO_PUNCH ))
			player->pev->punchangle = punch;
		// the damage comes from nowhere and must not move the player
		if( player->IsAlive( ))
			player->SetAbsVelocity( velocity );
	}
}
