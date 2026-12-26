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
// The robot soldier: a grunt of steel which bullets hardly hurt and which blows up. Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "hgrunt.h"
#include "entity_sounds.h"
#include "skill_values.h"
#include "soundent.h"
#include "entity_templates.h"

extern DLL_GLOBAL short g_sModelIndexFireball;
extern DLL_GLOBAL short g_sModelIndexWExplosion;
extern DLL_GLOBAL short g_sModelIndexSmoke;

constexpr int ROBOGRUNT_SPARKS = 10;
// only these get through the armour
constexpr int ROBOGRUNT_DAMAGE = DMG_ENERGYBEAM | DMG_CRUSH | DMG_MORTAR | DMG_BLAST | DMG_SHOCK | DMG_FREEZE | DMG_ACID;

static const sound_script_default_t SOUND_DIE = { "RGrunt.Die", CHAN_VOICE,
	{ "turret/tu_die.wav", "turret/tu_die2.wav", "turret/tu_die3.wav" } };
static const sound_script_default_t SOUND_SPARK = { "RGrunt.Spark", CHAN_BODY,
	{ "buttons/spark1.wav", "buttons/spark2.wav", "buttons/spark3.wav", "buttons/spark4.wav", "buttons/spark5.wav", "buttons/spark6.wav" } };
static const sound_script_default_t SOUND_PAIN = { "RGrunt.Pain", CHAN_VOICE, {} };

class CRoboGrunt : public CHGrunt
{
	DECLARE_CLASS( CRoboGrunt, CHGrunt );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_MACHINE; }
	const char *OwnGibs( int &count ) override { count = 8; return "models/computergibs.mdl"; }

	void PainSound( void ) override { EmitSoundScript( "RGrunt.Pain" ); }
	void DeathSound( void ) override { EmitSoundScript( "RGrunt.Die" ); }
	void RunAI( void ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override { CSquadMonster::Killed( pevAttacker, GIB_NEVER ); }
	void BecomeDead( void ) override;

	void EXPORT SparkThink( void );
	void EXPORT ExplodeThink( void );

	DECLARE_DATADESC();

protected:
	const char *DefaultModel( void ) override { return "models/rgrunt.mdl"; }
	void PrecacheSounds( void ) override;
	const char *SoundName( Sound sound ) override;
	const char *SentenceGroup( int sentence ) override;

private:
	void Spark( const Vector &origin, float volume );

	float	m_flNextSparkTime;
	float	m_flNextRicochetTime;
	int	m_iSparks;	// after death
};

LINK_ENTITY_TO_CLASS( monster_robogrunt, CRoboGrunt );

BEGIN_DATADESC( CRoboGrunt )
	DEFINE_FIELD( m_flNextSparkTime, FIELD_TIME ),
	DEFINE_FIELD( m_iSparks, FIELD_INTEGER ),
	DEFINE_FUNCTION( SparkThink ),
	DEFINE_FUNCTION( ExplodeThink ),
END_DATADESC()

void CRoboGrunt::Precache( void )
{
	BaseClass::Precache();
	PRECACHE_MODEL( "models/computergibs.mdl" );
	m_voicePitch = 115;
}

void CRoboGrunt::PrecacheSounds( void )
{
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_SPARK );
	PrecacheSoundScript( SoundName( SOUND_OF_RELOAD ), SOUND_NPC_RELOAD );
	PrecacheSoundScript( SoundName( SOUND_OF_BURST ), SOUND_NPC_9MM );
	PrecacheSoundScript( SoundName( SOUND_OF_LAUNCHER ), SOUND_NPC_GRENADE_LAUNCH );
	PrecacheSoundScript( SoundName( SOUND_OF_SHOT ), SOUND_NPC_SHOTGUN );
}

const char *CRoboGrunt::SoundName( Sound sound )
{
	static const char *const names[] = { "RGrunt.Reload", "RGrunt.9MM", "RGrunt.GrenadeLaunch", "RGrunt.Shotgun" };
	return names[sound];
}

const char *CRoboGrunt::SentenceGroup( int sentence )
{
	static const char *const groups[] = { "RB_GREN", "RB_ALERT", "RB_MONST", "RB_COVER", "RB_THROW", "RB_CHARGE",
		"RB_TAUNT", "RB_CHECK", "RB_QUEST", "RB_IDLE", "RB_CLEAR", "RB_ANSWER" };
	if( sentence < 0 || sentence >= (int)ARRAYSIZE( groups ))
		return NULL;
	return groups[sentence];
}

void CRoboGrunt::Spawn( void )
{
	BaseClass::Spawn();
	m_bloodColor = DONT_BLEED;
}

void CRoboGrunt::Spark( const Vector &origin, float volume )
{
	UTIL_Sparks( origin );
	EmitSoundScript( "RGrunt.Spark" );
}

