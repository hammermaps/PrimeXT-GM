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
#include "charger_type.h"
#include "key_reader.h"
#include "entity_templates.h"
#include "visuals.h"
#include "beam.h"
#include "studio.h"

//-------------------------------------------------------------
// Animated wall chargers: an arm turns to the player and gives the charge
//-------------------------------------------------------------

static const sound_script_default_t SOUND_HEALTH_DEPLOY = { "WallHealth.Deploy", CHAN_ITEM, { "items/medshot4.wav" } };
static const sound_script_default_t SOUND_SUIT_DEPLOY = { "SuitRecharge.Deploy", CHAN_ITEM, { "items/suitchargeok1.wav" }, PITCH_NORM, 0.85f };

static const visual_default_t VISUAL_TANK = visual_default_t( "WallHealth.Tank" ).Model( "models/health_charger_both.mdl" )
	.RenderMode( kRenderTransTexture ).Alpha( 180 );
static const visual_default_t VISUAL_GLASS = visual_default_t( "SuitRecharge.Glass" ).Model( "models/hev_glass.mdl" )
	.RenderMode( kRenderTransTexture ).Alpha( 150 );
static const visual_default_t VISUAL_BEAM = visual_default_t( "SuitRecharge.Beam" ).Model( "sprites/lgtning.spr" )
	.Beam( 5, 10 ).Color( 0, 225, 0 ).Alpha( 225 );

// the glass in front of the charger, created again after loading
class CChargerPart : public CBaseAnimating
{
	DECLARE_CLASS( CChargerPart, CBaseAnimating );
public:
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void Think( void );
	void SetSloshing( bool on );
	void SetLevel( float fraction );

	static CChargerPart *Create( CBaseEntity *owner, const char *classname, const visual_default_t &visual );

private:
	enum { STILL, SLOSH, TO_REST };
	void PlaySequence( int sequence );
};

LINK_ENTITY_TO_CLASS( item_healthcharger_jar, CChargerPart );
LINK_ENTITY_TO_CLASS( item_recharge_glass, CChargerPart );

CChargerPart *CChargerPart::Create( CBaseEntity *owner, const char *classname, const visual_default_t &visual )
{
	CChargerPart *part = GetClassPtr( (CChargerPart *)NULL );
	part->pev->classname = MAKE_STRING( classname );
	part->pev->solid = SOLID_NOT;
	part->pev->movetype = MOVETYPE_FLY;
	part->pev->effects = owner->pev->effects;
	EntityTemplates_Inherit( part, owner );
	ApplyVisual( part, part->GetVisual( visual ));
	part->SetAbsAngles( owner->GetAbsAngles( ));
	UTIL_SetOrigin( part, owner->GetAbsOrigin( ));
	part->InitBoneControllers();
	part->ResetSequenceInfo();
	return part;
}

void CChargerPart::PlaySequence( int sequence )
{
	pev->sequence = sequence;
	pev->frame = 0;
	ResetSequenceInfo();
	SetNextThink( 0.1 );
}

void CChargerPart::Think( void )
{
	if( pev->sequence == STILL )
		return;
	StudioFrameAdvance();
	if( pev->sequence == TO_REST && m_fSequenceFinished )
		PlaySequence( STILL );
	else
		SetNextThink( 0.1 );
}

void CChargerPart::SetSloshing( bool on )
{
	if( on && pev->sequence != SLOSH )
	{
		PlaySequence( SLOSH );
		m_fSequenceLoops = TRUE;
	}
	else if( !on && pev->sequence == SLOSH )
	{
		PlaySequence( TO_REST );
	}
}

void CChargerPart::SetLevel( float fraction )
{
	const studiohdr_t *header = (const studiohdr_t *)GET_MODEL_PTR( edict( ));
	if( !header || header->numbonecontrollers <= 0 )
		return;
	const mstudiobonecontroller_t *controller = (const mstudiobonecontroller_t *)((const byte *)header + header->bonecontrollerindex );
	SetBoneController( 0, controller->start + fraction * fabs( controller->end - controller->start ));
}

enum charger_state_t
{
	CHARGER_REST,
	CHARGER_DEPLOY,		// the arm comes out
	CHARGER_READY,
	CHARGER_START,		// the needle goes to the player
	CHARGER_GIVE,
	CHARGER_STOP,
	CHARGER_RETRACT,	// the arm goes back
	CHARGER_EMPTY,
	CHARGER_STATES
};

