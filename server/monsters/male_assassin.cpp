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
// Male assassin of Opposing Force: a silent grunt with a submachine gun or a sniper rifle
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "hgrunt.h"
#include "entity_sounds.h"
#include "game_features.h"
#include "key_reader.h"
#include "skill_values.h"

constexpr int MASSN_SNIPERRIFLE = HGRUNT_SHOTGUN;	// the same flag of the map
constexpr float SNIPER_DISTANCE = 2048.0f;

enum { GROUP_HEAD = 1, GROUP_GUN = 2 };
enum { HEAD_WHITE = 0, HEAD_BLACK = 1 };	// and goggles
enum { GUN_OF_SNIPER = 1 };

class CMaleAssassin : public CHGrunt
{
	DECLARE_CLASS( CMaleAssassin, CHGrunt );
public:
	void Spawn( void ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	int Classify( void ) override;
	BOOL FOkToSpeak( void ) override { return FALSE; }
	void IdleSound( void ) override {}
	void PainSound( void ) override;
	void DeathSound( void ) override;
	void Shotgun( void ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override
	{
		CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );	// no helmet
	}

	void ShowHead( int head );	// -1 is a random one

	DECLARE_DATADESC();

protected:
	const char *DefaultModel( void ) override { return "models/massn.mdl"; }
	float DefaultHealth( void ) override { return SkillValue( "massassin_health" ); }
	float GrenadeSpeed( void ) override { return SkillValue( "massassin_gspeed" ); }
	float KickDamage( void ) override { return SkillValue( "massassin_kick" ); }
	void Equip( void ) override;
	void PrecacheSounds( void ) override;
	const char *SoundName( Sound sound ) override;
	const char *SentenceGroup( int sentence ) override { return NULL; }
	const char *ShootSequence( void ) override;
	const char *GunToDrop( void ) override { return HasWeapon( MASSN_SNIPERRIFLE ) ? "weapon_sniperrifle" : "weapon_9mmAR"; }

private:
	int	m_iHead;
};

LINK_ENTITY_TO_CLASS( monster_male_assassin, CMaleAssassin );

BEGIN_DATADESC( CMaleAssassin )
	DEFINE_KEYFIELD( m_iHead, FIELD_INTEGER, "head" ),
END_DATADESC()

// silent without a file
static const sound_script_default_t SOUND_PAIN = { "Massn.Pain", CHAN_VOICE, {} };
static const sound_script_default_t SOUND_DIE = { "Massn.Die", CHAN_VOICE, {} };

void CMaleAssassin::PrecacheSounds( void )
{
	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SoundName( SOUND_OF_RELOAD ), SOUND_NPC_RELOAD );
	PrecacheSoundScript( SoundName( SOUND_OF_BURST ), SOUND_NPC_9MM );
	PrecacheSoundScript( SoundName( SOUND_OF_LAUNCHER ), SOUND_NPC_GRENADE_LAUNCH );
	PrecacheSoundScript( SoundName( SOUND_OF_SHOT ), SOUND_NPC_SNIPER );
}

const char *CMaleAssassin::SoundName( Sound sound )
{
	static const char *const names[] = { "Massn.Reload", "Massn.9MM", "Massn.GrenadeLaunch", "Massn.Sniper" };
	return names[sound];
}

void CMaleAssassin::PainSound( void ) { EmitSoundScript( SOUND_PAIN.name ); }
void CMaleAssassin::DeathSound( void ) { EmitSoundScript( SOUND_DIE.name ); }

int CMaleAssassin::Classify( void )
{
	if( m_iClass )
		return m_iClass;
	return g_features.blackops_classify ? CLASS_HUMAN_BLACKOPS : CLASS_HUMAN_MILITARY;
}

void CMaleAssassin::KeyValue( KeyValueData *pkvd )
{
	if( !ReadKey( pkvd, "head", m_iHead ))
		BaseClass::KeyValue( pkvd );
}

void CMaleAssassin::Spawn( void )
{
	BaseClass::Spawn();
	if( HasWeapon( MASSN_SNIPERRIFLE ))
		m_flDistTooFar = SNIPER_DISTANCE;
}

void CMaleAssassin::Equip( void )
{
	if( HasWeapon( MASSN_SNIPERRIFLE ))
		SetBodygroup( GROUP_GUN, GUN_OF_SNIPER );
	m_cClipSize = m_cAmmoLoaded = HasWeapon( MASSN_SNIPERRIFLE ) ? 1 : GRUNT_CLIP_SIZE;
	ShowHead( m_iHead );
}

void CMaleAssassin::ShowHead( int head )
{
	SetBodygroup( GROUP_HEAD, head < 0 ? RANDOM_LONG( HEAD_WHITE, HEAD_BLACK ) : head );
}

const char *CMaleAssassin::ShootSequence( void )
{
	if( HasWeapon( HGRUNT_9MMAR ) || !HasWeapon( MASSN_SNIPERRIFLE ))
		return m_fStanding ? "standing_mp5" : "crouching_mp5";
	return m_fStanding ? "standing_m40a1" : "crouching_m40a1";
}

// The grunt has a shotgun in this place.
void CMaleAssassin::Shotgun( void )
{
	if( m_hEnemy == NULL && !InScriptedAction( ))
		return;

	const Vector origin = GetGunPosition();
	const Vector direction = ShootAtEnemy( origin );

	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector shellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40.0f, 90.0f ) + gpGlobals->v_up * RANDOM_FLOAT( 75.0f, 200.0f )
		+ gpGlobals->v_forward * RANDOM_FLOAT( -40.0f, 40.0f );
	EjectBrass( origin - direction * 24.0f, shellVelocity, GetAbsAngles().y, m_iBrassShell, TE_BOUNCE_SHELL );
	FireBullets( 1, origin, direction, VECTOR_CONE_1DEGREES, SNIPER_DISTANCE, BULLET_PLAYER_762, 1, (int)SkillValue( "762_bullet" ));

	SetBits( pev->effects, EF_MUZZLEFLASH );
	m_cAmmoLoaded--;
	SetBlending( 0, -UTIL_VecToAngles( direction ).x );
}

// comes down on a rope
class CMaleAssassinRepel : public CHGruntRepel
{
	DECLARE_CLASS( CMaleAssassinRepel, CHGruntRepel );
public:
	char *TrooperName( void ) override { return "monster_male_assassin"; }
	void PrepareTrooper( CBaseMonster *pTrooper ) override { static_cast<CMaleAssassin *>( pTrooper )->ShowHead( m_iHead ); }
	void KeyValue( KeyValueData *pkvd ) override
	{
		if( !ReadKey( pkvd, "head", m_iHead ))
			BaseClass::KeyValue( pkvd );
	}

	DECLARE_DATADESC();

private:
	int	m_iHead;
};

LINK_ENTITY_TO_CLASS( monster_assassin_repel, CMaleAssassinRepel );

BEGIN_DATADESC( CMaleAssassinRepel )
	DEFINE_KEYFIELD( m_iHead, FIELD_INTEGER, "head" ),
END_DATADESC()
