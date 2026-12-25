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
//=========================================================
// Monster Maker - this is an entity that creates monsters
// in the game.
//=========================================================

#pragma once

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "saverestore.h"

// Monstermaker spawnflags
#define	SF_MONSTERMAKER_START_ON	1 // start active ( if has targetname )
#define	SF_MONSTERMAKER_CYCLIC		4 // drop one monster every time fired.
#define SF_MONSTERMAKER_MONSTERCLIP	8 // Children are blocked by monsterclip
#define SF_MONSTERMAKER_PRISONER	16
#define SF_MONSTERMAKER_AUTOSIZE	32 // the free place must have the size of the monster
#define SF_MONSTERMAKER_BACKLOG	64 // cyclic: monsters that were blocked come later
#define SF_MONSTERMAKER_PREDISASTER	256
#define SF_MONSTERMAKER_NO_WPN_DROP	1024
#define SF_MONSTERMAKER_FACE_PLAYER	4096
#define SF_MONSTERMAKER_PROVOKED	8192 // the monster waits until it is provoked
#define SF_MONSTERMAKER_NO_GROUND_CHECK	( 1 << 14 ) // things below don't block
// these are the same as those of the monster
#define SF_MONSTERMAKER_SAME_FLAGS	( SF_MONSTER_SPECIAL_FLAG | SF_MONSTER_NONSOLID_CORPSE | SF_MONSTER_IGNORE_PUSH | SF_MONSTER_ACT_OUT_OF_PVS )

struct warpball_t;

//=========================================================
// MonsterMaker - this ent creates monsters during the game.
//=========================================================
class CMonsterMaker : public CBaseMonster
{
	DECLARE_CLASS( CMonsterMaker, CBaseMonster );
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData* pkvd);
	void ToggleUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void CyclicUse ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void MakerThink ( void );
	bool TemplateIsForChildren( void ) const override { return true; }
	void DeathNotice ( entvars_t *pevChild );// monster maker children use this to tell the monster maker that they have died.
	void BacklogThink( void );
	void SpawnDelayed( const Vector &origin, const Vector &angles );	// called by monstermaker_hull

	DECLARE_DATADESC();
	
	string_t	m_iszMonsterClassname;// classname of the monster(s) that will be created.
	int	m_cNumMonsters;// max number of monsters this ent can create
	int	m_cLiveChildren;// how many monsters made by this monster maker that are currently alive
	int	m_iMaxLiveChildren;// max number of monsters that this maker may have out at one time.

	float	m_flGround; // z coord of the ground under me, used to make sure no monsters are under the maker when it drops a new child
	BOOL	m_fActive;
	BOOL	m_fFadeChildren;// should we make the children fadeout?

private:
	enum class Result { Limit, Blocked, BadPlace, Failed, Spawned };
	enum { MAX_CHILD_KEYS = 32 };
	enum { ACTIVATOR_NONE = -1, ACTIVATOR_DEFAULT, ACTIVATOR_MAKER, ACTIVATOR_MONSTER, ACTIVATOR_FORWARD };	// key target_activator

	Result MakeMonster( void );
	Result FindPlace( Vector &origin, Vector &angles );
	CBaseEntity *FindBlocker( const Vector &origin );
	void TurnTo( const Vector &origin, Vector &angles );
	CBaseEntity *SpawnMonster( const Vector &origin, const Vector &angles );
	void PlayWarpball( const warpball_t *pWarpball, const Vector &origin, const Vector &center );
	void AddChildKey( const char *key, const char *value );
	void ApplyChildKeys( CBaseEntity *pChild, bool report );
	void PrecacheChild( void );

	// keys the monster gets as if they were its own
	string_t	m_iszChildKeys[MAX_CHILD_KEYS];
	string_t	m_iszChildValues[MAX_CHILD_KEYS];
	int	m_cChildKeys;

	Vector	m_vecChildMins, m_vecChildMaxs;
	string_t	m_iszPlace;	// "@name": one of the entities with that name
	string_t	m_iszFacePosition;
	string_t	m_iszWarpball;
	string_t	m_iszFireOnDeathNotice;
	int	m_iTargetActivator;
	int	m_iYawDeviation;
	int	m_iBlockerMovesAway;	// 1 walks, 2 runs
	int	m_iBacklog;
	int	m_iDelayed;	// monsters that are announced by their warpball
	float	m_flSpawnDelay;	// less than 0: also without that of the warpball
	float	m_flDelayAfterBlocked;
	BOOL	m_fGag;
	BOOL	m_fChangeRenderMode;
	BOOL	m_fChildIsValid;
};