class CItemWallCharger : public CBaseAnimating
{
	DECLARE_CLASS( CItemWallCharger, CBaseAnimating );
public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn( void );
	void Precache( void );
	void Activate( void );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void UpdateOnRemove( void );
	int ObjectCaps( void ) { return ( BaseClass::ObjectCaps() | FCAP_CONTINUOUS_USE | FCAP_ONLYDIRECT_USE ) & ~FCAP_ACROSS_TRANSITION; }
	STATE GetState( void ) { return m_state == CHARGER_GIVE ? STATE_IN_USE : m_iJuice > 0 ? STATE_ON : STATE_OFF; }
	bool CalcRatio( CBaseEntity *locus, float *result ) override { *result = Level(); return true; }
	bool IsUsefulFor( CBasePlayer *pPlayer ) override { return m_iJuice > 0; }
	bool HandleDoorBlockage( CBaseEntity *door ) override;

	DECLARE_DATADESC();

protected:
	virtual const charger_type_t &Type( void ) const = 0;
	virtual const char *DefaultModel( void ) const = 0;
	virtual const char *SequenceName( int state ) const = 0;
	virtual const sound_script_default_t &DeploySound( void ) const = 0;
	virtual void PrecacheParts( void ) = 0;
	virtual void CreateParts( void ) = 0;
	virtual void RemoveParts( void ) = 0;
	virtual void TurnArm( float yaw ) = 0;	// sets the bone controllers
	virtual float TurnSpeed( void ) const = 0;
	virtual void ShowLevel( bool charging ) = 0;
	virtual void ShowReady( bool ready ) {}

	float Level( void ) const { return m_iJuice / (float)Q_max( Capacity(), 1 ); }

private:
	void WorkThink( void );
	void RechargeThink( void );
	void SetState( int state );
	void LookForPlayer( void );
	bool IsInReach( CBasePlayer *player );
	void AimAt( const Vector &point );
	void Release( void );
	void StopLoop( void );
	void Deny( void );
	bool SequenceDone( void ) const { return m_fSequenceFinished || m_missingSequence; }
	int Capacity( void ) const { return pev->health > 0.0f ? (int)pev->health : Type().Capacity(); }

	int	m_iJuice;
	int	m_state;
	float	m_flNextCharge;
	float	m_flSoundTime;
	float	m_flReleaseTime;	// the player has let go
	bool	m_inUse;
	bool	m_playsLoop;
	bool	m_missingSequence;
	float	m_yaw;
	float	m_goalYaw;
	int	m_collisionType;	// 0: narrow box, smooth movement; 1: box of the model
	string_t	m_iszOnFirstUse;
	string_t	m_iszOnEmpty;
	string_t	m_iszOnRecharged;
};

BEGIN_DATADESC( CItemWallCharger )
	DEFINE_FIELD( m_iJuice, FIELD_INTEGER ),
	DEFINE_FIELD( m_state, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextCharge, FIELD_TIME ),
	DEFINE_FIELD( m_flSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_flReleaseTime, FIELD_TIME ),
	DEFINE_FIELD( m_inUse, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_playsLoop, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_missingSequence, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_yaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_goalYaw, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_collisionType, FIELD_INTEGER, "collision_type" ),
	DEFINE_KEYFIELD( m_iszOnFirstUse, FIELD_STRING, "TriggerOnFirstUse" ),
	DEFINE_KEYFIELD( m_iszOnEmpty, FIELD_STRING, "TriggerOnEmpty" ),
	DEFINE_KEYFIELD( m_iszOnRecharged, FIELD_STRING, "TriggerOnRecharged" ),
	DEFINE_FUNCTION( WorkThink ),
	DEFINE_FUNCTION( RechargeThink ),
END_DATADESC()

void CItemWallCharger::KeyValue( KeyValueData *pkvd )
{
	if( ReadKey( pkvd, "collision_type", m_collisionType )
		|| ReadKey( pkvd, "CustomJuice", pev->health ) || ReadKey( pkvd, "capacity", pev->health )
		|| ReadStringKey( pkvd, "TriggerOnFirstUse", m_iszOnFirstUse )
		|| ReadStringKey( pkvd, "TriggerOnEmpty", m_iszOnEmpty )
		|| ReadStringKey( pkvd, "TriggerOnRecharged", m_iszOnRecharged ))
		return;
	BaseClass::KeyValue( pkvd );
}

