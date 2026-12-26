/*
motion_manager.cpp - moves and turns entities by values of the map logic, each frame
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "locus.h"

#define SF_MOTION_DEBUG		BIT( 0 )
#define SF_MOTION_TRIGGER_MODE	BIT( 4 )
#define SF_MOTION_START_ON		BIT( 5 )

enum { POSITION_SET = 0, POSITION_OFFSET, POSITION_VELOCITY, POSITION_ACCELERATE, POSITION_FOLLOW };
enum { FACE_DIRECTION = 0, FACE_ROTATE, FACE_ROTATE_ANGLES, FACE_AVELOCITY, FACE_COPY_ANGLES };

static bool IsActivatorName( string_t name )
{
	return !FStringNull( name ) && ( FStrEq( STRING( name ), "*locus" ) || FStrEq( STRING( name ), "!activator" ));
}

// one for each moved entity, thinks every frame
class CMotionThread : public CPointEntity
{
	DECLARE_CLASS( CMotionThread, CPointEntity );
public:
	int ObjectCaps( void ) override { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void MotionThink( void );

	DECLARE_DATADESC();

	string_t	m_position = 0;
	int	m_positionMode = 0;
	string_t	m_facing = 0;
	int	m_facingMode = 0;
	EHANDLE	m_hLocus;
	EHANDLE	m_hMoved;

private:
	bool Move( CBaseEntity *entity );
	bool Turn( CBaseEntity *entity );
	void SetVelocityOf( CBaseEntity *entity, const Vector &velocity );
};

LINK_ENTITY_TO_CLASS( motion_thread, CMotionThread );

BEGIN_DATADESC( CMotionThread )
	DEFINE_FIELD( m_position, FIELD_STRING ),
	DEFINE_FIELD( m_positionMode, FIELD_INTEGER ),
	DEFINE_FIELD( m_facing, FIELD_STRING ),
	DEFINE_FIELD( m_facingMode, FIELD_INTEGER ),
	DEFINE_FIELD( m_hLocus, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hMoved, FIELD_EHANDLE ),
	DEFINE_FUNCTION( MotionThink ),
END_DATADESC()

void CMotionThread::SetVelocityOf( CBaseEntity *entity, const Vector &velocity )
{
	entity->SetAbsVelocity( velocity );
	if( entity->m_iActorType == ACTOR_DYNAMIC )
		WorldPhysic->SetVelocity( entity, velocity );
}

bool CMotionThread::Move( CBaseEntity *entity )
{
	if( FStringNull( m_position ))
		return true;

	const bool isPoint = m_positionMode == POSITION_SET || m_positionMode == POSITION_FOLLOW;
	Vector value;

	if( isPoint ? !TryCalcLocus_Position( this, m_hLocus, STRING( m_position ), value )
		: !TryCalcLocus_Velocity( this, m_hLocus, STRING( m_position ), value ))
		return false;

	switch( m_positionMode )
	{
	case POSITION_OFFSET:
		value = entity->GetAbsOrigin() + value * gpGlobals->frametime;
	case POSITION_SET:
		if( value != entity->GetAbsOrigin( ))
			entity->Teleport( &value, NULL, NULL );
		ClearBits( entity->pev->flags, FL_ONGROUND );
		break;
	case POSITION_VELOCITY:
		SetVelocityOf( entity, value );
		break;
	case POSITION_ACCELERATE:
		SetVelocityOf( entity, entity->GetAbsVelocity() + value * gpGlobals->frametime );
		break;
	case POSITION_FOLLOW:
		SetVelocityOf( entity, value - entity->GetAbsOrigin( ));
		break;
	}
	return true;
}

bool CMotionThread::Turn( CBaseEntity *entity )
{
	if( FStringNull( m_facing ))
		return true;

	Vector value, angles = entity->GetAbsAngles();

	switch( m_facingMode )
	{
	case FACE_DIRECTION:
	case FACE_ROTATE:
		if( !TryCalcLocus_Velocity( this, m_hLocus, STRING( m_facing ), value ))
			return false;
		if( value == g_vecZero )
			return true;	// no direction
		value = UTIL_VecToAngles( value );
		angles = m_facingMode == FACE_DIRECTION ? value : angles + value * gpGlobals->frametime;
		break;
	case FACE_ROTATE_ANGLES:
	case FACE_AVELOCITY:
		if( !TryCalcLocus_Velocity( this, m_hLocus, STRING( m_facing ), value ))
			return false;
		if( m_facingMode == FACE_AVELOCITY )
		{
			entity->SetLocalAvelocity( value );
			return true;
		}
		angles += value * gpGlobals->frametime;
		break;
	case FACE_COPY_ANGLES:
	{
		CBaseEntity *source = UTIL_FindEntityByTargetname( NULL, STRING( m_facing ), m_hLocus );
		if( !source )
		{
			ALERT( at_error, "motion_manager \"%s\": no entity \"%s\"\n", GetTargetname(), STRING( m_facing ));
			return false;
		}
		angles = source->GetAbsAngles();
		break;
	}
	}

	if( angles != entity->GetAbsAngles( ))
		entity->Teleport( NULL, &angles, NULL );
	return true;
}

void CMotionThread::MotionThink( void )
{
	CBaseEntity *entity = m_hMoved;
	const bool needsLocus = IsActivatorName( m_position ) || IsActivatorName( m_facing );

	if( !entity || ( needsLocus && m_hLocus == NULL ))
	{
		UTIL_Remove( this );
		return;
	}

	const bool moved = Move( entity );
	const bool turned = Turn( entity );

	// a missing value is reported, so do not ask for it again in every frame
	SetNextThink( moved && turned ? 0.001f : 1.0f );
}

class CMotionManager : public CPointEntity
{
	DECLARE_CLASS( CMotionManager, CPointEntity );
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Activate( void ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void UpdateOnRemove( void ) override;
	STATE GetState( void ) override { return m_active ? STATE_ON : STATE_OFF; }

	DECLARE_DATADESC();

private:
	void Start( CBaseEntity *pActivator );
	void Stop( void );

	string_t	m_position = 0;
	int	m_positionMode = 0;
	string_t	m_facing = 0;
	int	m_facingMode = 0;
	bool	m_activated = false;
	bool	m_active = false;
};

LINK_ENTITY_TO_CLASS( motion_manager, CMotionManager );

BEGIN_DATADESC( CMotionManager )
	DEFINE_KEYFIELD( m_position, FIELD_STRING, "m_iszPosition" ),
	DEFINE_KEYFIELD( m_positionMode, FIELD_INTEGER, "m_iPosMode" ),
	DEFINE_KEYFIELD( m_facing, FIELD_STRING, "m_iszFacing" ),
	DEFINE_KEYFIELD( m_facingMode, FIELD_INTEGER, "m_iFaceMode" ),
	DEFINE_FIELD( m_activated, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_active, FIELD_BOOLEAN ),
END_DATADESC()

void CMotionManager::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "m_iszPosition" ))
		m_position = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iPosMode" ))
		m_positionMode = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iszFacing" ))
		m_facing = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "m_iFaceMode" ))
		m_facingMode = Q_atoi( pkvd->szValue );
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CMotionManager::Activate( void )
{
	if( m_activated )
		return;
	m_activated = true;

	// nobody could trigger one without a name
	if( FStringNull( pev->targetname ) || FBitSet( pev->spawnflags, SF_MOTION_START_ON ))
		Use( this, this, USE_ON, 0.0f );
}

void CMotionManager::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( FBitSet( pev->spawnflags, SF_MOTION_TRIGGER_MODE ))
	{
		const bool on = useType == USE_ON ? true : useType == USE_OFF ? false : !m_active;
		if( on == m_active )
			return;
		Stop();
		if( on )
			Start( pActivator );
		return;
	}

	// without the flag "on" adds further threads and "toggle" starts anew
	if( useType == USE_OFF || useType == USE_TOGGLE )
		Stop();
	if( useType == USE_ON || useType == USE_TOGGLE )
		Start( pActivator );
}

void CMotionManager::Start( CBaseEntity *pActivator )
{
	CBaseEntity *entity = NULL;
	const char *name = FStringNull( pev->target ) ? "*locus" : GetTarget();

	while(( entity = UTIL_FindEntityByTargetname( entity, name, pActivator )) != NULL )
	{
		CMotionThread *thread = GetClassPtr((CMotionThread *)NULL );
		thread->pev->classname = MAKE_STRING( "motion_thread" );
		thread->pev->targetname = pev->targetname;
		thread->pev->owner = edict();
		thread->m_position = m_position;
		thread->m_positionMode = m_positionMode;
		thread->m_facing = m_facing;
		thread->m_facingMode = m_facingMode;
		thread->m_hLocus = pActivator;
		thread->m_hMoved = entity;
		thread->SetThink( &CMotionThread::MotionThink );
		thread->SetNextThink( 0.001f );
		m_active = true;

		if( FBitSet( pev->spawnflags, SF_MOTION_DEBUG ))
			ALERT( at_console, "motion_manager \"%s\" moves %s \"%s\"\n", GetTargetname(), entity->GetClassname(), entity->GetTargetname( ));
	}

	if( !m_active )
		ALERT( at_error, "motion_manager \"%s\": no entity \"%s\"\n", GetTargetname(), name );
}

void CMotionManager::Stop( void )
{
	CBaseEntity *thread = NULL;

	while(( thread = UTIL_FindEntityByClassname( thread, "motion_thread" )) != NULL )
	{
		if( thread->pev->owner == edict( ))
			UTIL_Remove( thread );
	}
	m_active = false;
}

void CMotionManager::UpdateOnRemove( void )
{
	Stop();
	BaseClass::UpdateOnRemove();
}
