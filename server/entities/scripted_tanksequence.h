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
// Takes control of a func_tank: turns it, fires and gives it back

#pragma once
#include "cbase.h"

class CBaseTank;

class CTankSequence : public CBaseDelay
{
	DECLARE_CLASS( CTankSequence, CBaseDelay );
public:
	enum { TURN_NO, TURN_ANGLE, TURN_FACE, TURN_ENEMY };

	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	STATE GetState( void ) { return m_hTank != NULL ? STATE_ON : STATE_OFF; }

	int TurnsTo( void ) const { return m_iTurn; }
	void FacingNotify( void );
	void DeadEnemyNotify( void );

	void EndThink( void );
	void TimeOutThink( void );

	DECLARE_DATADESC();

private:
	enum { SHOOT_NO, SHOOT_ONCE, SHOOT_ALWAYS, SHOOT_FACING };
	enum { UNTIL_NONE, UNTIL_FACING, UNTIL_DEATH };
	enum { CHANGE_NO, CHANGE_ON, CHANGE_OFF, CHANGE_TOGGLE };

	static bool Changed( int change, bool current );
	CBaseTank *Tank( void ) { return (CBaseTank *)(CBaseEntity *)m_hTank; }
	CBaseEntity *FindEnemy( CBaseTank *tank );
	void Start( CBaseTank *tank );
	void Stop( void );

	string_t	m_iszEntity;
	string_t	m_iszEnemy;
	int	m_iUntil;
	int	m_iTurn;
	int	m_iShoot;
	int	m_iActive;
	int	m_iControllable;
	int	m_iLaserSpot;
	float	m_flDuration;
	EHANDLE	m_hTank;
};
