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
#include "player.h"
#include "trains.h"
#include "func_vehicle.h"

#define SF_VEHICLE_NOPITCH		1
#define SF_VEHICLE_NOCONTROL	2
#define SF_VEHICLE_PASSABLE		8

// an engine that was left behind: the body may not differ more from the brush than this
#define VEHICLE_MAX_LAG		32.0f

LINK_ENTITY_TO_CLASS( func_vehicle, CFuncVehicle );

BEGIN_DATADESC( CFuncVehicle )
	DEFINE_FIELD( m_hDriver, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hProxy, FIELD_EHANDLE ),
	DEFINE_FIELD( m_iszProxyName, FIELD_STRING ),
	DEFINE_FIELD( m_iszEngineSound, FIELD_STRING ),
	DEFINE_FIELD( m_iszBrakeSound, FIELD_STRING ),
	DEFINE_FIELD( m_iszIgnitionSound, FIELD_STRING ),
	DEFINE_FIELD( m_flLength, FIELD_FLOAT ),
	DEFINE_FIELD( m_flWidth, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHeight, FIELD_FLOAT ),
	DEFINE_FIELD( m_flStartSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flReverseSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAcceleration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDeceleration, FIELD_FLOAT ),
	DEFINE_FIELD( m_flVolume, FIELD_FLOAT ),
	DEFINE_FIELD( m_flRideHeight, FIELD_FLOAT ),
	DEFINE_FIELD( m_iSounds, FIELD_INTEGER ),
	DEFINE_FIELD( m_vecControlMins, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecControlMaxs, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecSeat, FIELD_VECTOR ),
	DEFINE_FIELD( m_fStopSoundAtHalt, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( Place ),
	DEFINE_FUNCTION( DriveThink ),
END_DATADESC()

void CFuncVehicle::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "length" ))
		m_flLength = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "width" ))
		m_flWidth = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "height" ))
		m_flHeight = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "startspeed" ))
		m_flStartSpeed = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "sounds" ))
		m_iSounds = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "volume" ))
		m_flVolume = Q_atof( pkvd->szValue ) * 0.1f;
	else if( FStrEq( pkvd->szKeyName, "acceleration" ))
		m_flAcceleration = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "reverse_speed" ))
		m_flReverseSpeed = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "deceleration" ))
		m_flDeceleration = Q_atof( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "stop_sound_at_halt" ))
		m_fStopSoundAtHalt = Q_atoi( pkvd->szValue ) != 0;
	else if( FStrEq( pkvd->szKeyName, "brake_sound" ))
		m_iszBrakeSound = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "ignition_sound" ))
		m_iszIgnitionSound = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "touch_proxy_name" ))
		m_iszProxyName = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "bank" ))
	{
		// the suspension leans by itself
	}
	else
	{
		BaseClass::KeyValue( pkvd );
		return;
	}
	pkvd->fHandled = TRUE;
}

int CFuncVehicle::ObjectCaps()
{
	return BaseClass::ObjectCaps() | FCAP_DIRECTIONAL_USE;
}

// Engine sounds are not part of Half-Life, a mod may bring them
static string_t ExistingSound( const char *path )
{
	char name[256];
	Q_snprintf( name, sizeof( name ), "sound/%s", path );
	if( g_engfuncs.pfnGetFileSize( name ) <= 0 )
		return iStringNull;
	return ALLOC_STRING( path );
}

void CFuncVehicle::Precache()
{
	static const char *const engines[] = { "plats/vehicle1.wav", "plats/vehicle2.wav", "plats/vehicle3.wav",
		"plats/vehicle4.wav", "plats/vehicle6.wav", "plats/vehicle7.wav" };

	m_iszEngineSound = m_iSounds >= 1 && m_iSounds <= 6 ? ExistingSound( engines[m_iSounds - 1] ) : iStringNull;

	if( FStringNull( m_iszBrakeSound ))
		m_iszBrakeSound = ExistingSound( "plats/vehicle_brake1.wav" );

	if( !FStringNull( m_iszEngineSound ))
		PRECACHE_SOUND( STRING( m_iszEngineSound ));
	if( !FStringNull( m_iszBrakeSound ))
		PRECACHE_SOUND( STRING( m_iszBrakeSound ));
	if( !FStringNull( m_iszIgnitionSound ))
		PRECACHE_SOUND( STRING( m_iszIgnitionSound ));
}

