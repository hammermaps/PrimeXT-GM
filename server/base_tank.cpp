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
#include "base_tank.h"
#include "env_sprite.h"

#include "entity_sounds.h"
#include "key_reader.h"
#include "entities/scripted_tanksequence.h"

static const sound_script_default_t SOUND_EMPTY = { "Weapon.Empty", CHAN_WEAPON, { "weapons/357_cock1.wav" }, PITCH_NORM, 0.8f };

BEGIN_DATADESC( CBaseTank )
	DEFINE_KEYFIELD( m_yawRate, FIELD_FLOAT, "yawrate" ),
	DEFINE_KEYFIELD( m_yawRange, FIELD_FLOAT, "yawrange" ),
	DEFINE_KEYFIELD( m_yawTolerance, FIELD_FLOAT, "yawtolerance" ),
	DEFINE_KEYFIELD( m_pitchRate, FIELD_FLOAT, "pitchrate" ),
	DEFINE_KEYFIELD( m_pitchRange, FIELD_FLOAT, "pitchrange" ),
	DEFINE_KEYFIELD( m_pitchTolerance, FIELD_FLOAT, "pitchtolerance" ),
	DEFINE_KEYFIELD( m_fireRate, FIELD_FLOAT, "firerate" ),
	DEFINE_KEYFIELD( m_persist, FIELD_FLOAT, "persistence" ),
	DEFINE_KEYFIELD( m_minRange, FIELD_FLOAT, "minRange" ),
	DEFINE_KEYFIELD( m_maxRange, FIELD_FLOAT, "maxRange" ),
	DEFINE_KEYFIELD( m_spriteScale, FIELD_FLOAT, "spritescale" ),
	DEFINE_KEYFIELD( m_iszSpriteSmoke, FIELD_STRING, "spritesmoke" ),
	DEFINE_KEYFIELD( m_iszSpriteFlash, FIELD_STRING, "spriteflash" ),
	DEFINE_KEYFIELD( m_bulletType, FIELD_INTEGER, "bullet" ),
	DEFINE_KEYFIELD( m_spread, FIELD_INTEGER, "firespread" ),
	DEFINE_KEYFIELD( m_iBulletDamage, FIELD_INTEGER, "bullet_damage" ),
	DEFINE_KEYFIELD( m_iszFireMaster, FIELD_STRING, "firemaster" ),
	DEFINE_KEYFIELD( m_iszFireTarget, FIELD_STRING, "firetarget" ),
	DEFINE_KEYFIELD( m_iTankClass, FIELD_INTEGER, "m_iClass" ),
	DEFINE_FIELD( m_yawCenter, FIELD_FLOAT ),
	DEFINE_FIELD( m_pitchCenter, FIELD_FLOAT ),
	DEFINE_FIELD( m_fireLast, FIELD_TIME ),
	DEFINE_FIELD( m_lastSightTime, FIELD_TIME ),
	DEFINE_KEYFIELD( m_iszMaster, FIELD_STRING, "master" ),
	DEFINE_KEYFIELD( m_iBulletCount, FIELD_INTEGER, "bulletCount" ),
	DEFINE_KEYFIELD( m_iSmokeRenderMode, FIELD_INTEGER, "smokerendermode" ),
	DEFINE_KEYFIELD( m_iPlayerWeaponVolume, FIELD_INTEGER, "player_weapon_volume" ),
	DEFINE_KEYFIELD( m_iszLocusFire, FIELD_STRING, "m_iszLocusFire" ),
	DEFINE_KEYFIELD( m_iszExtraBarrels, FIELD_STRING, "extra_barrels" ),
	DEFINE_FIELD( m_hControls, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hSequence, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hSequenceEnemy, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fSequenceFire, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hFireProxy, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flNextAttack, FIELD_TIME ),
	DEFINE_FIELD( m_sightOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_barrelPos, FIELD_VECTOR ),
END_DATADESC()

