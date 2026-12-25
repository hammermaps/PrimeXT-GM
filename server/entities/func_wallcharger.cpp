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
****/
#include "charger_type.h"
#include "key_reader.h"

#define SF_CHARGER_START_OFF	BIT( 0 )
#define SF_CHARGER_ONLY_DIRECT	BIT( 4 )

//-------------------------------------------------------------
// Wall mounted health kit and battery recharger, made of a brush
//-------------------------------------------------------------
class CWallCharger : public CBaseToggle
{
	DECLARE_CLASS( CWallCharger, CBaseToggle );
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int ObjectCaps( void );
	STATE GetState( void ) { return m_iOn == 2 ? STATE_IN_USE : m_iJuice > 0 ? STATE_ON : STATE_OFF; }
	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = m_iJuice / (float)Q_max( Capacity(), 1 ); return true; }
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return m_iJuice > 0; }

	DECLARE_DATADESC();

protected:
	virtual const charger_type_t &Type( void ) const = 0;

private:
	void Off( void );
	void Recharge( void );
	void UseByMap( USE_TYPE useType );
	int Capacity( void ) const { return pev->health > 0.0f ? (int)pev->health : Type().Capacity(); }
	void ShowEmpty( bool empty ) { pev->frame = empty != FBitSet( pev->spawnflags, SF_CHARGER_START_OFF ) ? 1 : 0; }
	void Play( const sound_script_default_t &sound, string_t custom );
	void Deny( void );
	void StopLoop( void );

	float	m_flNextCharge;
	int	m_iReactivate;	// seconds until it is full again
	int	m_iJuice;
	int	m_iOn;	// 0 = off, 1 = startup, 2 = going
	float	m_flSoundTime;
	string_t	m_iszOnFirstUse;
	string_t	m_iszOnEmpty;
	string_t	m_iszOnRecharged;
};

BEGIN_DATADESC( CWallCharger )
	DEFINE_FIELD( m_flNextCharge, FIELD_TIME ),
	DEFINE_KEYFIELD( m_iReactivate, FIELD_INTEGER, "dmdelay" ),
	DEFINE_FIELD( m_iJuice, FIELD_INTEGER ),
	DEFINE_FIELD( m_iOn, FIELD_INTEGER ),
	DEFINE_FIELD( m_flSoundTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_iszOnFirstUse, FIELD_STRING, "TriggerOnFirstUse" ),
	DEFINE_KEYFIELD( m_iszOnEmpty, FIELD_STRING, "TriggerOnEmpty" ),
	DEFINE_KEYFIELD( m_iszOnRecharged, FIELD_STRING, "TriggerOnRecharged" ),
	DEFINE_FUNCTION( Recharge ),
	DEFINE_FUNCTION( Off ),
END_DATADESC()

class CWallHealth : public CWallCharger
{
	DECLARE_CLASS( CWallHealth, CWallCharger );
	const charger_type_t &Type( void ) const override { return g_healthCharger; }
};

class CRecharge : public CWallCharger
{
	DECLARE_CLASS( CRecharge, CWallCharger );
	const charger_type_t &Type( void ) const override { return g_suitCharger; }
};

LINK_ENTITY_TO_CLASS( func_healthcharger, CWallHealth );
LINK_ENTITY_TO_CLASS( func_recharge, CRecharge );

void CWallCharger::KeyValue( KeyValueData *pkvd )
{
	if( ReadKey( pkvd, "dmdelay", m_iReactivate )
		|| ReadStringKey( pkvd, "TriggerOnFirstUse", m_iszOnFirstUse )
		|| ReadStringKey( pkvd, "TriggerOnEmpty", m_iszOnEmpty )
		|| ReadStringKey( pkvd, "TriggerOnRecharged", m_iszOnRecharged )
		|| ReadKey( pkvd, "CustomJuice", pev->health ) || ReadKey( pkvd, "capacity", pev->health )
		|| ReadStringKey( pkvd, "CustomLoopSound", pev->noise )
		|| ReadStringKey( pkvd, "CustomDeniedSound", pev->noise1 )
		|| ReadStringKey( pkvd, "CustomStartSound", pev->noise2 )
		|| ReadStringKey( pkvd, "CustomRechargeSound", pev->noise3 ))
		return;
	BaseClass::KeyValue( pkvd );
}

int CWallCharger::ObjectCaps( void )
{
	return (( BaseClass::ObjectCaps() | FCAP_CONTINUOUS_USE ) & ~FCAP_ACROSS_TRANSITION )
		| ( FBitSet( pev->spawnflags, SF_CHARGER_ONLY_DIRECT ) ? FCAP_ONLYDIRECT_USE : 0 );
}