void CFuncVehicle::Spawn()
{
	m_flMaxSpeed = pev->speed > 0.0f ? pev->speed : 165.0f;
	pev->speed = 0.0f;
	if( !m_iSounds )
		m_iSounds = 3;
	if( m_flVolume <= 0.0f )
		m_flVolume = 1.0f;
	if( m_flAcceleration <= 0.0f )
		m_flAcceleration = 5.0f;

	Precache();

	pev->movetype = MOVETYPE_PUSH;
	pev->solid = FBitSet( pev->spawnflags, SF_VEHICLE_PASSABLE ) ? SOLID_NOT : SOLID_BSP;
	SET_MODEL( edict(), STRING( pev->model ));
	UTIL_SetSize( pev, pev->mins, pev->maxs );
	SetLocalOrigin( GetLocalOrigin( ));
	pev->oldorigin = GetAbsOrigin();
	pev->flags |= FL_ALWAYSTHINK;

	m_vecControlMins = pev->mins;
	m_vecControlMaxs = pev->maxs + Vector( 0, 0, 72 );

	if( m_flLength <= 0.0f )
		m_flLength = pev->maxs.x - pev->mins.x;
	if( m_flWidth <= 0.0f )
		m_flWidth = pev->maxs.y - pev->mins.y;

	SetThink( &CFuncVehicle::Place );
	pev->nextthink = gpGlobals->time + 0.1f;
}

