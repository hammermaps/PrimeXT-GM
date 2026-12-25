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
#include "op4mortar.h"
#include "player.h"
#include "soundent.h"
#include "entity_templates.h"
#include "skill_values.h"
#include "visuals.h"

#define SF_MORTAR_ACTIVE		BIT( 0 )
#define SF_MORTAR_LINE_OF_SIGHT	BIT( 4 )
#define SF_MORTAR_CONTROLLABLE	BIT( 5 )

static const sound_script_default_t SOUND_FLY = { "Op4Mortar.Fly", CHAN_VOICE, { "weapons/ofmortar.wav" }, PITCH_NORM, { 0.8f, 0.9f }, ATTN_NONE };
static const sound_script_default_t SOUND_ROTATE = { "Op4Mortar.Rotate", CHAN_ITEM, { "player/pl_grate1.wav" } };
static const sound_script_default_t SOUND_LAUNCH = { "Op4Mortar.Launch", CHAN_VOICE, { "weapons/mortarhit.wav" }, PITCH_NORM, 1.0f, ATTN_NONE };
static const visual_default_t VISUAL_TRAIL = visual_default_t( "Op4Mortar.Trail" ).Model( "sprites/wep_smoke_01.spr" )
	.RenderMode( kRenderTransAlpha ).Color( 255, 255, 255 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation );

//=========================================================
// shell
//=========================================================
LINK_ENTITY_TO_CLASS( mortar_shell, CMortarShell );

BEGIN_DATADESC( CMortarShell )
	DEFINE_FIELD( m_trailEnd, FIELD_TIME ),
	DEFINE_FIELD( m_dangerSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_whistled, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( FlyThink ),
	DEFINE_FUNCTION( ShellTouch ),
END_DATADESC()

void CMortarShell::Precache( void )
{
	if( FStringNull( pev->model ))
		pev->model = MAKE_STRING( "models/mortarshell.mdl" );
	PRECACHE_MODEL( GetModel( ));
	PrecacheVisual( VISUAL_TRAIL );
	PrecacheSoundScript( SOUND_FLY );
}

void CMortarShell::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "mortar_shell" );
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;
	pev->gravity = 1.0f;
	pev->dmg = SkillValue( "op4mortar" );
	SET_MODEL( edict(), GetModel( ));
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	RelinkEntity( TRUE );

	m_trailEnd = gpGlobals->time + 0.2f;
	m_dangerSoundTime = gpGlobals->time + 0.7f;
	SetTouch( &CMortarShell::ShellTouch );
	SetThink( &CMortarShell::FlyThink );
	pev->nextthink = gpGlobals->time + 0.01f;
}

CMortarShell *CMortarShell::Shoot( CBaseEntity *owner, const Vector &origin, const Vector &velocity )
{
	CMortarShell *shell = GetClassPtr( (CMortarShell *)NULL );
	UTIL_SetOrigin( shell, origin );
	shell->pev->owner = owner->edict();
	EntityTemplates_Inherit( shell, owner );
	shell->Spawn();
	shell->SetAbsVelocity( velocity );
	shell->PointForward();
	return shell;
}

void CMortarShell::PointForward( void )
{
	// the model stands upright
	SetAbsAngles( UTIL_VecToAngles( GetAbsVelocity( )) + Vector( 90.0f, 0.0f, 0.0f ));
}

