/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/

//=========================================================
// Gargantua
//=========================================================

#pragma once

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"nodes.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"customentity.h"
#include	"weapons.h"
#include	"effects.h"
#include	"decals.h"
#include	"env_explosion.h"
#include	"func_break.h"

class CSmoker : public CBaseEntity
{
	DECLARE_CLASS( CSmoker, CBaseEntity );
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	int ObjectCaps( void ) { return BaseClass::ObjectCaps() | FCAP_SET_MOVEDIR; }
	STATE GetState( void ) { return pev->nextthink > 0.0f ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	bool GetPlace( Vector &origin, Vector &direction, bool &directed );

	string_t	m_iszPosition;	// map values, see locus.h
	string_t	m_iszDirection;
	EHANDLE	m_hActivator;
	float	m_flScaleSpeed;	// growth for each second, relative to the start
	int	m_iScaleUnit;	// 1 = scale is a factor, 0 = tenths
	int	m_iSprite;
	bool	m_bCounting;
	float	m_flTotal;
};