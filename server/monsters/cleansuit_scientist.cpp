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
// The scientist in the protective suit of Opposing Force: another model and voice, and he doesn't heal.
// Ported from halflife-featureful.

#include	"scientist.h"
#include	"entity_sounds.h"
#include	"skill_values.h"

static const sound_script_default_t SOUND_PAIN = { "CleansuitScientist.Pain", CHAN_VOICE,
	{ "scientist/sci_pain1.wav", "scientist/sci_pain2.wav", "scientist/sci_pain3.wav", "scientist/sci_pain4.wav", "scientist/sci_pain5.wav" } };

class CCleansuitScientist : public CScientist
{
	DECLARE_CLASS( CCleansuitScientist, CScientist );
public:
	void Spawn( void )
	{
		const float health = pev->health;

		if( !pev->model )
			pev->model = MAKE_STRING( "models/cleansuit_scientist.mdl" );
		BaseClass::Spawn();

		const float own = GetSkillValue( "cleansuit_scientist_health" );
		if( !health && own > 0.0f )
			pev->health = pev->max_health = own;
	}

	void Precache( void )
	{
		if( !pev->model )
			pev->model = MAKE_STRING( "models/cleansuit_scientist.mdl" );
		BaseClass::Precache();
		PrecacheSoundScript( SOUND_PAIN );
		PrecacheSoundScript( "CleansuitScientist.Die", SOUND_PAIN );
	}

	BOOL CanHeal( void ) { return FALSE; }

	void PainSound( void )
	{
		if( gpGlobals->time < m_cleanPainTime )
			return;

		m_cleanPainTime = gpGlobals->time + RANDOM_FLOAT( 0.5, 0.75 );
		EmitSoundScript( "CleansuitScientist.Pain", GetVoice( ));
	}

	void DeathSound( void ) { EmitSoundScript( "CleansuitScientist.Die", GetVoice( )); }

private:
	float m_cleanPainTime = 0.0f;	// not saved, only keeps the cries apart
};

class CSittingCleansuitScientist : public CSittingScientist
{
	DECLARE_CLASS( CSittingCleansuitScientist, CSittingScientist );
public:
	void Spawn( void )
	{
		if( !pev->model )
			pev->model = MAKE_STRING( "models/cleansuit_scientist.mdl" );
		BaseClass::Spawn();
	}
};

LINK_ENTITY_TO_CLASS( monster_cleansuit_scientist, CCleansuitScientist );
LINK_ENTITY_TO_CLASS( monster_sitting_cleansuit_scientist, CSittingCleansuitScientist );