void CItemWallCharger::Precache( void )
{
	PRECACHE_MODEL( FStringNull( pev->model ) ? DefaultModel() : GetModel( ));
	Type().Precache();
	PrecacheSoundScript( DeploySound( ));
	PrecacheParts();
}

void CItemWallCharger::Spawn( void )
{
	Precache();
	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = m_collisionType == 1 ? MOVETYPE_NONE : MOVETYPE_FLY;	// others are not interpolated by the client
	SET_MODEL( edict(), FStringNull( pev->model ) ? DefaultModel() : GetModel( ));
	if( !( m_collisionType == 1 ? SetSequenceSafeBox( 1.0f ) : SetSequenceSafeBox( 0.0f, 8.0f )))
		UTIL_SetSize( pev, Vector( -8, -8, 0 ), Vector( 8, 8, 48 ));
	RelinkEntity( TRUE );

	InitBoneControllers();
	m_iJuice = Capacity();
	SetState( m_iJuice > 0 ? CHARGER_REST : CHARGER_EMPTY );
	pev->skin = m_iJuice > 0 ? 0 : 1;
	SetThink( &CItemWallCharger::WorkThink );
	SetNextThink( 0.1 );
}

void CItemWallCharger::Activate( void )
{
	BaseClass::Activate();
	RemoveParts();
	CreateParts();
	ShowLevel( false );
	ShowReady( m_state >= CHARGER_READY && m_state <= CHARGER_STOP );
}

void CItemWallCharger::UpdateOnRemove( void )
{
	StopLoop();
	RemoveParts();
	BaseClass::UpdateOnRemove();
}

void CItemWallCharger::SetState( int state )
{
	m_state = state;
	if( state == CHARGER_DEPLOY )
		EmitSoundScript( DeploySound().name );
	else if( state == CHARGER_READY || state == CHARGER_START )
		ShowReady( true );
	else if( state == CHARGER_RETRACT )
		ShowReady( false );

	const int sequence = LookupSequence( SequenceName( state ));
	m_missingSequence = sequence < 0;
	pev->sequence = Q_max( sequence, 0 );
	pev->frame = 0;
	ResetSequenceInfo();
}

void CItemWallCharger::WorkThink( void )
{
	StudioFrameAdvance();
	SetNextThink( 0.1 );

	m_yaw = UTIL_Approach( m_goalYaw, m_yaw, TurnSpeed( ));
	TurnArm( m_yaw );

	if( !m_inUse )
		LookForPlayer();
	else if( m_flReleaseTime <= gpGlobals->time )
		Release();
}

bool CItemWallCharger::IsInReach( CBasePlayer *player )
{
	if( !player || !player->IsAlive() || !Type().IsAllowed( player ))
		return false;
	Vector nearest;
	const Vector center = Center();
	for( int i = 0; i < 3; i++ )
		nearest[i] = bound( player->pev->absmin[i], center[i], player->pev->absmax[i] );
	if(( nearest - center ).Length() > PLAYER_SEARCH_RADIUS )
		return false;
	UTIL_MakeVectors( GetAbsAngles( ));
	return DotProduct( player->GetAbsOrigin() - GetAbsOrigin(), gpGlobals->v_forward ) >= 0.0f;	// not behind the wall
}

void CItemWallCharger::LookForPlayer( void )
{
	if( m_state == CHARGER_EMPTY )
		return;

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if( !IsInReach( player ))
			continue;
		AimAt( player->GetAbsOrigin( ));
		if( m_state == CHARGER_REST || m_state == CHARGER_RETRACT )
			SetState( CHARGER_DEPLOY );
		else if( m_state != CHARGER_READY && SequenceDone( ))
			SetState( CHARGER_READY );
		return;
	}

	if( m_state == CHARGER_RETRACT )
	{
		m_goalYaw = SequenceDone() ? 0.0f : m_yaw * 0.75f;
		if( SequenceDone( ))
			SetState( CHARGER_REST );
	}
	else if( m_state != CHARGER_REST )
	{
		SetState( CHARGER_RETRACT );
	}
}

void CItemWallCharger::AimAt( const Vector &point )
{
	m_goalYaw = UTIL_AngleDistance( UTIL_VecToYaw( point - GetAbsOrigin( )), GetAbsAngles().y );
}