void CBaseTank :: Spawn( void )
{
	Precache();

	pev->movetype = MOVETYPE_PUSH;  // so it doesn't get pushed by anything
	pev->solid = SOLID_BSP;
	SET_MODEL( edict(), GetModel() );

	SetLocalAngles( m_vecTempAngles );
	Vector angles = GetLocalAngles();

	m_yawCenter = angles.y;
	m_pitchCenter = angles.x;

	if ( IsActive() )
		SetNextThink( 1.0 );

	m_sightOrigin = BarrelPosition(); // Point at the end of the barrel

	if ( m_iBulletCount <= 0 )
		m_iBulletCount = -1;
	if ( m_fireRate <= 0 )
		m_fireRate = 1;
	if ( m_spread < 0 || m_spread >= MAX_FIRING_SPREADS )
		m_spread = 0;

	UTIL_SetOrigin( this, GetLocalOrigin());

	if( !m_pitchTolerance && !m_yawTolerance )
		SetBits( pev->spawnflags, SF_TANK_LINEOFSIGHT );

	// create physic body
	m_pUserData = WorldPhysic->CreateKinematicBodyFromEntity( this );
}

void CBaseTank :: Precache( void )
{
	if ( m_iszSpriteSmoke )
		PRECACHE_MODEL( (char *)STRING(m_iszSpriteSmoke) );

	if ( m_iszSpriteFlash )
		PRECACHE_MODEL( (char *)STRING(m_iszSpriteFlash) );

	if ( pev->noise )
		PRECACHE_SOUND( (char *)STRING(pev->noise) );

	UTIL_PrecacheOther( "laser_spot" );	// a sequence can turn it on
	PrecacheSoundScript( SOUND_EMPTY );
}

void CBaseTank :: KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "yawrate" ))
	{
		m_yawRate = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "yawrange" ))
	{
		m_yawRange = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "yawtolerance" ))
	{
		m_yawTolerance = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "pitchrange" ))
	{
		m_pitchRange = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "pitchrate" ))
	{
		m_pitchRate = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "pitchtolerance" ))
	{
		m_pitchTolerance = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "firerate" ))
	{
		m_fireRate = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "barrel" ))
	{
		m_barrelPos.x = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "barrely" ))
	{
		// HACKHACK: matrix uses the left-side hand
		// but matrices uses the right-side hand
		m_barrelPos.y = -Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "barrelz" ))
	{
		m_barrelPos.z = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "spritescale" ))
	{
		m_spriteScale = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "spritesmoke" ))
	{
		m_iszSpriteSmoke = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "spriteflash" ))
	{
		m_iszSpriteFlash = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "rotatesound" ))
	{
		pev->noise = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "persistence" ))
	{
		m_persist = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "bullet" ))
	{
		m_bulletType = (TANKBULLET)Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "bullet_damage" )) 
	{
		m_iBulletDamage = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "firespread" ))
	{
		m_spread = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "minRange" ))
	{
		m_minRange = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "maxRange" ))
	{
		m_maxRange = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "firemaster" ))
	{
		m_iszFireMaster = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "firetarget" ))
	{
		m_iszFireTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( FStrEq( pkvd->szKeyName, "m_iClass" ))
	{
		m_iTankClass = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else if( ReadStringKey( pkvd, "master", m_iszMaster ) || ReadKey( pkvd, "bulletCount", m_iBulletCount )
		|| ReadKey( pkvd, "smokerendermode", m_iSmokeRenderMode ) || ReadKey( pkvd, "player_weapon_volume", m_iPlayerWeaponVolume )
		|| ReadStringKey( pkvd, "m_iszLocusFire", m_iszLocusFire ) || ReadStringKey( pkvd, "extra_barrels", m_iszExtraBarrels ))
		return;
	else
		BaseClass::KeyValue( pkvd );
}

BOOL CBaseTank :: StartControl( CBasePlayer *pController, CFuncTankControls *pControls )
{
	if ( Controls() != NULL || Sequence() != NULL )
		return FALSE;

	// Team only or disabled?
	if ( m_iszMaster )
	{
		if ( !UTIL_IsMasterTriggered( m_iszMaster, pController ) )
			return FALSE;
	}

	ALERT( at_aiconsole, "using TANK!\n");

	m_iState = STATE_ON;
	m_hControls = pControls;
	ShowSpot( true );

	SetNextThink( 0.3 );
	
	return TRUE;
}

void CBaseTank :: StopControl( CFuncTankControls *pControls )
{
	if( !pControls || Controls() != pControls )
	{
		return;
	}

	ALERT( at_aiconsole, "leave TANK!\n");

          m_iState = STATE_OFF;
	StopRotSound();
	StopFireAll();
	ShowSpot( false );

	DontThink();
	SetLocalAvelocity( g_vecZero );
	m_hControls = NULL;

	if( IsActive( ))
	{
		SetNextThink( 1.0 );
	}
}

void CBaseTank :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( pev->spawnflags & SF_TANK_CANCONTROL )
	{
		// player controlled turret
		if( !pActivator || pActivator->Classify() != CLASS_PLAYER )
			return;

		// g-cont. and ???
	}
	else
	{
		if( !ShouldToggle( useType, IsActive() ))
			return;

		ShowSpot( !IsActive( ));
		if( IsActive() )
			TankDeactivate();
		else TankActivate();
	}
}