// move onto the path, once all entities exist
void CFuncVehicle::Place()
{
	CPathTrack *pTrack = NULL;
	CBaseEntity *pTarget = FStringNull( pev->target ) ? NULL : UTIL_FindEntityByTargetname( NULL, STRING( pev->target ));

	if( pTarget && FClassnameIs( pTarget->pev, "path_track" ))
		pTrack = static_cast<CPathTrack *>( pTarget );

	if( pTrack )
	{
		Vector origin = pTrack->GetAbsOrigin();
		Vector look = origin;
		pTrack->LookAhead( look, m_flLength, FALSE );
		origin.z += m_flHeight;
		look.z += m_flHeight;

		Vector angles = UTIL_VecToAngles( look - origin );
		angles.y += 180.0f;		// the nose of the model is at -X
		angles.x = angles.z = 0.0f;

		UTIL_SetOrigin( this, origin );
		SetAbsAngles( angles );
	}

	// the height over the ground is kept by the suspension
	TraceResult tr;
	UTIL_TraceLine( GetAbsOrigin() + Vector( 0, 0, 16 ), GetAbsOrigin() - Vector( 0, 0, 256 ), ignore_monsters, edict(), &tr );
	m_flRideHeight = tr.flFraction < 1.0f ? bound( 0.0f, GetAbsOrigin().z - tr.vecEndPos.z, 96.0f ) : 16.0f;

	if( !FStringNull( m_iszProxyName ) && m_hProxy == NULL )
	{
		CBaseEntity *pProxy = CBaseEntity::Create( "func_vehicle_proxy", GetAbsOrigin(), GetAbsAngles(), edict( ));
		if( pProxy )
		{
			pProxy->pev->targetname = m_iszProxyName;
			m_hProxy = pProxy;
		}
	}

	SetThink( &CFuncVehicle::DriveThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CFuncVehicle::CreateBody()
{
	vehicle_setup_t setup;
	setup.origin = GetAbsOrigin();
	setup.angles = GetAbsAngles();
	setup.rideHeight = m_flRideHeight;

	// the brush, limited to the given size
	setup.mins = Vector( Q_max( pev->mins.x, -m_flLength * 0.5f ), Q_max( pev->mins.y, -m_flWidth * 0.5f ), pev->mins.z );
	setup.maxs = Vector( Q_min( pev->maxs.x, m_flLength * 0.5f ), Q_min( pev->maxs.y, m_flWidth * 0.5f ), pev->maxs.z );

	setup.maxSpeed = m_flMaxSpeed;
	setup.reverseSpeed = m_flReverseSpeed > 0.0f ? m_flReverseSpeed : m_flMaxSpeed * 0.35f;
	setup.acceleration = m_flAcceleration * 40.0f;
	setup.deceleration = ( m_flDeceleration > 0.0f ? m_flDeceleration : 20.0f ) * 10.0f;

	m_iBody = WorldPhysic->CreateRaycastVehicle( setup );

	if( m_iBody && m_flStartSpeed != 0.0f )
		WorldPhysic->SetVehicleInput( m_iBody, m_flStartSpeed > 0.0f ? 1.0f : -1.0f, 0.0f );
}

void CFuncVehicle::DriveThink()
{
	pev->nextthink = gpGlobals->time + 0.001f;	// every frame
	SetMoveDoneTime( 0.1f );	// pushers only move as long as this lies ahead

	Vector origin, angles;
	float speed;

	if( !m_iBody || !WorldPhysic->GetVehicleState( m_iBody, origin, angles, speed ))
	{
		CreateBody();	// also after a level was loaded
		if( !m_iBody || !WorldPhysic->GetVehicleState( m_iBody, origin, angles, speed ))
			return;
	}

	if( m_hDriver != NULL )
	{
		CBasePlayer *pPlayer = static_cast<CBasePlayer *>( (CBaseEntity *)m_hDriver );
		if( !pPlayer->IsAlive() || !( pPlayer->m_afPhysicsFlags & PFLAG_ONTRAIN ) || pPlayer->m_hDrivenVehicle != this )
			Release();
	}

	const float frametime = gpGlobals->frametime;
	const Vector delta = origin - GetAbsOrigin();

	if( frametime <= 0.0f )
		return;

	if( delta.Length() > VEHICLE_MAX_LAG + fabs( speed ) * frametime * 2.0f )
	{
		// something held the brush back
		WorldPhysic->SetVehiclePose( m_iBody, GetAbsOrigin(), GetAbsAngles(), 0.3f );
		SetAbsVelocity( g_vecZero );
		SetLocalAvelocity( g_vecZero );
		return;
	}

	const Vector current = GetAbsAngles();
	Vector turn;
	turn.x = UTIL_AngleDiff( angles.x, current.x );
	turn.y = UTIL_AngleDiff( angles.y, current.y );
	turn.z = UTIL_AngleDiff( angles.z, current.z );

	// a resting brush stays where it is
	if( delta.Length() < 0.1f && turn.Length() < 0.1f )
	{
		SetAbsVelocity( g_vecZero );
		SetLocalAvelocity( g_vecZero );
	}
	else
	{
		SetAbsVelocity( delta / frametime );
		SetLocalAvelocity( turn / frametime );
	}

	m_flDriveSpeed = speed;
	pev->speed = speed;
	UpdateSound();
}

void CFuncVehicle::Blocked( CBaseEntity *pOther )
{
	// riders are carried along
	if( FBitSet( pOther->pev->flags, FL_ONGROUND ) && pOther->GetGroundEntity() == this )
	{
		pOther->SetAbsVelocity( GetAbsVelocity( ));
		return;
	}

	const float speed = fabs( m_flDriveSpeed );
	Vector push = ( pOther->GetAbsOrigin() - GetAbsOrigin( )).Normalize() * Q_max( (float)pev->dmg, speed );
	push.z += 150.0f;
	pOther->SetAbsVelocity( push );

	if( speed > 100.0f )
		pOther->TakeDamage( pev, m_hDriver != NULL ? m_hDriver->pev : pev, speed * 0.25f, DMG_CRUSH );

	if( m_iBody )
		WorldPhysic->SetVehiclePose( m_iBody, GetAbsOrigin(), GetAbsAngles(), 0.5f );
}

void CFuncVehicle::SetControls( entvars_t *pevControls )
{
	const Vector offset = pevControls->origin - pev->oldorigin;
	m_vecControlMins = pevControls->mins + offset;
	m_vecControlMaxs = pevControls->maxs + offset;
}

BOOL CFuncVehicle::OnControls( CBaseEntity *pTest )
{
	if( FBitSet( pev->spawnflags, SF_VEHICLE_NOCONTROL ))
		return false;

	const matrix4x4 transform( GetAbsOrigin(), GetAbsAngles(), 1.0f );
	const Vector local = transform.VectorITransform( pTest->GetAbsOrigin( ));

	return local.x >= m_vecControlMins.x && local.y >= m_vecControlMins.y && local.z >= m_vecControlMins.z
		&& local.x <= m_vecControlMaxs.x && local.y <= m_vecControlMaxs.y && local.z <= m_vecControlMaxs.z;
}

Vector CFuncVehicle::SeatPosition()
{
	const matrix4x4 transform( GetAbsOrigin(), GetAbsAngles(), 1.0f );
	return transform.VectorTransform( m_vecSeat );
}

bool CFuncVehicle::StartDriving( CBasePlayer *pPlayer )
{
	if( m_hDriver != NULL || !OnControls( pPlayer ) || IsLockedByMaster( pPlayer ))
		return false;

	const matrix4x4 transform( GetAbsOrigin(), GetAbsAngles(), 1.0f );
	m_vecSeat = transform.VectorITransform( pPlayer->GetAbsOrigin( ));
	m_hDriver = pPlayer;

	if( m_iBody )
		WorldPhysic->SetVehicleOccupied( m_iBody, true );

	if( !FStringNull( m_iszIgnitionSound ))
		EMIT_SOUND( edict(), CHAN_ITEM, STRING( m_iszIgnitionSound ), m_flVolume, ATTN_NORM );
	else pPlayer->EmitSoundScript( "Player.TrainUse" );

	return true;
}

void CFuncVehicle::Drive( CBasePlayer *pPlayer )
{
	if( m_hDriver != pPlayer || !m_iBody )
		return;

	float throttle = 0.0f, steer = 0.0f;
	if( FBitSet( pPlayer->pev->button, IN_FORWARD ))
		throttle += 1.0f;
	if( FBitSet( pPlayer->pev->button, IN_BACK ))
		throttle -= 1.0f;
	if( FBitSet( pPlayer->pev->button, IN_MOVELEFT | IN_LEFT ))
		steer += 1.0f;
	if( FBitSet( pPlayer->pev->button, IN_MOVERIGHT | IN_RIGHT ))
		steer -= 1.0f;

	WorldPhysic->SetVehicleInput( m_iBody, throttle, steer );

	// a bump may throw the driver off the brush: back to the seat
	const Vector seat = SeatPosition();
	if( pPlayer->GetGroundEntity() != this && ( pPlayer->GetAbsOrigin() - seat ).Length() > 8.0f )
	{
		UTIL_SetOrigin( pPlayer, seat );
		pPlayer->SetAbsVelocity( GetAbsVelocity( ));
	}
}

void CFuncVehicle::Release()
{
	m_hDriver = NULL;

	if( m_iBody )
	{
		WorldPhysic->SetVehicleInput( m_iBody, 0.0f, 0.0f );
		WorldPhysic->SetVehicleOccupied( m_iBody, false );
	}
}

// triggered by the map: start or stop rolling
void CFuncVehicle::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !m_iBody || !ShouldToggle( useType, fabs( m_flDriveSpeed ) > 1.0f ))
		return;

	if( fabs( m_flDriveSpeed ) > 1.0f )
		Stop();
	else WorldPhysic->SetVehicleInput( m_iBody, 1.0f, 0.0f );
}