void CMortarShell::FlyThink( void )
{
	PointForward();
	if( gpGlobals->time <= m_trailEnd )
	{
		SendVisualSpray( GetAbsOrigin(), Vector( 0.0f, 0.0f, 1.0f ), GetVisual( VISUAL_TRAIL ), 1, 12, 120 );
		pev->nextthink = gpGlobals->time + 0.01f;
		return;
	}

	if( !m_whistled && GetAbsVelocity().z < 20.0f )
	{
		m_whistled = true;
		EmitSoundScript( SOUND_FLY.name );
	}
	if( m_dangerSoundTime <= gpGlobals->time )
	{
		CSoundEnt::InsertSound( bits_SOUND_DANGER, GetAbsOrigin() + GetAbsVelocity() * 0.5f, (int)( pev->dmg * 2.5f ), 0.2f );
		m_dangerSoundTime = gpGlobals->time + 0.2f;
	}
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CMortarShell::ShellTouch( CBaseEntity *pOther )
{
	pev->enemy = pOther->edict();
	const Vector direction = GetAbsVelocity().Normalize();
	const Vector start = GetAbsOrigin() - direction * 32.0f;

	TraceResult tr;
	UTIL_TraceLine( start, start + direction * 64.0f, ignore_monsters, edict(), &tr );
	Explode( &tr, DMG_BLAST );
}

//=========================================================
// mortar
//=========================================================
LINK_ENTITY_TO_CLASS( op4mortar, COp4Mortar );

BEGIN_DATADESC( COp4Mortar )
	DEFINE_KEYFIELD( m_velocity, FIELD_INTEGER, "mortar_velocity" ),
	DEFINE_KEYFIELD( m_minYaw, FIELD_INTEGER, "h_min" ),
	DEFINE_KEYFIELD( m_maxYaw, FIELD_INTEGER, "h_max" ),
	DEFINE_KEYFIELD( m_minRange, FIELD_FLOAT, "mindist" ),
	DEFINE_KEYFIELD( m_maxRange, FIELD_FLOAT, "maxdist" ),
	DEFINE_KEYFIELD( m_fireDelay, FIELD_FLOAT, "firedelay" ),
	DEFINE_FIELD( m_gunAngles, FIELD_VECTOR ),
	DEFINE_FIELD( m_idealVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( m_turnTime, FIELD_TIME ),
	DEFINE_FIELD( m_fireTime, FIELD_TIME ),
	DEFINE_FIELD( m_aimTime, FIELD_TIME ),
	DEFINE_FIELD( m_searchTime, FIELD_TIME ),
	DEFINE_FUNCTION( MortarThink ),
END_DATADESC()

void COp4Mortar::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "mortar_velocity" ))
		m_velocity = atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "h_min" ))
		m_minYaw = atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "h_max" ))
		m_maxYaw = atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "mindist" ))
		m_minRange = atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "maxdist" ))
		m_maxRange = atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "firedelay" ))
		m_fireDelay = atof( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void COp4Mortar::Precache( void )
{
	if( FStringNull( pev->model ))
		pev->model = MAKE_STRING( "models/mortar.mdl" );
	PRECACHE_MODEL( GetModel( ));
	PrecacheSoundScript( SOUND_ROTATE );
	PrecacheSoundScript( SOUND_LAUNCH );
	UTIL_PrecacheOther( "mortar_shell" );
}

void COp4Mortar::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), GetModel( ));
	if( !pev->health )
		pev->health = 1.0f;
	if( m_fireDelay < 0.5f )
		m_fireDelay = 5.0f;
	if( m_minRange <= 0.0f )
		m_minRange = 128.0f;
	if( m_maxRange <= 0.0f )
		m_maxRange = 2048.0f;

	pev->sequence = LookupSequence( "idle" );
	pev->frame = 0.0f;
	ResetSequenceInfo();
	InitBoneControllers();

	m_turnTime = m_fireTime = m_aimTime = gpGlobals->time;
	SetThink( &COp4Mortar::MortarThink );
	pev->nextthink = gpGlobals->time + 0.01f;
}

STATE COp4Mortar::GetState( void )
{
	return FBitSet( pev->spawnflags, SF_MORTAR_ACTIVE ) ? STATE_ON : STATE_OFF;
}

void COp4Mortar::Rotate( float pitch, float yaw )
{
	const Vector previous = m_gunAngles;
	m_gunAngles.x = bound( 10.0f, m_gunAngles.x + pitch, 90.0f );
	m_gunAngles.y = bound( (float)m_minYaw, m_gunAngles.y + yaw, (float)Q_max( m_minYaw, m_maxYaw ));
	SetBoneController( 0, m_gunAngles.x );
	SetBoneController( 1, m_gunAngles.y );

	if( m_gunAngles != previous && gpGlobals->time > m_soundTime )
	{
		EmitSoundScript( SOUND_ROTATE.name );
		m_soundTime = gpGlobals->time + 0.24f;
	}
}