CBaseEntity *CBaseTank :: FindTarget( void )
{
	// normal mode: find the client in PVS
	if( !m_iszFireTarget && !m_iTankClass )
		return CBaseEntity::Instance( FIND_CLIENT_IN_PVS( edict() ));

	// custom mode: find specified entity by targetname or classname
	edict_t *pent = UTIL_EntitiesInPVS( edict() );
	const char *chFireTarget = STRING( m_iszFireTarget );

	Vector barrelEnd = BarrelPosition();
	CBaseEntity *pReturn = NULL;
	int iBestRelationship = R_DL;
	float flDist = 8192, flNearest = 8192; // so first visible entity will become the closest.

	// check all the entities
	while ( !FNullEnt( pent ) )
	{
		CBaseEntity *pTarg = CBaseEntity::Instance( pent );

		if( pTarg )
		{
			if( m_iTankClass )
			{
				if( pTarg->IsAlive() )
				{
					if( IRelationship( pTarg ) > iBestRelationship )
					{
						// this entity is disliked MORE than the entity that we 
						// currently think is the best visible enemy. No need to do 
						// a distance check, just get mad at this one for now.
						iBestRelationship = IRelationship( pTarg );
						flNearest = flDist = ( pTarg->EyePosition() - barrelEnd ).Length();
						pReturn = pTarg;
					}
					else if( IRelationship( pTarg ) == iBestRelationship )
					{
						// this entity is disliked just as much as the entity that
						// we currently think is the best visible enemy, so we only
						// get mad at it if it is closer.
						flDist = ( pTarg->EyePosition() - barrelEnd ).Length();
				
						if( flDist <= flNearest )
						{
							flNearest = flDist;
							// these are guaranteed to be the same!
							pReturn = pTarg;
						}
					}
				}
			}
			else if( FStrEq( pTarg->GetTargetname(), chFireTarget ) || FStrEq( pTarg->GetClassname(), chFireTarget ))
			{
				// calculate angle needed to aim at target
				flDist = ( pTarg->EyePosition() - barrelEnd ).Length();

				if( flDist <= flNearest )
				{
					flNearest = flDist;
					// these are guaranteed to be the same!
					pReturn = pTarg;
				}
			}
		}

		pent = pent->v.chain;
	}

	// make sure what the closest entity is in-range
	if( pReturn != NULL && InRange( flDist ))
	{
//		ALERT( at_console, "Found %s\n", pReturn->GetClassname( ));
		return pReturn;
	}

	return NULL;
}

int CBaseTank :: IRelationship( CBaseEntity* pTarget )
{
	int iOtherClass = pTarget->Classify();

	if( iOtherClass == CLASS_NONE )
		return R_NO;

	if( !m_iTankClass )
	{
		if( iOtherClass == CLASS_PLAYER )
			return R_HT;
		return R_NO;
	}
	else if( m_iTankClass == CLASS_PLAYER_ALLY )
	{
		switch( iOtherClass )
		{
		case CLASS_MACHINE:
		case CLASS_HUMAN_MILITARY:
		case CLASS_ALIEN_MILITARY:
		case CLASS_ALIEN_MONSTER:
		case CLASS_ALIEN_PREDATOR:
		case CLASS_ALIEN_PREY:
			return R_HT;
		default:
			return R_NO;
		}
	}
	else if( m_iTankClass == CLASS_HUMAN_MILITARY )
	{
		switch( iOtherClass )
		{
		case CLASS_PLAYER:
		case CLASS_PLAYER_ALLY:
		case CLASS_ALIEN_MILITARY:
		case CLASS_ALIEN_MONSTER:
		case CLASS_ALIEN_PREDATOR:
		case CLASS_ALIEN_PREY:
			return R_HT;
		case CLASS_HUMAN_PASSIVE:
			return R_DL;
		default:
			return R_NO;
		}
	}
	else if( m_iTankClass == CLASS_ALIEN_MILITARY )
	{
		switch( iOtherClass )
		{
		case CLASS_PLAYER:
		case CLASS_PLAYER_ALLY:
		case CLASS_HUMAN_MILITARY:
			return R_HT;
		case CLASS_HUMAN_PASSIVE:
			return R_DL;
		default:
			return R_NO;
		}
	}

	return CBaseMonster::DefaultRelationship( m_iTankClass, iOtherClass );
}