void CWallCharger::Spawn( void )
{
	Precache();
	pev->solid = SOLID_BSP;
	pev->movetype = MOVETYPE_PUSH;
	SET_MODEL( edict(), GetModel( ));
	m_iJuice = FBitSet( pev->spawnflags, SF_CHARGER_START_OFF ) ? 0 : Capacity();
	ShowEmpty( FBitSet( pev->spawnflags, SF_CHARGER_START_OFF ));
}

void CWallCharger::Precache( void )
{
	Type().Precache();
	for( string_t sound : { pev->noise, pev->noise1, pev->noise2, pev->noise3 } )
	{
		if( !FStringNull( sound ))
			PRECACHE_SOUND( (char *)STRING( sound ));
	}
}

void CWallCharger::Play( const sound_script_default_t &sound, string_t custom )
{
	sound_modifier_t modifier;
	if( !FStringNull( custom ))
		modifier.wave = STRING( custom );
	EmitSoundScript( sound.name, modifier );
}

void CWallCharger::StopLoop( void )
{
	if( m_iOn > 1 )
		StopSoundScript( Type().loop.name, FStringNull( pev->noise ) ? nullptr : STRING( pev->noise ));
	m_iOn = 0;
}

void CWallCharger::Deny( void )
{
	if( m_flSoundTime > gpGlobals->time )
		return;
	m_flSoundTime = gpGlobals->time + 0.62f;
	Play( Type().deny, pev->noise1 );
}

// a button or another entity switches it on and off
void CWallCharger::UseByMap( USE_TYPE useType )
{
	if( useType != USE_ON && useType != USE_OFF && useType != USE_TOGGLE )
		return;
	const bool on = useType == USE_TOGGLE ? m_iJuice <= 0 : useType == USE_ON;
	if( on && m_iJuice <= 0 )
	{
		Recharge();
	}
	else if( !on && m_iJuice > 0 )
	{
		Play( Type().deny, pev->noise1 );
		m_iJuice = 0;
		ShowEmpty( true );
		Off();
	}
}

void CWallCharger::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator || !pActivator->IsPlayer() || useType != USE_SET )	// the use key sends USE_SET
	{
		UseByMap( useType );
		return;
	}

	CBasePlayer *pPlayer = (CBasePlayer *)pActivator;
	if( m_iJuice <= 0 || !Type().IsAllowed( pPlayer ))
	{
		Deny();
		return;
	}

	SetNextThink( 0.25 );
	SetThink( &CWallCharger::Off );

	if( m_flNextCharge >= gpGlobals->time )
		return;
	m_flNextCharge = gpGlobals->time + 0.1f;

	const int given = Type().Charge( pPlayer, m_iJuice );
	if( !given )
	{
		StopLoop();
		Deny();
		return;
	}

	if( !m_iOn )
	{
		m_iOn = 1;
		Play( Type().start, pev->noise2 );
		m_flSoundTime = gpGlobals->time + 0.56f;
	}
	else if( m_iOn == 1 && m_flSoundTime <= gpGlobals->time )
	{
		m_iOn = 2;
		Play( Type().loop, pev->noise );
	}

	m_iJuice -= given;
	if( !FStringNull( m_iszOnFirstUse ))
	{
		const string_t target = m_iszOnFirstUse;
		m_iszOnFirstUse = NULL_STRING;
		UTIL_FireTargets( target, pPlayer, this, USE_TOGGLE );
	}
	if( m_iJuice <= 0 )
	{
		ShowEmpty( true );
		Off();
		if( !FStringNull( m_iszOnEmpty ))
			UTIL_FireTargets( m_iszOnEmpty, pPlayer, this, USE_TOGGLE );
	}
}

void CWallCharger::Recharge( void )
{
	Play( Type().recharge, pev->noise3 );
	m_iJuice = Capacity();
	ShowEmpty( false );
	SetThink( &CBaseEntity::SUB_DoNothing );
	if( !FStringNull( m_iszOnRecharged ))
		UTIL_FireTargets( m_iszOnRecharged, this, this, USE_TOGGLE );
}

void CWallCharger::Off( void )
{
	StopLoop();
	SetThink( &CBaseEntity::SUB_DoNothing );
	if( m_iJuice <= 0 && ( m_iReactivate = Type().RechargeTime( )) > 0 )
	{
		SetNextThink( m_iReactivate );
		SetThink( &CWallCharger::Recharge );
	}
}
