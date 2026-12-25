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
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "entity_sounds.h"
#include "entity_templates.h"
#include "key_reader.h"
#include "visuals.h"

//-------------------------------------------------------------
// Nuclear bomb: a case with a button and a timer that blinks while it is on
//-------------------------------------------------------------

static const sound_script_default_t SOUND_TICKING = { "NuclearBomb.Ticking", CHAN_BODY, { "common/nuke_ticking.wav" }, PITCH_NORM, 0.75f, ATTN_IDLE };
static const sound_script_default_t SOUND_ON = { "NuclearBomb.On", CHAN_VOICE, { "buttons/button6.wav" } };
static const sound_script_default_t SOUND_OFF = { "NuclearBomb.Off", CHAN_VOICE, { "buttons/button4.wav" } };

static const visual_default_t VISUAL_TIMER = visual_default_t( "NuclearBomb.Timer" ).Model( "models/nuke_timer.mdl" );
static const visual_default_t VISUAL_BUTTON = visual_default_t( "NuclearBomb.Button" ).Model( "models/nuke_button.mdl" );

// created again after loading
class CNuclearBombPart : public CBaseEntity
{
	DECLARE_CLASS( CNuclearBombPart, CBaseEntity );
public:
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void SetTicking( bool on );

	static CNuclearBombPart *Create( CBaseEntity *owner, const char *classname, const visual_default_t &visual );

private:
	void TickThink( void );
};

LINK_ENTITY_TO_CLASS( item_nuclearbombtimer, CNuclearBombPart );
LINK_ENTITY_TO_CLASS( item_nuclearbombbutton, CNuclearBombPart );

CNuclearBombPart *CNuclearBombPart::Create( CBaseEntity *owner, const char *classname, const visual_default_t &visual )
{
	CNuclearBombPart *part = GetClassPtr( (CNuclearBombPart *)NULL );
	part->pev->classname = MAKE_STRING( classname );
	part->pev->solid = SOLID_NOT;
	part->pev->movetype = MOVETYPE_NONE;
	part->pev->effects = owner->pev->effects;
	EntityTemplates_Inherit( part, owner );
	ApplyVisual( part, part->GetVisual( visual ));
	UTIL_SetSize( part->pev, owner->pev->mins, owner->pev->maxs );
	part->SetAbsAngles( owner->GetAbsAngles( ));
	UTIL_SetOrigin( part, owner->GetAbsOrigin( ));
	return part;
}

void CNuclearBombPart::TickThink( void )
{
	pev->skin = ( pev->skin + 1 ) % 3;
	EmitSoundScript( SOUND_TICKING.name );
	SetNextThink( 0.1 );
}

void CNuclearBombPart::SetTicking( bool on )
{
	if( on )
	{
		SetThink( &CNuclearBombPart::TickThink );
		SetNextThink( 0.1 );
		return;
	}
	if( pev->nextthink > 0.0f )
		StopSoundScript( SOUND_TICKING.name );
	DontThink();
	pev->skin = 3;
}

class CItemNuclearBomb : public CBaseToggle
{
	DECLARE_CLASS( CItemNuclearBomb, CBaseToggle );
public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn( void );
	void Precache( void );
	void Activate( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void UpdateOnRemove( void );
	int ObjectCaps( void ) { return FCAP_ACROSS_TRANSITION | FCAP_IMPULSE_USE; }
	STATE GetState( void ) { return m_on ? STATE_ON : STATE_OFF; }
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return CanPush(); }

	DECLARE_DATADESC();

private:
	bool CanPush( void ) const { return ( m_flWait >= 0.0f || !m_pushed ) && m_flWait <= gpGlobals->time - m_lastPush; }
	void ShowState( void );
	void RemoveParts( void );

	bool	m_on;
	bool	m_pushed;
	float	m_lastPush;
	EHANDLE	m_hTimer, m_hButton;
};

LINK_ENTITY_TO_CLASS( item_nuclearbomb, CItemNuclearBomb );

BEGIN_DATADESC( CItemNuclearBomb )
	DEFINE_KEYFIELD( m_on, FIELD_BOOLEAN, "initialstate" ),
	DEFINE_FIELD( m_pushed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_lastPush, FIELD_TIME ),
END_DATADESC()

void CItemNuclearBomb::KeyValue( KeyValueData *pkvd )
{
	int on;
	if( ReadKey( pkvd, "initialstate", on ))
		m_on = on != 0;
	else if( !ReadKey( pkvd, "wait", m_flWait ))
		BaseClass::KeyValue( pkvd );
}

void CItemNuclearBomb::Precache( void )
{
	PRECACHE_MODEL( FStringNull( pev->model ) ? "models/nuke_case.mdl" : GetModel( ));
	for( const sound_script_default_t *sound : { &SOUND_TICKING, &SOUND_ON, &SOUND_OFF } )
		PrecacheSoundScript( *sound );
	PrecacheVisual( VISUAL_TIMER );
	PrecacheVisual( VISUAL_BUTTON );
}

void CItemNuclearBomb::Spawn( void )
{
	Precache();
	pev->solid = SOLID_BBOX;
	pev->movetype = MOVETYPE_NONE;
	SET_MODEL( edict(), FStringNull( pev->model ) ? "models/nuke_case.mdl" : GetModel( ));
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 32 ));
	RelinkEntity( TRUE );
	if( !DROP_TO_FLOOR( edict( )))
	{
		const Vector origin = GetAbsOrigin();
		ALERT( at_error, "%s fell out of level at %g %g %g\n", GetClassname(), origin.x, origin.y, origin.z );
		UTIL_Remove( this );
		return;
	}
	SetAbsOrigin( pev->origin );
	m_lastPush = gpGlobals->time;
}

void CItemNuclearBomb::Activate( void )
{
	BaseClass::Activate();
	RemoveParts();
	m_hTimer = CNuclearBombPart::Create( this, "item_nuclearbombtimer", VISUAL_TIMER );
	m_hButton = CNuclearBombPart::Create( this, "item_nuclearbombbutton", VISUAL_BUTTON );
	ShowState();
}

void CItemNuclearBomb::ShowState( void )
{
	if( CBaseEntity *button = m_hButton )
		button->pev->skin = m_on ? 1 : 0;
	if( CNuclearBombPart *timer = (CNuclearBombPart *)(CBaseEntity *)m_hTimer )
		timer->SetTicking( m_on );
}

void CItemNuclearBomb::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanPush() || !ShouldToggle( useType, m_on ))
		return;
	m_on = !m_on;
	m_pushed = true;
	m_lastPush = gpGlobals->time;
	EmitSoundScript( m_on ? SOUND_ON.name : SOUND_OFF.name );
	ShowState();
	SUB_UseTargets( pActivator, USE_TOGGLE, 0 );
}

void CItemNuclearBomb::RemoveParts( void )
{
	if( CNuclearBombPart *timer = (CNuclearBombPart *)(CBaseEntity *)m_hTimer )
		timer->SetTicking( false );
	UTIL_Remove( m_hTimer );
	UTIL_Remove( m_hButton );
	m_hTimer = m_hButton = NULL;
}

void CItemNuclearBomb::UpdateOnRemove( void )
{
	RemoveParts();
	BaseClass::UpdateOnRemove();
}