BOOL CBaseTank :: InRange( float range )
{
	if( range < m_minRange )
		return FALSE;

	if( m_maxRange > 0 && range > m_maxRange )
		return FALSE;

	return TRUE;
}

void CBaseTank :: Think( void )
{
	SpecialThink();
	ForBarrels( []( CBaseTank *barrel ) { barrel->SpecialThink(); } );
	SetLocalAvelocity( g_vecZero );
	TrackTarget();

	Vector avelocity = GetLocalAvelocity();

	if ( fabs( avelocity.x ) > 1 || fabs( avelocity.y ) > 1 )
		StartRotSound();
	else StopRotSound();
}

void CBaseTank :: TrackTarget( void )
{
	TraceResult tr;
	BOOL updateTime = FALSE, lineOfSight;
	Vector angles, direction, targetPosition, barrelEnd;
	CBasePlayer *pController = Controls() ? Controls()->Controller() : NULL;
	CBaseEntity *pTarget = NULL;
	CTankSequence *pSequence = Sequence();

	// Get a position to aim for
	if( pSequence )
	{
		UpdateSpot();
		SetNextThink( 0.05 );
		m_iState = STATE_ON;

		angles = GetAbsAngles();	// holds the direction if there is nothing to aim at
		if( pSequence->TurnsTo() == CTankSequence::TURN_ANGLE )
		{
			angles = pSequence->GetAbsAngles();
			angles.x = -angles.x;	// maps made for Spirit and featureful: positive is up
		}
		else if( pSequence->TurnsTo() == CTankSequence::TURN_FACE || pSequence->TurnsTo() == CTankSequence::TURN_ENEMY )
		{
			CBaseEntity *pAim = pSequence;
			if( pSequence->TurnsTo() == CTankSequence::TURN_ENEMY )
			{
				pAim = m_hSequenceEnemy;
				if( !pAim || ( pAim->MyMonsterPointer() && !pAim->IsAlive( )))
					pSequence->DeadEnemyNotify();
			}
			if( pAim )
			{
				direction = ( pAim == pSequence ? pAim->GetAbsOrigin() : pAim->EyePosition( )) - GetAbsOrigin();
				angles = UTIL_VecToAngles( direction );
				AdjustAnglesForBarrel( angles, direction.Length( ));
			}
		}
	}
	else if( pController )
	{
		// Tanks attempt to mirror the player's angles
		UpdateSpot();
		pController->pev->viewmodel = 0;
		SetNextThink( 0.05 );

		if( FBitSet( pev->spawnflags, SF_TANK_MATCHTARGET ))
		{
			// "Match target" mode:
			// first, get the player's angles
			angles = pController->pev->v_angle;
			// Work out what point the player is looking at
			UTIL_MakeVectorsPrivate( angles, direction, NULL, NULL );

			targetPosition = pController->EyePosition() + direction * 1000;

			edict_t *ownerTemp = pev->owner;	// store the owner, so we can put it back after the check
			pev->owner = pController->edict();	// when doing the matchtarget check, don't hit the player or the tank.

			UTIL_TraceLine( pController->EyePosition(), targetPosition, missile, ignore_glass, edict(), &tr );

			pev->owner = ownerTemp; // put the owner back

			// Work out what angle we need to face to look at that point
			direction = tr.vecEndPos - GetAbsOrigin();
			angles = UTIL_VecToAngles( direction );
			targetPosition = tr.vecEndPos;

			// Calculate the additional rotation to point the end of the barrel at the target
			// (instead of the gun's center)
			AdjustAnglesForBarrel( angles, direction.Length() );
		}
		else
		{
			// "Match angles" mode
			// just get the player's angles
			angles = pController->pev->v_angle;
		}
	}
	else
	{
		if( IsActive( ))
		{
			SetNextThink( 0.01 );
		}
		else
		{
			StopFireAll();
			SetLocalAvelocity( g_vecZero );
			m_iState = STATE_OFF;
			DontThink();
			return;
		}
		UpdateSpot();

		pTarget = FindTarget();

		if( !pTarget )
		{
			if( IsActive() )
				SetNextThink( 0.1 ); // at rest
			m_iState = STATE_ON;
			return;
		}

		// Calculate angle needed to aim at target
		barrelEnd = BarrelPosition();
		targetPosition = pTarget->EyePosition();
		float range = ( targetPosition - barrelEnd ).Length();
		
		if( !InRange( range ))
		{
			m_iState = STATE_ON;
			return;
                    }

		UTIL_TraceLine( barrelEnd, targetPosition, dont_ignore_monsters, edict(), &tr );
		lineOfSight = FALSE;

		// No line of sight, don't track
		// g-cont. but allow tracking for non-armed tanks because this may be it's projectors or security cameras
		if( tr.flFraction == 1.0 || tr.pHit == pTarget->edict() || m_bulletType == TANK_BULLET_NONE )
		{
			lineOfSight = TRUE;

			if( InRange( range ) && pTarget && pTarget->IsAlive() )
			{
				updateTime = TRUE;
				m_sightOrigin = UpdateTargetPosition( pTarget );
			}
		}

		// Track sight origin

		direction = m_sightOrigin - GetAbsOrigin();
		angles = UTIL_VecToAngles( direction );

		// Calculate the additional rotation to point the end of the barrel at the target (not the gun's center) 
		AdjustAnglesForBarrel( angles, direction.Length() );
	}

	float flYawCenter = m_yawCenter;
	float flPitchCenter = m_pitchCenter;

	// HACKHACK: get the range center as sum of two angles
	// it's not fully properly but it works
	if( m_hParent != NULL && FClassnameIs( m_hParent->pev, "func_tracktrain" ))
	{
		flYawCenter += m_hParent->GetAbsAngles().y;
		flPitchCenter += m_hParent->GetAbsAngles().x;
	}

	// Force the angles to be relative to the center position
	angles.y = flYawCenter + UTIL_AngleDistance( angles.y, flYawCenter );
	angles.x = flPitchCenter + UTIL_AngleDistance( angles.x, flPitchCenter );

	// limit against range in y
	if( m_yawRange != 0 && ( angles.y > flYawCenter + m_yawRange ))
	{
		angles.y = flYawCenter + m_yawRange;
		updateTime = FALSE;	// Don't update if you saw the player, but out of range
	}
	else if( m_yawRange != 0 && ( angles.y < flYawCenter - m_yawRange ))
	{
		angles.y = (flYawCenter - m_yawRange);
		updateTime = FALSE; // Don't update if you saw the player, but out of range
	}

	if( updateTime )
		m_lastSightTime = gpGlobals->time;

	Vector avelocity;

	// move toward target at rate or less
	float distY = UTIL_AngleDistance( angles.y, GetAbsAngles().y );

	avelocity.y = distY * 10;
	avelocity.y = bound( -m_yawRate, avelocity.y, m_yawRate );

	// Limit against range in x
	if( angles.x > flPitchCenter + m_pitchRange )
		angles.x = flPitchCenter + m_pitchRange;
	else if( angles.x < flPitchCenter - m_pitchRange )
		angles.x = flPitchCenter - m_pitchRange;

	// Move toward target at rate or less
	float distX = UTIL_AngleDistance( angles.x, GetAbsAngles().x );

	avelocity.x = distX  * 10;
	avelocity.x = bound( -m_pitchRate, avelocity.x, m_pitchRate );

	avelocity.z = 0.0f;	// not used

	SetLocalAvelocity( avelocity );
	SetMoveDoneTime( 0.05 );

	// close enough to the target
	if( pSequence && fabs( distY ) < 0.1f && fabs( distX ) < 0.1f )
		pSequence->FacingNotify();

	ForBarrels( [this]( CBaseTank *barrel )
	{
		barrel->SetAbsAngles( GetAbsAngles( ));
		SetNextThink( 0.01 );	// they turn only when this tank thinks
	} );

	// firing in a sequence, which can have ended a few lines above
	if( pSequence )
	{
		if( Sequence() && m_fSequenceFire && gpGlobals->time >= m_flNextAttack )
		{
			Vector forward;
			UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, NULL, NULL );
			OneShotTime();
			TryFire( BarrelPosition(), forward, pev );
			FireBarrels( true, forward, pev );
			m_flNextAttack = gpGlobals->time + (1.0f / m_fireRate);
		}
		return;
	}

	// firing with player-controlled tanks:
	if( pController )
	{
		if( gpGlobals->time < m_flNextAttack )
			return;	// too early

		if( pController->pev->button & IN_ATTACK )
		{
			Vector forward;
			UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, NULL, NULL );

			// to make sure the gun doesn't fire too many bullets
			OneShotTime();

			TryFire( BarrelPosition(), forward, pController->pev );
			FireBarrels( true, forward, pController->pev );

			if( m_iPlayerWeaponVolume >= 0 )
				pController->m_iWeaponVolume = m_iPlayerWeaponVolume > 0 ? m_iPlayerWeaponVolume : LOUD_GUN_VOLUME;

			m_flNextAttack = gpGlobals->time + (1.0f / m_fireRate);
		}
		else
		{
			m_iState = STATE_ON;
		}
	}
	else if( CanFire() && ( FBitSet( pev->spawnflags, SF_TANK_LINEOFSIGHT ) || ( fabs( distX ) < m_pitchTolerance && fabs( distY ) < m_yawTolerance )))
	{
		BOOL fire = FALSE;
		Vector forward;
		UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, NULL, NULL );

		if( FBitSet( pev->spawnflags, SF_TANK_LINEOFSIGHT ))
		{
			float length = direction.Length();
			UTIL_TraceLine( barrelEnd, barrelEnd + forward * length, dont_ignore_monsters, edict(), &tr );
			if ( tr.pHit == pTarget->edict() || ( FClassnameIs( pTarget, "monster_target" ) && tr.fInOpen ))
				fire = TRUE;
		}
		else
		{
			fire = TRUE;
		}

		if( fire )
		{
			TryFire( BarrelPosition(), forward, pev );
			FireBarrels( false, forward, pev );
		}
		else
		{
			m_fireLast = 0;
			ForBarrels( []( CBaseTank *barrel ) { barrel->m_fireLast = 0; } );
		}
	}
	else
	{
		m_fireLast = 0;
		ForBarrels( []( CBaseTank *barrel ) { barrel->m_fireLast = 0; } );
	}
}

