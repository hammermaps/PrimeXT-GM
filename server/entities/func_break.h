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
#include "saverestore.h"
#include "func_break.h"
#include "decals.h"
#include "env_explosion.h"

// func breakable
#define SF_BREAK_TRIGGER_ONLY		1	// may only be broken by trigger
#define SF_BREAK_TOUCH		2	// can be 'crashed through' by running player (plate glass)
#define SF_BREAK_PRESSURE		4	// can be broken by a player standing on it
#define SF_BREAK_INVERT_HIT		16	// "whenhit" gets the direction to the attacker
#define SF_BREAK_SHOW_HUD_INFO		32	// name and strength when looked at
#define SF_BREAK_CROWBAR		256	// instant break if hit with crowbar
#define SF_BREAK_EXPLOSIVES_ONLY	512	// not for func_pushable, it has another meaning there
#define SF_BREAK_NOT_SOLID		4096
#define SF_BREAK_SMOKE_TRAILS		8192	// for the pieces
#define SF_BREAK_TRANSPARENT_GIBS	16384

typedef enum { expRandom, expDirected } ExplType;
typedef enum { activatorNone = 0, activatorSelf, activatorAttacker } BreakActivator;
typedef enum { matGlass = 0, matWood, matMetal, matFlesh, matCinderBlock, matCeilingTile, matComputer, matUnbreakableGlass, matRocks, matNone, matLastMaterial } Materials;

#define	NUM_SHARDS 6 // this many shards spawned when breakable objects break;
#define MAX_SPAWN_OBJECTS	39	// number of entries in pSpawnObjects[]

class CBreakable : public CBaseDelay
{
	DECLARE_CLASS( CBreakable, CBaseDelay );
public:
	// basic functions
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData* pkvd);
	void BreakTouch( CBaseEntity *pOther );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	bool MustDisplayHUDInfo( void ) { return FBitSet( pev->spawnflags, SF_BREAK_SHOW_HUD_INFO ); }

	// breakables use an overridden takedamage
	virtual int TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType );
	// To spark when hit
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );

	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = pev->health > 0 && pev->max_health > 0 ? pev->health / pev->max_health : 0.0f; return true; }

	BOOL IsBreakable( void );
	BOOL SparkWhenHit( void );

	const char *DamageDecal( int bitsDamageType );

	void Die( void );
	virtual int ObjectCaps( void ) { return (CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION); }

	inline BOOL Explodable( void ) { return ExplosionMagnitude() > 0; }
	inline int ExplosionMagnitude( void ) { return pev->impulse; }
	inline void ExplosionSetMagnitude( int magnitude ) { pev->impulse = magnitude; }

	static const char *GibModel( Materials material );
	static int GibFlags( Materials material );
	static void ThrowGibs( const Vector &center, const Vector &size, const Vector &velocity, int model, int count, int flags, float scale );
	int TakeHealth( float flHealth, int bitsDamageType );

	static void PrecacheSounds( Materials material );
	static void DamageSound( CBaseEntity *pEntity, Materials material );
	static void BreakSound( CBaseEntity *pEntity, Materials material );
	static void MaterialSoundPrecache( Materials precacheMaterial );
	static void MaterialSoundRandom( edict_t *pEdict, Materials soundMaterial, float volume );
	static const char **MaterialSoundList( Materials precacheMaterial, int &soundCount );

	static const char *pSoundsWood[];
	static const char *pSoundsFlesh[];
	static const char *pSoundsGlass[];
	static const char *pSoundsMetal[];
	static const char *pSoundsConcrete[];
	static const char *pSpawnObjects[];

	DECLARE_DATADESC();

	Materials	m_Material;
	ExplType	m_Explosion;
	int	m_idShard;
	float	m_angle;
	int	m_iszGibModel;
	int	m_iszSpawnObject;
	int	m_iGibs;		// 0 = depends on the size, -1 = none
	float	m_flGibScale;
	string_t	m_iszWhenHit;	// fired with each hit, a proxy at the place is the activator
	EHANDLE	m_hHitProxy;
	EHANDLE	m_hKiller;
	int	m_iTargetActivator;	// BreakActivator
	int	m_bitsAcceptedDamage;	// 0 = every type
	BOOL	m_fDamagedTexture;	// alternate texture with half of the health or less
	BOOL	m_fSparkWhenHit;

private:
	void UpdateDamagedTexture( void );
};
