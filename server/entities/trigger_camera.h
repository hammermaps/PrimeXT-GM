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

#pragma once
#include "extdll.h"
#include "util.h"
#include "cbase.h"

#define SF_CAMERA_PLAYER_POSITION	1
#define SF_CAMERA_PLAYER_TARGET	2
#define SF_CAMERA_PLAYER_TAKECONTROL	4
#define SF_CAMERA_PLAYER_HIDEHUD	8
#define SF_CAMERA_INSTANT_MOVE	64	// no acceleration
#define SF_CAMERA_PLAYER_INVULNERABLE	256
#define SF_CAMERA_IGNORE_WAIT		512	// only another trigger ends it
#define SF_CAMERA_ALIVE_ONLY		1024
#define SF_CAMERA_KEEP_TARGET_QUIET	4096	// does not activate the entity it looks at
#define SF_CAMERA_NO_SLOWDOWN	8192	// keeps its speed if the player is not frozen
#define SF_CAMERA_USE_FIRST_CORNER	16384	// moves to the first corner, too
#define SF_CAMERA_INSTANT_START_TURN	32768
#define SF_CAMERA_INSTANT_TURN	65536

enum
{
	CAMERA_FROM_LAST_PLACE = 0,	// flies from the last place to the start of the path
	CAMERA_RESTART,
	CAMERA_CONTINUE,
};

class CTriggerCamera : public CBaseDelay
{
	DECLARE_CLASS( CTriggerCamera, CBaseDelay );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	STATE GetState( void ) { return m_state ? STATE_ON : STATE_OFF; }
	void FollowTarget( void );
	void Move( void );
	void Stop( void );

	virtual int ObjectCaps( void ) { return BaseClass :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void UpdateOnRemove( void );
	void ReleasePlayer( void );

	DECLARE_DATADESC();

	EHANDLE m_hPlayer;
	EHANDLE m_hTarget;
	CBaseEntity *m_pPath;
	string_t m_sPath;
	string_t m_iszViewEntity;
	float m_flReturnTime;
	float m_flStopTime;
	float m_moveDistance;
	float m_targetSpeed;
	float m_initialSpeed;
	float m_acceleration;
	float m_deceleration;
	int m_state;
	float m_flTurnSpeed;
	int m_iStopByInput;		// the player can end it with the use key
	int m_iContinuation;
	string_t m_iszTargetOnStart;
	string_t m_iszTargetOnStop;	// activated by the player
	string_t m_iszTargetOff;		// activated by the camera
	bool m_bStartedOnce;
	Vector m_vecStart;
	Vector m_vecStartAngles;
};