// If barrel is offset, add in additional rotation
void CBaseTank :: AdjustAnglesForBarrel( Vector &angles, float distance )
{
	float r2, d2;

	if( m_barrelPos.y != 0 || m_barrelPos.z != 0 )
	{
		distance -= m_barrelPos.z;
		d2 = distance * distance;

		if( m_barrelPos.y )
		{
			r2 = m_barrelPos.y * m_barrelPos.y;
			if( d2 > r2 ) // the target can be closer than the barrel is long
				angles.y += (180.0 / M_PI) * atan2( m_barrelPos.y, sqrt( d2 - r2 ) );
		}
		if ( m_barrelPos.z )
		{
			r2 = m_barrelPos.z * m_barrelPos.z;
			if( d2 > r2 )
				angles.x -= (180.0 / M_PI) * atan2( -m_barrelPos.z, sqrt( d2 - r2 ) );
		}
	}
}

template <typename Function>
void CBaseTank :: ForBarrels( Function function )
{
	if( FStringNull( m_iszExtraBarrels ))
		return;

	CBaseEntity *pEntity = NULL;
	while(( pEntity = UTIL_FindEntityByTargetname( pEntity, STRING( m_iszExtraBarrels ))) != NULL )
	{
		if( pEntity != this && pEntity->IsTank( ))
			function( (CBaseTank *)pEntity );
	}
}