void CFuncVehicle::Stop()
{
	WorldPhysic->SetVehiclePose( m_iBody, GetAbsOrigin(), GetAbsAngles(), 0.0f );
	WorldPhysic->SetVehicleInput( m_iBody, 0.0f, 0.0f );
}

void CFuncVehicle::UpdateSound()
{
	const float speed = fabs( m_flDriveSpeed );

	if( speed < 1.0f && m_hDriver == NULL )
	{
		if( m_fSoundPlaying )
		{
			if( m_fStopSoundAtHalt && !FStringNull( m_iszBrakeSound ))
				EMIT_SOUND( edict(), CHAN_ITEM, STRING( m_iszBrakeSound ), m_flVolume, ATTN_NORM );
			if( !FStringNull( m_iszEngineSound ))
				STOP_SOUND( edict(), CHAN_STATIC, STRING( m_iszEngineSound ));
			m_fSoundPlaying = false;
		}
		return;
	}

	if( FStringNull( m_iszEngineSound ) || gpGlobals->time < m_flNextSound )
		return;

	const int pitch = (int)Q_min( 60.0f + speed * 140.0f / 1500.0f, 200.0f );
	EMIT_SOUND_DYN( edict(), CHAN_STATIC, STRING( m_iszEngineSound ), m_flVolume, ATTN_NORM, m_fSoundPlaying ? SND_CHANGE_PITCH : 0, pitch );
	m_fSoundPlaying = true;
	m_flNextSound = gpGlobals->time + 0.2f;
}

