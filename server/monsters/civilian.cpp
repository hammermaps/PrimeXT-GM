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
// A civilian: behaves like a scientist but can't heal and has own sound names. Ported from halflife-featureful.

#include	"scientist.h"
#include	"entity_sounds.h"
#include	"skill_values.h"

static const sound_script_default_t SOUND_PAIN = { "Civilian.Pain", CHAN_VOICE,
	{ "scientist/sci_pain1.wav", "scientist/sci_pain2.wav", "scientist/sci_pain3.wav", "scientist/sci_pain4.wav", "scientist/sci_pain5.wav" } };

class CCivilian : public CScientist
{
	DECLARE_CLASS( CCivilian, CScientist );
public:
	void Spawn( void )
	{
		const float health = pev->health;

		BaseClass::Spawn();

		const float own = GetSkillValue( "civilian_health" );
		if( !health && own > 0.0f )
			pev->health = pev->max_health = own;
	}

	void Precache( void )
	{
		BaseClass::Precache();
		PrecacheSoundScript( SOUND_PAIN );
		PrecacheSoundScript( "Civilian.Die", SOUND_PAIN );
	}

	// his model has no needle, the events for it would change the head
	void HandleAnimEvent( MonsterEvent_t *pEvent ) { CTalkMonster::HandleAnimEvent( pEvent ); }
	BOOL CanHeal( void ) { return FALSE; }

	void PainSound( void )
	{
		if( gpGlobals->time < m_civilianPainTime )
			return;

		m_civilianPainTime = gpGlobals->time + RANDOM_FLOAT( 0.5, 0.75 );
		EmitSoundScript( "Civilian.Pain", GetVoice( ));
	}

	void DeathSound( void ) { EmitSoundScript( "Civilian.Die", GetVoice( )); }

private:
	float m_civilianPainTime = 0.0f;	// not saved, only keeps the cries apart
};

LINK_ENTITY_TO_CLASS( monster_civilian, CCivilian );