void CBaseTank :: StopFireAll( void )
{
	StopFire();
	ForBarrels( []( CBaseTank *barrel ) { barrel->StopFire(); } );
}

void CBaseTank :: FireBarrels( bool controlled, const Vector &forward, entvars_t *pevAttacker )
{
	ForBarrels( [&]( CBaseTank *barrel )
	{
		if( controlled )
		{
			if( gpGlobals->time < barrel->m_flNextAttack )
				return;
			barrel->OneShotTime();
			barrel->m_flNextAttack = gpGlobals->time + ( 1.0f / barrel->m_fireRate );
		}
		barrel->TryFire( barrel->BarrelPosition(), forward, pevAttacker == pev ? barrel->pev : pevAttacker );
	} );
}

bool CBaseTank :: TakeBullet( void )
{
	if( m_iBulletCount == 0 )
		return false;

	if( m_iBulletCount > 0 && --m_iBulletCount == 0 && FBitSet( pev->spawnflags, SF_TANK_SMOKE_ON_EMPTY ))
	{
		Vector place = FBitSet( pev->spawnflags, SF_TANK_SMOKE_IN_ORIGIN ) ? GetAbsOrigin() : BarrelPosition();
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, place );
			WRITE_BYTE( TE_SMOKE );
			WRITE_COORD( place.x );
			WRITE_COORD( place.y );
			WRITE_COORD( place.z );
			WRITE_SHORT( g_sModelIndexSmoke );
			WRITE_BYTE( 20 );	// scale * 10
			WRITE_BYTE( 5 );	// framerate
		MESSAGE_END();
	}
	return true;
}