void CFuncVehicle::UpdateOnRemove()
{
	if( m_iBody )
	{
		WorldPhysic->RemoveRaycastVehicle( m_iBody );
		m_iBody = 0;
	}

	if( m_hProxy != NULL )
	{
		UTIL_Remove( m_hProxy );
		m_hProxy = NULL;
	}

	BaseClass::UpdateOnRemove();
}

// a point that moves with a vehicle, for maps that need a name to follow
class CFuncVehicleProxy : public CPointEntity
{
	DECLARE_CLASS( CFuncVehicleProxy, CPointEntity );
public:
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		SetThink( &CFuncVehicleProxy::Follow );
		pev->nextthink = gpGlobals->time + 0.1f;
	}

	void Follow()
	{
		if( FNullEnt( pev->owner ))
		{
			UTIL_Remove( this );
			return;
		}

		CBaseEntity *pVehicle = CBaseEntity::Instance( pev->owner );
		UTIL_SetOrigin( this, pVehicle->GetAbsOrigin( ));
		SetAbsVelocity( pVehicle->GetAbsVelocity( ));
		pev->nextthink = gpGlobals->time + 0.05f;
	}

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( func_vehicle_proxy, CFuncVehicleProxy );
LINK_ENTITY_TO_CLASS( func_tracktrain_proxy, CFuncVehicleProxy );

BEGIN_DATADESC( CFuncVehicleProxy )
	DEFINE_FUNCTION( Follow ),
END_DATADESC()

// the part of the vehicle from which it is driven
class CFuncVehicleControls : public CBaseDelay
{
	DECLARE_CLASS( CFuncVehicleControls, CBaseDelay );
public:
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		SET_MODEL( edict(), STRING( pev->model ));
		SetBits( pev->effects, EF_NODRAW );
		SetThink( &CFuncVehicleControls::Find );
		pev->nextthink = gpGlobals->time;
	}

	void Find()
	{
		CBaseEntity *pTarget = NULL;
		while(( pTarget = UTIL_FindEntityByTargetname( pTarget, STRING( pev->target ))) != NULL )
		{
			if( FClassnameIs( pTarget->pev, "func_vehicle" ))
			{
				static_cast<CFuncVehicle *>( pTarget )->SetControls( pev );
				UTIL_Remove( this );
				return;
			}
		}
		ALERT( at_warning, "func_vehiclecontrols: no vehicle %s\n", STRING( pev->target ));
	}

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( func_vehiclecontrols, CFuncVehicleControls );

BEGIN_DATADESC( CFuncVehicleControls )
	DEFINE_FUNCTION( Find ),
END_DATADESC()

// switches the controls of a train or a vehicle on and off
class CTriggerVehicleControl : public CBaseDelay
{
	DECLARE_CLASS( CTriggerVehicleControl, CBaseDelay );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		CBaseEntity *pTarget = NULL;
		while(( pTarget = UTIL_FindEntityByTargetname( pTarget, STRING( pev->target ))) != NULL )
		{
			// both use the same spawnflag
			if(( FClassnameIs( pTarget->pev, "func_vehicle" ) || FClassnameIs( pTarget->pev, "func_tracktrain" ))
				&& ShouldToggle( useType, !FBitSet( pTarget->pev->spawnflags, SF_VEHICLE_NOCONTROL )))
				pTarget->pev->spawnflags ^= SF_VEHICLE_NOCONTROL;
		}
	}
};

LINK_ENTITY_TO_CLASS( trigger_vehiclecontrols, CTriggerVehicleControl );