void COp4Mortar::Turn( int axis, int direction )
{
	if( gpGlobals->time - m_turnTime < 0.06f )
		return;
	m_turnTime = gpGlobals->time;
	Rotate( axis == AXIS_VERTICAL ? 3.0f * direction : 0.0f, axis == AXIS_HORIZONTAL ? 3.0f * direction : 0.0f );
}

void COp4Mortar::TurnToTarget( void )
{
	const Vector ideal = UTIL_VecToAngles( m_idealVelocity );
	// the barrel points to the back of the model
	const float pitch = UTIL_AngleDiff( -ideal.x, m_gunAngles.x );
	const float yaw = UTIL_AngleDiff( ideal.y, GetAbsAngles().y + 180.0f + m_gunAngles.y );
	const auto step = []( float difference ) { return fabs( difference ) < 3.0f ? 0.0f : difference > 0.0f ? 3.0f : -3.0f; };
	Rotate( step( pitch ), step( yaw ));
}

void COp4Mortar::MortarThink( void )
{
	const float interval = StudioFrameAdvance();
	if( m_fSequenceFinished && pev->sequence != LookupSequence( "idle" ))
	{
		pev->sequence = LookupSequence( "idle" );
		pev->frame = 0.0f;
		ResetSequenceInfo();
	}
	DispatchAnimEvents( interval );
	pev->nextthink = gpGlobals->time + 0.1f;

	if( !FBitSet( pev->spawnflags, SF_MORTAR_ACTIVE ))
		return;

	if( m_hEnemy == NULL || m_searchTime <= gpGlobals->time )
	{
		if( CBaseEntity *enemy = FindTarget( ))
			m_hEnemy = enemy;
		m_searchTime = gpGlobals->time + 1.0f;
	}

	CBaseEntity *enemy = m_hEnemy;
	if( !enemy )
		return;
	const float distance = ( enemy->GetAbsOrigin() - GetAbsOrigin( )).Length();
	if( !enemy->IsAlive() || distance < m_minRange || distance > m_maxRange )
	{
		m_hEnemy = NULL;
		return;
	}

	if( gpGlobals->time - m_aimTime > 0.5f )
	{
		Vector muzzle, angles;
		GetAttachment( 0, muzzle, angles );
		m_idealVelocity = VecCheckThrow( pev, muzzle, enemy->GetAbsOrigin(), m_velocity / 2 );
		m_aimTime = gpGlobals->time;
	}

	if( m_idealVelocity == g_vecZero )
	{
		m_fireTime = gpGlobals->time;	// cannot reach the enemy
		return;
	}
	TurnToTarget();
	if( gpGlobals->time - m_fireTime > m_fireDelay )
	{
		Fire( this, m_idealVelocity.Length( ));
		m_fireTime = gpGlobals->time;
	}
}

int COp4Mortar::IRelationship( CBaseEntity *pTarget )
{
	if( m_iClass )
		return BaseClass::IRelationship( pTarget );
	return pTarget && pTarget->IsPlayer() ? R_HT : R_NO;
}

CBaseEntity *COp4Mortar::FindTarget( void )
{
	Vector muzzle, angles;
	GetAttachment( 0, muzzle, angles );

	const Vector range( m_maxRange, m_maxRange, m_maxRange );
	CBaseEntity *list[128], *best = NULL;
	const int count = UTIL_EntitiesInBox( list, ARRAYSIZE( list ), GetAbsOrigin() - range, GetAbsOrigin() + range, m_iClass ? FL_CLIENT|FL_MONSTER : FL_CLIENT );
	int bestRelation = R_DL;
	float bestDistance = m_maxRange;

	for( int i = 0; i < count; i++ )
	{
		CBaseEntity *entity = list[i];
		const int relation = IRelationship( entity );
		const float distance = ( entity->GetAbsOrigin() - GetAbsOrigin( )).Length();
		if( relation < bestRelation || !entity->IsAlive() || FBitSet( entity->pev->flags, FL_NOTARGET ) || distance < m_minRange || distance > m_maxRange )
			continue;
		if( relation == bestRelation && distance > bestDistance )
			continue;
		if( FBitSet( pev->spawnflags, SF_MORTAR_LINE_OF_SIGHT ))
		{
			TraceResult tr;
			UTIL_TraceLine( muzzle, entity->EyePosition(), dont_ignore_monsters, edict(), &tr );
			if( tr.pHit != entity->edict( ))
				continue;
		}
		best = entity;
		bestRelation = relation;
		bestDistance = distance;
	}
	return best;
}