void CBaseTank :: OnEmptyGun( void )
{
	if( m_flEmptySoundTime < gpGlobals->time )
	{
		EmitSoundScript( "Weapon.Empty" );
		m_flEmptySoundTime = gpGlobals->time + 0.5f;
	}
}

void CBaseTank :: ShowSpot( bool show )
{
	CBaseEntity *pSpot = m_hSpot;
	if( pSpot && !show )
		SetBits( pSpot->pev->effects, EF_NODRAW );
	else if( pSpot )
		((CLaserSpot *)pSpot)->Revive();
}

void CBaseTank :: UpdateSpot( void )
{
	if( !FBitSet( pev->spawnflags, SF_TANK_LASERSPOT ))
	{
		if( m_hSpot != NULL )
			UTIL_Remove( m_hSpot );
		return;
	}

	if( m_hSpot == NULL )
		m_hSpot = CLaserSpot::CreateSpot();

	TraceResult tr;
	Vector forward, start = BarrelPosition();
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, NULL, NULL );
	UTIL_TraceLine( start, start + forward * 8192, dont_ignore_monsters, edict(), &tr );
	UTIL_SetOrigin( m_hSpot, tr.vecEndPos );
}

// The target gets the barrel as activator: "*locus" is its position and its direction.
void CBaseTank :: FireLocusTarget( void )
{
	if( FStringNull( m_iszLocusFire ))
		return;

	if( m_hFireProxy == NULL )
		m_hFireProxy = CBaseEntity::Create( "info_target", BarrelPosition(), g_vecZero, edict( ));
	if( m_hFireProxy == NULL )
		return;

	Vector forward;
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, NULL, NULL );
	UTIL_SetOrigin( m_hFireProxy, BarrelPosition( ));
	m_hFireProxy->SetAbsAngles( GetAbsAngles( ));
	m_hFireProxy->SetAbsVelocity( forward );
	UTIL_FireTargets( m_iszLocusFire, m_hFireProxy, this, USE_TOGGLE );
}

void CBaseTank :: FireOnce( void )
{
	Vector forward;
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, NULL, NULL );
	OneShotTime();
	TryFire( BarrelPosition(), forward, pev );
	FireBarrels( true, forward, pev );
}

void CBaseTank :: StartSequence( CTankSequence *pSequence, CBaseEntity *pEnemy )
{
	m_hSequence = pSequence;
	m_hSequenceEnemy = pEnemy;
	m_fSequenceFire = FALSE;
	ShowSpot( true );
	SetNextThink( 0.1 );
}

void CBaseTank :: StopSequence( void )
{
	StopRotSound();
	SetLocalAvelocity( g_vecZero );
	m_hSequence = NULL;
	m_hSequenceEnemy = NULL;
	m_fSequenceFire = FALSE;
	ShowSpot( IsActive( ));
	SetNextThink( 0.1 );	// turns off by itself if the tank isn't active, ends the ray of a laser
	m_iState = IsActive() ? STATE_ON : STATE_OFF;
}

