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
// Otis, the security guard of Opposing Force with the desert eagle. Ported from halflife-featureful.

#include	"barney.h"
#include	"entity_sounds.h"
#include	"skill_values.h"
#include	"studio.h"
#include "entity_templates.h"

static const sound_script_default_t SOUND_PAIN = { "Otis.Pain", CHAN_VOICE,
	{ "barney/ba_pain1.wav", "barney/ba_pain2.wav", "barney/ba_pain3.wav" } };
static const sound_script_default_t SOUND_DIE = { "Otis.Die", CHAN_VOICE,
	{ "barney/ba_die1.wav", "barney/ba_die2.wav", "barney/ba_die3.wav" } };
static const sound_script_default_t SOUND_FIRE = { "Otis.FireDesertEagle", CHAN_WEAPON,
	{ "weapons/desert_eagle_fire.wav" } };

enum
{
	OTIS_GROUP_GUN = 1,
	OTIS_GROUP_HEAD = 2,
};

enum
{
	OTIS_GUN_HOLSTERED = 0,
	OTIS_GUN_DRAWN,
	OTIS_GUN_DONUT,
	OTIS_GUN_GONE,		// only models which have it
};

class COtis : public CBarney
{
	DECLARE_CLASS( COtis, CBarney );
public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void TalkInit( void );
	const char *SpeechPrefix( void ) { return "OT"; }
	void HandleAnimEvent( MonsterEvent_t *pEvent );
	void PainSound( void );
	void DeathSound( void );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
	void Killed( entvars_t *pevAttacker, int iGib );

	DECLARE_DATADESC();

private:
	void SetGun( int state );
	void Fire( void );

	int m_iHead = -1;	// -1: random
	int m_iGunState = OTIS_GUN_HOLSTERED;	// -1: holstered or drawn
	bool m_fGunDropped = false;
};

LINK_ENTITY_TO_CLASS( monster_otis, COtis );

BEGIN_DATADESC( COtis )
	DEFINE_FIELD( m_iHead, FIELD_INTEGER ),
	DEFINE_FIELD( m_iGunState, FIELD_INTEGER ),
	DEFINE_FIELD( m_fGunDropped, FIELD_BOOLEAN ),
END_DATADESC()

void COtis::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "head" ))
	{
		m_iHead = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "bodystate" ))
	{
		m_iGunState = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

void COtis::Precache( void )
{
	if( !pev->model )
		pev->model = MAKE_STRING( "models/otis.mdl" );

	BaseClass::Precache();

	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_FIRE );
	UTIL_PrecacheOther( "weapon_eagle" );
}

void COtis::Spawn( void )
{
	const float health = pev->health;

	BaseClass::Spawn();

	if( !health )
	{
		const float own = GetSkillValue( "otis_health" );
		pev->health = own > 0.0f ? own : GetSkillValue( "barney_health" );
		pev->max_health = pev->health;
	}

	m_iBaseBody = 0;
	pev->body = 0;
	SetBodygroup( OTIS_GROUP_HEAD, m_iHead < 0 ? RANDOM_LONG( 0, 1 ) : m_iHead );
	SetGun( m_iGunState < 0 ? RANDOM_LONG( OTIS_GUN_HOLSTERED, OTIS_GUN_DRAWN ) : m_iGunState );
}

void COtis::SetGun( int state )
{
	SetBodygroup( OTIS_GROUP_GUN, state );
	m_fGunDrawn = ( state == OTIS_GUN_DRAWN );
}

void COtis::TalkInit( void )
{
	BaseClass::TalkInit();

	if( m_iszSpeakAs )
		return;

	m_szGrp[TLK_ANSWER] = "OT_ANSWER";
	m_szGrp[TLK_QUESTION] = "OT_QUESTION";
	m_szGrp[TLK_IDLE] = "OT_IDLE";
	m_szGrp[TLK_STARE] = "OT_STARE";
	m_szGrp[TLK_USE] = "OT_OK";
	m_szGrp[TLK_UNUSE] = "OT_WAIT";
	m_szGrp[TLK_DECLINE] = "OT_POK";
	m_szGrp[TLK_STOP] = "OT_STOP";
	m_szGrp[TLK_NOSHOOT] = "OT_SCARED";
	m_szGrp[TLK_HELLO] = "OT_HELLO";
	m_szGrp[TLK_PLHURT1] = "!OT_CUREA";
	m_szGrp[TLK_PLHURT2] = "!OT_CUREB";
	m_szGrp[TLK_PLHURT3] = "!OT_CUREC";
	m_szGrp[TLK_PHELLO] = "OT_PHELLO";
	m_szGrp[TLK_PIDLE] = "OT_PIDLE";
	m_szGrp[TLK_PQUESTION] = "OT_PQUEST";
	m_szGrp[TLK_SMELL] = "OT_SMELL";
	m_szGrp[TLK_WOUND] = "OT_WOUND";
	m_szGrp[TLK_MORTAL] = "OT_MORTAL";
}

void COtis::Fire( void )
{
	UTIL_MakeVectors( GetAbsAngles( ));
	Vector origin = GetAbsOrigin() + Vector( 0, 0, 55 );
	Vector direction = ShootAtEnemy( origin );

	SetBlending( 0, -UTIL_VecToAngles( direction ).x );
	pev->effects |= EF_MUZZLEFLASH;

	FireBullets( 1, origin, direction, VECTOR_CONE_2DEGREES, 1024, BULLET_PLAYER_357 );
	EmitSoundScript( "Otis.FireDesertEagle" );

	CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), 384, 0.3 );
	m_cAmmoLoaded--;
}

void COtis::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case BARNEY_AE_SHOOT:
		Fire();
		break;
	case BARNEY_AE_DRAW:
		SetGun( OTIS_GUN_DRAWN );
		break;
	case BARNEY_AE_HOLSTER:
		SetGun( OTIS_GUN_HOLSTERED );
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
	}
}

void COtis::PainSound( void )
{
	if( gpGlobals->time < m_painTime )
		return;

	m_painTime = gpGlobals->time + RANDOM_FLOAT( 0.5, 0.75 );
	EmitSoundScript( "Otis.Pain", GetVoice( ));
}

void COtis::DeathSound( void )
{
	EmitSoundScript( "Otis.Die", GetVoice( ));
}

// other than Barney he wears no vest and no helmet
void COtis::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	CTalkMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

void COtis::Killed( entvars_t *pevAttacker, int iGib )
{
	if( !m_fGunDropped && !( pev->spawnflags & SF_MONSTER_NO_WPN_DROP ))
	{
		Vector position, angles;
		// the usual model has no empty holster
		const studiohdr_t *header = (const studiohdr_t *)GET_MODEL_PTR( edict( ));
		const bool empty = header && header->numbodyparts > OTIS_GROUP_GUN && ((const mstudiobodyparts_t *)
			((const byte *)header + header->bodypartindex ))[OTIS_GROUP_GUN].nummodels > OTIS_GUN_GONE;
		SetGun( empty ? OTIS_GUN_GONE : OTIS_GUN_HOLSTERED );
		m_fGunDropped = true;
		GetAttachment( 0, position, angles );
		DropItem( "weapon_eagle", position, angles );
	}

	SetUse( NULL );
	CTalkMonster::Killed( pevAttacker, iGib );
}
