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
#include	"env_sprite.h"
#include	"env_beam.h"
#include	"soundent.h"
#include	"decals.h"
#include	"env_explosion.h"
#include	"func_break.h"

//=========================================================
// Gargantua Monster
//=========================================================
const float GARG_ATTACKDIST = 80.0;

// Garg animation events
#define GARG_AE_SLASH_LEFT			1
//#define GARG_AE_BEAM_ATTACK_RIGHT		2	// No longer used
#define GARG_AE_LEFT_FOOT			3
#define GARG_AE_RIGHT_FOOT			4
#define GARG_AE_STOMP			5
#define GARG_AE_BREATHE			6

// Gargantua is immune to any damage but this
#define GARG_DAMAGE			(DMG_ENERGYBEAM|DMG_CRUSH|DMG_MORTAR|DMG_BLAST)
#define GARG_EYE_SPRITE_NAME		"sprites/gargeye1.spr"
#define GARG_BEAM_SPRITE_NAME		"sprites/xbeam3.spr"
#define GARG_BEAM_SPRITE2		"sprites/xbeam3.spr"
#define GARG_FLAME_LENGTH		330
#define GARG_GIB_MODEL		"models/metalplategibs.mdl"

#define ATTN_GARG			(ATTN_NORM)

class CGargantua : public CBaseMonster
{
	DECLARE_CLASS( CGargantua, CBaseMonster );
public:
	void Spawn( void );
	void Precache( void );
	void SetYawSpeed( void );
	int  Classify ( void );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
	void HandleAnimEvent( MonsterEvent_t *pEvent );

	BOOL CheckMeleeAttack1( float flDot, float flDist );		// Swipe
	BOOL CheckMeleeAttack2( float flDot, float flDist );		// Flames
	BOOL CheckRangeAttack1( float flDot, float flDist );		// Stomp attack
	void SetObjectCollisionBox( void )
	{
		const float half = Traits().halfBox;
		pev->absmin = GetAbsOrigin() + Vector( -half, -half, 0 );
		pev->absmax = GetAbsOrigin() + Vector( half, half, Traits().boxHeight );
	}

	Schedule_t *GetScheduleOfType( int Type );
	void StartTask( Task_t *pTask );
	void RunTask( Task_t *pTask );

	void PrescheduleThink( void );

	void Killed( entvars_t *pevAttacker, int iGib );
	void DeathEffect( void );

	void EyeOff( void );
	void EyeOn( int level );
	void EyeUpdate( void );
	void Leap( void );
	void StompAttack( void );
	bool ScriptedFlames( void );
	void FlameCreate( void );
	void FlameUpdate( void );
	void FlameControls( float angleX, float angleY );
	void FlameDestroy( void );
	inline BOOL FlameIsOn( void ) { return m_pFlame[0] != NULL; }

	void FlameDamage( Vector vecStart, Vector vecEnd, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType );

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

protected:
	// what differs for the young
	struct traits_t
	{
		const char	*model;
		const char	*sounds;		// prefix of the sound scripts
		float		halfBox, boxHeight;	// for hits
		float		flameLength;
		int		flameWidth, flameCoreWidth;
		float		eyeScale;
	};
	virtual const traits_t &Traits( void );
	virtual float HealthOfKind( void );
	virtual float SlashDamage( void );
	virtual float FireDamage( void );
	virtual float StompDamage( void );
	virtual void StyleStomp( CBaseEntity *pStomp ) {}
	void RemoveEyes( void ) { UTIL_Remove( m_pEyeGlow ); m_pEyeGlow = NULL; }
	const struct visual_default_t *Visuals( void );	// of the kind, see gargantua.cpp
	const char *Sound( const char *name ) { return va( "%s.%s", Traits().sounds, name ); }
	CBaseEntity* GargantuaCheckTraceHullAttack(float flDist, int iDamage, int iDmgType);

	float		m_seeTime;		// Time to attack (when I see the enemy, I set this)

private:
	static const char *pRicSounds[];
	static const char *pIdleSounds[];
	static const char *pAlertSounds[];

	CSprite		*m_pEyeGlow;		// Glow around the eyes
	CBeam		*m_pFlame[4];		// Flame beams

	int		m_eyeBrightness;		// Brightness target
	float		m_flameTime;		// Time of next flame attack
	float		m_painSoundTime;		// Time of next pain sound
	float		m_streakTime;		// streak timer (don't send too many)
	float		m_flameX;			// Flame thrower aim
	float		m_flameY;			
	BOOL		m_fDeathEffect;		// the explosions run only once, not again after loading
};

void SpawnExplosion( Vector center, float randomRange, float time, int magnitude );