void CBaseTank :: UpdateOnRemove( void )
{
	CFuncTankControls *pControls = Controls();
	if( pControls )
	{
		StopControl( pControls );
		pControls->TankLost();
	}
	StopFire();
	if( m_hSpot != NULL )
		UTIL_Remove( m_hSpot );
	if( m_hFireProxy != NULL )
		UTIL_Remove( m_hFireProxy );
	BaseClass::UpdateOnRemove();
}

// Check the FireMaster before actually firing
void CBaseTank :: TryFire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker )
{
	// NOTE: reason - player pressed a "fire"
	// in other cases we can't building some interesting things
	// e.g. barrel spinning up before fire
	m_iState = STATE_IN_USE;

	CBaseEntity *pAttacker = CBaseEntity::Instance( pevAttacker );
	if( UTIL_IsMasterTriggered( m_iszFireMaster, pAttacker && pAttacker->IsPlayer() ? pAttacker : NULL ))
	{
		if( m_iBulletCount == 0 )
		{
			OnEmptyGun();
			return;
		}
		Fire( barrelEnd, forward, pevAttacker );
	}
}

// Fire targets and spawn sprites
void CBaseTank :: Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker )
{
	if( m_fireLast != 0 )
	{
		if( m_iszSpriteSmoke )
		{
			CSprite *pSprite = CSprite::SpriteCreate( STRING( m_iszSpriteSmoke ), barrelEnd, TRUE );
			pSprite->AnimateAndDie( RANDOM_FLOAT( 15.0, 20.0 ) );
			pSprite->SetTransparency( m_iSmokeRenderMode ? m_iSmokeRenderMode : kRenderTransAlpha, pev->rendercolor.x, pev->rendercolor.y, pev->rendercolor.z, 255, kRenderFxNone );
			pSprite->SetLocalVelocity( Vector( 0.0f, 0.0f, RANDOM_FLOAT( 40, 80 )));
			pSprite->SetScale( m_spriteScale );
		}

		if( m_iszSpriteFlash )
		{
			CSprite *pSprite = CSprite::SpriteCreate( STRING( m_iszSpriteFlash ), barrelEnd, TRUE );
			pSprite->SetTransparency( kRenderTransAdd, 255, 255, 255, 255, kRenderFxNoDissipation );
			pSprite->SetScale( m_spriteScale );
			pSprite->AnimateAndDie( 60 );
			pSprite->SetParent( this );
		}

		FireLocusTarget();
		SUB_UseTargets( this, USE_TOGGLE, 0 );
	}

	m_fireLast = gpGlobals->time;
}

void CBaseTank :: TankTrace( const Vector &vecStart, const Vector &vecForward, const Vector &vecSpread, TraceResult &tr )
{
	// get circular gaussian spread
	float x, y, z;
	do {
		x = RANDOM_FLOAT( -0.5f, 0.5f ) + RANDOM_FLOAT( -0.5f, 0.5f );
		y = RANDOM_FLOAT( -0.5f, 0.5f ) + RANDOM_FLOAT( -0.5f, 0.5f );
		z = x * x + y * y;
	} while( z > 1 );

	Vector vecDir = vecForward + x * vecSpread.x * gpGlobals->v_right + y * vecSpread.y * gpGlobals->v_up;
	Vector vecEnd = vecStart + vecDir * 4096;

	UTIL_TraceLine( vecStart, vecEnd, dont_ignore_monsters, edict(), &tr );
}
	
void CBaseTank :: StartRotSound( void )
{
	if( !pev->noise || FBitSet( pev->spawnflags, SF_TANK_SOUNDON ))
		return;

	SetBits( pev->spawnflags, SF_TANK_SOUNDON );
	EMIT_SOUND( edict(), CHAN_STATIC, STRING( pev->noise ), 0.85f, ATTN_NORM );
}

void CBaseTank :: StopRotSound( void )
{
	if( FBitSet( pev->spawnflags, SF_TANK_SOUNDON ))
		STOP_SOUND( edict(), CHAN_STATIC, STRING( pev->noise ));
	ClearBits( pev->spawnflags, SF_TANK_SOUNDON );
}