// a damaged one throws sparks
void CRoboGrunt::RunAI( void )
{
	if( pev->health <= HGRUNT_LIMP_HEALTH && gpGlobals->time >= m_flNextSparkTime )
	{
		m_flNextSparkTime = gpGlobals->time + RANDOM_FLOAT( 0.2f, 0.5f );
		Vector origin = Center();
		origin.x += RANDOM_FLOAT( -0.3f, 0.3f ) * pev->size.x;
		origin.y += RANDOM_FLOAT( -0.3f, 0.3f ) * pev->size.y;
		origin.z += RANDOM_FLOAT( -0.45f, 0.45f ) * pev->size.z;
		Spark( origin, RANDOM_FLOAT( 0.2f, 0.5f ));
	}
	BaseClass::RunAI();
}

void CRoboGrunt::StartTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_DIE )
	{
		CSoundEnt::InsertSound( bits_SOUND_DANGER, GetAbsOrigin(), 400, 2.0f );

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, GetAbsOrigin( ));
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( GetAbsOrigin().x );
			WRITE_COORD( GetAbsOrigin().y );
			WRITE_COORD( GetAbsOrigin().z );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 25 );	// scale * 10
			WRITE_BYTE( 10 );	// framerate
		MESSAGE_END();
	}
	BaseClass::StartTask( pTask );
}

void CRoboGrunt::RunTask( Task_t *pTask )
{
	if( pTask->iTask != TASK_DIE )
	{
		BaseClass::RunTask( pTask );
		return;
	}

	// lies down, sparks and blows up instead of leaving a body
	if( m_fSequenceFinished && pev->frame >= 255 )
	{
		pev->deadflag = DEAD_DEAD;
		StopAnimation();
		TaskComplete();
		m_iSparks = 0;
		SetThink( &CRoboGrunt::SparkThink );
		pev->nextthink = gpGlobals->time;
	}
}

void CRoboGrunt::BecomeDead( void )
{
	pev->takedamage = DAMAGE_NO;
	pev->movetype = MOVETYPE_TOSS;
}

void CRoboGrunt::SparkThink( void )
{
	Vector origin = GetAbsOrigin();
	origin.x += RANDOM_FLOAT( -0.3f, 0.3f ) * pev->size.x;
	origin.y += RANDOM_FLOAT( -0.3f, 0.3f ) * pev->size.y;
	origin.z += RANDOM_FLOAT( 0.0f, 4.0f );

	m_iSparks++;
	Spark( origin, 0.5f + m_iSparks * ( 0.5f / ROBOGRUNT_SPARKS ));
	pev->nextthink = gpGlobals->time + 0.2f;
	if( m_iSparks >= ROBOGRUNT_SPARKS )
		SetThink( &CRoboGrunt::ExplodeThink );
}

void CRoboGrunt::ExplodeThink( void )
{
	const Vector origin = GetAbsOrigin();
	const float damage = GetSkillValue( "rgrunt_explode" );

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( TE_EXPLOSION );	// sprite, light and sound
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_SHORT( UTIL_PointContents( origin ) == CONTENTS_WATER ? g_sModelIndexWExplosion : g_sModelIndexFireball );
		WRITE_BYTE( bound( 1, (int)(( damage - 50.0f ) * 0.6f ), 255 ));	// scale * 10
		WRITE_BYTE( 15 );	// framerate
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	CSoundEnt::InsertSound( bits_SOUND_COMBAT, origin, NORMAL_EXPLOSION_VOLUME, 3.0f );
	::RadiusDamage( origin, pev, pev, damage, damage * 2.5f, CLASS_NONE, DMG_BLAST );

	TraceResult tr;
	UTIL_TraceLine( origin, origin - Vector( 0.0f, 0.0f, 32.0f ), ignore_monsters, edict(), &tr );
	UTIL_DecalTrace( &tr, va( "{scorch%d", RANDOM_LONG( 1, 2 )));

	GibMonster();
}

void CRoboGrunt::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( !FBitSet( bitsDamageType, ROBOGRUNT_DAMAGE ) && ( gpGlobals->time != m_flNextRicochetTime || !RANDOM_LONG( 0, 10 )))
	{
		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1.0f, 2.0f ));
		m_flNextRicochetTime = gpGlobals->time;
	}
	CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );	// no helmet
}

int CRoboGrunt::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( !FBitSet( bitsDamageType, ROBOGRUNT_DAMAGE ))
		flDamage *= 0.2f;
	return BaseClass::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

// comes down on a rope
class CRoboGruntRepel : public CHGruntRepel
{
	DECLARE_CLASS( CRoboGruntRepel, CHGruntRepel );
public:
	char *TrooperName( void ) override { return "monster_robogrunt"; }
};

LINK_ENTITY_TO_CLASS( monster_robogrunt_repel, CRoboGruntRepel );