void CItemWallCharger::StopLoop( void )
{
	if( m_playsLoop )
		StopSoundScript( Type().loop.name );
	m_playsLoop = false;
}

void CItemWallCharger::Deny( void )
{
	if( m_flSoundTime > gpGlobals->time )
		return;
	m_flSoundTime = gpGlobals->time + 0.62f;
	EmitSoundScript( Type().deny.name );
}

void CItemWallCharger::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !pActivator || !pActivator->IsPlayer() || pCaller != pActivator )
		return;

	CBasePlayer *player = (CBasePlayer *)pActivator;
	if( m_iJuice <= 0 || !Type().IsAllowed( player ) || Type().Missing( player ) <= 0.0f )
	{
		StopLoop();
		ShowLevel( false );
		Deny();
		return;
	}
	if( m_state < CHARGER_DEPLOY || m_state > CHARGER_GIVE )
		return;	// the arm is not there yet

	if( m_flNextCharge >= gpGlobals->time )
	{
		m_flReleaseTime = gpGlobals->time + 0.25f;
		return;
	}
	m_flNextCharge = gpGlobals->time + 0.1f;
	m_flReleaseTime = gpGlobals->time + 0.25f;
	m_inUse = true;
	AimAt( player->GetAbsOrigin( ));

	if( m_state == CHARGER_DEPLOY || m_state == CHARGER_READY )
	{
		SetState( CHARGER_START );
		m_flSoundTime = gpGlobals->time + 0.56f;
		EmitSoundScript( Type().start.name );
	}
	else if( m_state == CHARGER_START && SequenceDone( ))
	{
		SetState( CHARGER_GIVE );
	}
	if( m_state == CHARGER_GIVE && !m_playsLoop && m_flSoundTime <= gpGlobals->time )
	{
		m_playsLoop = true;
		EmitSoundScript( Type().loop.name );
	}

	m_iJuice -= Type().Charge( player, m_iJuice );
	ShowLevel( true );
	if( !FStringNull( m_iszOnFirstUse ))
	{
		const string_t target = m_iszOnFirstUse;
		m_iszOnFirstUse = NULL_STRING;
		UTIL_FireTargets( target, player, this, USE_TOGGLE );
	}
	if( m_iJuice <= 0 )
	{
		pev->skin = 1;
		m_flReleaseTime = gpGlobals->time;
		if( !FStringNull( m_iszOnEmpty ))
			UTIL_FireTargets( m_iszOnEmpty, player, this, USE_TOGGLE );
	}
}

// the way back after the player has let go
void CItemWallCharger::Release( void )
{
	switch( m_state )
	{
	case CHARGER_START:
	case CHARGER_GIVE:
		StopLoop();
		ShowLevel( false );
		SetState( CHARGER_STOP );
		break;
	case CHARGER_STOP:
		if( !SequenceDone( ))
			break;
		SetState( m_iJuice > 0 ? CHARGER_READY : CHARGER_RETRACT );
		if( m_iJuice > 0 )
			m_inUse = false;
		break;
	case CHARGER_RETRACT:
		m_goalYaw = m_yaw * 0.75f;
		if( !SequenceDone( ))
			break;
		m_yaw = m_goalYaw = 0.0f;
		TurnArm( 0.0f );
		m_inUse = false;
		SetState( CHARGER_EMPTY );
		if( Type().RechargeTime() > 0.0f )
		{
			SetThink( &CItemWallCharger::RechargeThink );
			SetNextThink( Type().RechargeTime( ));
		}
		break;
	default:
		m_inUse = false;
		break;
	}
}

void CItemWallCharger::RechargeThink( void )
{
	EmitSoundScript( Type().recharge.name );
	m_iJuice = Capacity();
	pev->skin = 0;
	ShowLevel( false );
	SetState( CHARGER_REST );
	SetThink( &CItemWallCharger::WorkThink );
	SetNextThink( 0.1 );
	if( !FStringNull( m_iszOnRecharged ))
		UTIL_FireTargets( m_iszOnRecharged, this, this, USE_TOGGLE );
}

// the narrow box is a guess, it can reach into a door beside the charger
bool CItemWallCharger::HandleDoorBlockage( CBaseEntity *door )
{
	if( pev->maxs.x < 4.0f || m_collisionType == 1 )
		return false;
	const Vector half( 0.5f, 0.5f, 1.0f );
	UTIL_SetSize( pev, pev->mins * half, pev->maxs * half );
	ALERT( at_console, "%s is blocking the door \"%s\", its box becomes smaller\n", GetClassname(), door->GetTargetname( ));
	return true;
}