void COp4Mortar::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	const bool active = FBitSet( pev->spawnflags, SF_MORTAR_ACTIVE );
	if( useType == USE_TOGGLE && ( !pActivator || pActivator->IsPlayer( )) && !active && FBitSet( pev->spawnflags, SF_MORTAR_CONTROLLABLE ))
	{
		Fire( pActivator ? pActivator : this, m_velocity );
		return;
	}
	if( !ShouldToggle( useType, active ))
		return;

	pev->spawnflags ^= SF_MORTAR_ACTIVE;
	m_fireTime = 0.0f;
	m_aimTime = gpGlobals->time;
	m_idealVelocity = g_vecZero;
	m_hEnemy = NULL;
}

void COp4Mortar::Fire( CBaseEntity *owner, float speed )
{
	EmitSoundScript( SOUND_LAUNCH.name );
	UTIL_ScreenShake( GetAbsOrigin(), 12.0f, 100.0f, 2.0f, 1000.0f );

	Vector muzzle, angles;
	GetAttachment( 0, muzzle, angles );
	UTIL_MakeVectors( Vector( m_gunAngles.x, GetAbsAngles().y + m_gunAngles.y, 0.0f ));
	CMortarShell *shell = CMortarShell::Shoot( owner, muzzle, -gpGlobals->v_forward * speed );
	EntityTemplates_Inherit( shell, this );	// the player may be the owner

	pev->sequence = LookupSequence( "fire" );
	pev->frame = 0.0f;
	ResetSequenceInfo();
}

//=========================================================
// brush the player uses to turn the mortar
//=========================================================
class COp4MortarController : public CBaseToggle
{
	DECLARE_CLASS( COp4MortarController, CBaseToggle );
public:
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int ObjectCaps( void ) { return FCAP_CONTINUOUS_USE; }

	DECLARE_DATADESC();

private:
	int	m_axis;
	int	m_direction;
	float	m_lastUse;
};

LINK_ENTITY_TO_CLASS( func_op4mortarcontroller, COp4MortarController );

BEGIN_DATADESC( COp4MortarController )
	DEFINE_KEYFIELD( m_axis, FIELD_INTEGER, "mortar_axis" ),
	DEFINE_FIELD( m_direction, FIELD_INTEGER ),
	DEFINE_FIELD( m_lastUse, FIELD_TIME ),
END_DATADESC()

void COp4MortarController::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "mortar_axis" ))
	{
		m_axis = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
		BaseClass::KeyValue( pkvd );
}

void COp4MortarController::Spawn( void )
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_PUSH;
	SET_MODEL( edict(), GetModel( ));
	RelinkEntity( TRUE );
	m_direction = -1;
}

void COp4MortarController::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	// every new use turns it the other way
	if( pCaller && pCaller->IsPlayer( ))
	{
		if( FBitSet( static_cast<CBasePlayer *>( pCaller )->m_afButtonPressed, IN_USE ))
			m_direction = -m_direction;
	}
	else if( gpGlobals->time - m_lastUse > 0.5f )
		m_direction = -m_direction;
	m_lastUse = gpGlobals->time;

	CBaseEntity *target = UTIL_FindEntityByTargetname( NULL, STRING( pev->target ));
	if( !target )
		return;
	if( FClassnameIs( target->pev, "op4mortar" ))
		static_cast<COp4Mortar *>( target )->Turn( m_axis, m_direction );
	else
		ALERT( at_warning, "%s: \"%s\" is no op4mortar\n", GetClassname(), STRING( pev->target ));
}
