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

#pragma once

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "client.h"
#include "player.h"
#include "func_door.h"
#include "trains.h"
#include "mover_events.h"

// doors
#define SF_DOOR_START_OPEN			BIT( 0 )
#define SF_DOOR_ROTATE_BACKWARDS		BIT( 1 )
#define SF_DOOR_ONOFF_MODE			BIT( 2 )	// was Door don't link from quake. This feature come from Spirit. Thx Laurie
#define SF_DOOR_PASSABLE			BIT( 3 )
#define SF_DOOR_ONEWAY			BIT( 4 )
#define SF_DOOR_NO_AUTO_RETURN		BIT( 5 )
#define SF_DOOR_ROTATE_Z			BIT( 6 )
#define SF_DOOR_ROTATE_X			BIT( 7 )
#define SF_DOOR_USE_ONLY			BIT( 8 )	// door must be opened by player's use button.
#define SF_DOOR_NOMONSTERS			BIT( 9 )	// monster can't open
#define SF_DOOR_FORCETOUCHABLE		BIT( 10 )	// opens by touch even with a name or "use only"

#define SF_DOOR_SILENT			BIT( 31 )

string_t DoorStopSound( int preset );	// file for a number of the key "stopsnd"

class CBaseDoor : public CBaseToggle
{
	DECLARE_CLASS( CBaseDoor, CBaseToggle );
public:
	void	Spawn( void );
	void	Precache( void );
	void	KeyValue( KeyValueData *pkvd );
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int	GetDoorMovementGroup( CBaseDoor *pDoorList[], int listMax );
	void	Blocked( CBaseEntity *pOther );
	void	OnChangeParent( void );
	void	OnClearParent( void );
	void	Activate( void );

	virtual int ObjectCaps( void ) 
	{ 
		int caps = (BaseClass::ObjectCaps() & (~FCAP_ACROSS_TRANSITION)) | FCAP_SET_MOVEDIR;
		if( FBitSet( pev->spawnflags, SF_DOOR_USE_ONLY ))
		{
			caps |= FCAP_IMPULSE_USE;
			if( m_iDirectUse == 1 )
				caps |= FCAP_ONLYDIRECT_USE;
			else if( m_iDirectUse == 2 )
				caps |= FCAP_ONLYVISIBLE_USE;
		}
		return caps;
	};

	DECLARE_DATADESC();

	virtual void SetToggleState( int state );
	virtual bool IsRotatingDoor() { return false; }
	virtual STATE GetState ( void ) { return m_iState; };

	bool IsTouchable( void ) const { return !FBitSet( pev->spawnflags, SF_DOOR_USE_ONLY ) || IgnoresName(); }
	bool IgnoresName( void ) const { return m_bIgnoreName || FBitSet( pev->spawnflags, SF_DOOR_FORCETOUCHABLE ); }
	bool IsReadyForUse( USE_TYPE useType );
	BOOL DoorActivate( void );
	void DoorGoUp( void );
	void DoorGoDown( void );
	void DoorHitTop( void );
	void DoorHitBottom( void );
	void DoorTouch( CBaseEntity *pOther );
	void ChainTouch( CBaseEntity *pOther );
	void ChainUse( USE_TYPE useType, float value );

	byte	m_bHealthValue;		// some doors are medi-kit doors, they give players health
	int	m_iMoveSnd;		// sound a door makes while moving
	int	m_iStopSnd;		// sound a door makes when it stops

	locksound_t m_ls;			// door lock sounds
	
	lock_sound_keys_t	m_lockKeys;
	mover_events_t	m_events;

	int	m_iReturnStopSnd;	// sound at the end of the way back
	float	m_flReturnSpeed;	// 0 is the normal speed
	int	m_iDirectUse;		// 1 only if the player looks at it, 2 not through walls
	int	m_iTriggerMode;		// meaning of on and off: 0 none, 1 open and close, 2 also while it moves
	bool	m_bIgnoreName;		// opens by touch even with a name
	int	m_iBlockerRecheck;	// goes on if the blocker is destroyed: 0 as set for the game, 1 yes, 2 no

	string_t	m_iChainTarget;		// feature come from hl2
	bool	m_bDoorGroup;
	bool	m_bDoorTouched;		// don't save\restore this
};