class CItemHealthCharger : public CItemWallCharger
{
	DECLARE_CLASS( CItemHealthCharger, CItemWallCharger );

	const charger_type_t &Type( void ) const override { return g_healthCharger; }
	const char *DefaultModel( void ) const override { return "models/health_charger_body.mdl"; }
	const sound_script_default_t &DeploySound( void ) const override { return SOUND_HEALTH_DEPLOY; }
	const char *SequenceName( int state ) const override
	{
		static const char *names[CHARGER_STATES] = { "still", "deploy", "prep_shot", "give_shot", "shot_idle", "retract_shot", "retract_arm", "inactive" };
		return names[state];
	}
	float TurnSpeed( void ) const override { return 15.0f; }
	void TurnArm( float yaw ) override
	{
		SetBoneController( 0, yaw );	// arm
		SetBoneController( 1, yaw );	// camera
	}

	void PrecacheParts( void ) override { PrecacheVisual( VISUAL_TANK ); }
	void CreateParts( void ) override { m_hTank = CChargerPart::Create( this, "item_healthcharger_jar", VISUAL_TANK ); }
	void RemoveParts( void ) override
	{
		UTIL_Remove( m_hTank );
		m_hTank = NULL;
	}
	void ShowLevel( bool charging ) override
	{
		if( CChargerPart *tank = (CChargerPart *)(CBaseEntity *)m_hTank )
		{
			tank->SetSloshing( charging );
			tank->SetLevel( Level( ));
		}
	}

	EHANDLE	m_hTank;
};

class CItemRecharge : public CItemWallCharger
{
	DECLARE_CLASS( CItemRecharge, CItemWallCharger );

	enum { CONTROLLER_CAMERA, CONTROLLER_COIL1, CONTROLLER_COIL2, CONTROLLER_ARM };

	const charger_type_t &Type( void ) const override { return g_suitCharger; }
	const char *DefaultModel( void ) const override { return "models/hev.mdl"; }
	const sound_script_default_t &DeploySound( void ) const override { return SOUND_SUIT_DEPLOY; }
	const char *SequenceName( int state ) const override
	{
		static const char *names[CHARGER_STATES] = { "rest", "deploy", "prep_charge", "give_charge", "charge_idle", "retract_charge", "retract_arm", "rest" };
		return names[state];
	}
	float TurnSpeed( void ) const override { return 10.0f; }
	void TurnArm( float yaw ) override
	{
		SetBoneController( CONTROLLER_ARM, yaw );
		SetBoneController( CONTROLLER_CAMERA, yaw );
	}

	void PrecacheParts( void ) override
	{
		PrecacheVisual( VISUAL_GLASS );
		PrecacheVisual( VISUAL_BEAM );
	}
	void CreateParts( void ) override
	{
		m_hGlass = CChargerPart::Create( this, "item_recharge_glass", VISUAL_GLASS );
		if( CBeam *beam = CreateBeamFromVisual( GetVisual( VISUAL_BEAM )))
		{
			SetBits( beam->pev->spawnflags, SF_BEAM_TEMPORARY );
			beam->EntsInit( entindex(), entindex( ));
			beam->SetStartAttachment( 3 );
			beam->SetEndAttachment( 4 );
			m_hBeam = beam;
		}
	}
	void RemoveParts( void ) override
	{
		UTIL_Remove( m_hGlass );
		UTIL_Remove( m_hBeam );
		m_hGlass = m_hBeam = NULL;
	}
	void ShowLevel( bool charging ) override
	{
		SetBoneController( CONTROLLER_COIL1, 360.0f - Level() * 360.0f );
		SetBoneController( CONTROLLER_COIL2, Level() * 360.0f );
	}
	void ShowReady( bool ready ) override
	{
		if( CBaseEntity *beam = m_hBeam )
		{
			if( ready )
				ClearBits( beam->pev->effects, EF_NODRAW );
			else
				SetBits( beam->pev->effects, EF_NODRAW );
		}
	}

	EHANDLE	m_hGlass, m_hBeam;
};

LINK_ENTITY_TO_CLASS( item_healthcharger, CItemHealthCharger );
LINK_ENTITY_TO_CLASS( item_recharge, CItemRecharge );
