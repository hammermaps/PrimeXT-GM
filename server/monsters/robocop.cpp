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

// RoboCop: a huge walking machine. Its fist shakes the ground around it and its laser marks a
// place that explodes a moment later. Only explosions, energy and heavy things hurt it.
// Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "animation.h"
#include "weapons.h"
#include "beam.h"
#include "env_sprite.h"
#include "env_explosion.h"
#include "soundent.h"
#include "gargantua.h"
#include "entity_sounds.h"
#include "visuals.h"
#include "skill_values.h"
#include "entity_templates.h"

// silent unless sound/soundscripts.json gives them files
static const sound_script_default_t SOUND_HOOK_ROBOCOP_PAIN = { "RoboCop.Pain", CHAN_VOICE, {} };

#define ROBOCOP_DAMAGE			( DMG_ENERGYBEAM | DMG_CRUSH | DMG_MORTAR | DMG_BLAST )
#define ROBOCOP_DEATH_DURATION		2.1f

#define LF_ROBOCOP_LASER		1
#define LF_ROBOCOP_BEAMSPOT		2
#define LF_ROBOCOP_BEAM			4
#define LF_ROBOCOP_LOWBRIGHTNESS	8
#define LF_ROBOCOP_HIGHBRIGHTNESS	16
#define LF_ROBOCOP_FULLBRIGHTNESS	32

#define ROBOCOP_AE_RIGHT_FOOT		3
#define ROBOCOP_AE_LEFT_FOOT		4
#define ROBOCOP_AE_FIST			5

static const sound_script_default_t SOUNDS[] =
{
	{ "RoboCop.Die", CHAN_ITEM, { "ambience/sparks.wav" } },
	{ "RoboCop.Charge", CHAN_BODY, { "robocop/rc_charge.wav" } },
	{ "RoboCop.Fist", CHAN_WEAPON, { "robocop/rc_fist.wav" }, { 90, 110 } },
	{ "RoboCop.Laser", CHAN_BODY, { "robocop/rc_laser.wav" } },
	{ "RoboCop.Step", CHAN_BODY, { "robocop/rc_step1.wav", "robocop/rc_step2.wav" }, { 90, 110 } },
	{ "RoboCop.Spark", CHAN_VOICE, { "buttons/spark1.wav", "buttons/spark2.wav", "buttons/spark3.wav", "buttons/spark4.wav", "buttons/spark5.wav", "buttons/spark6.wav" }, 100, 0.6f },
};

static const visual_default_t VISUAL_EYE = visual_default_t( "RoboCop.Eye" ).Model( "sprites/gargeye1.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 0.5f );
static const visual_default_t VISUAL_SPOT = visual_default_t( "RoboCop.BeamSpot" ).Model( "sprites/gargeye1.spr" )
	.RenderMode( kRenderTransAdd ).Color( 255, 255, 255 ).Alpha( 255 ).Scale( 0.3f );
static const visual_default_t VISUAL_BEAM = visual_default_t( "RoboCop.Beam" ).Model( "sprites/smoke.spr" )
	.Beam( 32, 0, 15 ).Color( 255, 0, 0 ).Alpha( 255 );
static const visual_default_t VISUAL_WAVES[] =
{
	visual_default_t( "RoboCop.ShockWave1" ).Model( "sprites/xbeam3.spr" ).Framerate( 10.0f ).Beam( 32, 0 ).Alpha( 255 ).Color( 101, 133, 221 ).Life( 0.2f ),
	visual_default_t( "RoboCop.ShockWave2" ).Model( "sprites/xbeam3.spr" ).Framerate( 10.0f ).Beam( 32, 0 ).Alpha( 255 ).Color( 67, 85, 255 ).Life( 0.3f ),
	visual_default_t( "RoboCop.ShockWave3" ).Model( "sprites/xbeam3.spr" ).Framerate( 10.0f ).Beam( 32, 0 ).Alpha( 255 ).Color( 62, 33, 211 ).Life( 0.4f ),
};

//=========================================================
// a piece of the wreck that leaves a trail of fire
//=========================================================
class CFireTrail : public CBaseEntity
{
	DECLARE_CLASS( CFireTrail, CBaseEntity );
public:
	int ObjectCaps( void ) override { return FCAP_DONT_SAVE; }

	void Spawn( void ) override
	{
		pev->classname = MAKE_STRING( "fire_trail" );

		Vector velocity = Vector( RANDOM_FLOAT( 100.0f, 300.0f ), RANDOM_FLOAT( 100.0f, 300.0f ), RANDOM_FLOAT( 300.0f, 350.0f ));
		if( RANDOM_LONG( 0, 1 ))
			velocity.x = -velocity.x;
		if( RANDOM_LONG( 0, 1 ))
			velocity.y = -velocity.y;

		pev->movetype = MOVETYPE_BOUNCE;
		pev->solid = SOLID_NOT;
		pev->gravity = 0.5f;
		SET_MODEL( edict(), "models/grenade.mdl" ); // any model, it is not drawn
		UTIL_SetSize( pev, g_vecZero, g_vecZero );
		pev->effects |= EF_NODRAW;
		pev->speed = RANDOM_FLOAT( 0.5f, 1.5f );
		pev->iuser1 = RANDOM_LONG( 7, 13 ); // size of the flames
		SetAbsVelocity( velocity );
		SetNextThink( 0.1f );
	}

	void Think( void ) override
	{
		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, GetAbsOrigin( ));
			WRITE_BYTE( TE_EXPLOSION );
			WRITE_COORD( GetAbsOrigin().x );
			WRITE_COORD( GetAbsOrigin().y );
			WRITE_COORD( GetAbsOrigin().z );
			WRITE_SHORT( g_sModelIndexFireball );
			WRITE_BYTE( (int)( pev->iuser1 * pev->speed ));
			WRITE_BYTE( 15 );
			WRITE_BYTE( TE_EXPLFLAG_NOSOUND );
		MESSAGE_END();

		pev->speed -= 0.1f;
		ClearBits( pev->flags, FL_ONGROUND );
		if( pev->speed > 0 )
			SetNextThink( 0.1f );
		else
			UTIL_Remove( this );
	}
};

LINK_ENTITY_TO_CLASS( fire_trail, CFireTrail );

//=========================================================
// the machine
//=========================================================
enum
{
	SCHED_ROBOCOP_LASERFAIL = LAST_COMMON_SCHEDULE + 1,
};

enum
{
	TASK_ROBOCOP_LASER_SOUND = LAST_COMMON_TASK + 1,
	TASK_ROBOCOP_LASER_CHARGE,
	TASK_ROBOCOP_LASER_ON,
	TASK_ROBOCOP_MORTAR_SPAWN,
	TASK_ROBOCOP_LASER_OFF
};

class CRoboCop : public CBaseMonster
{
	DECLARE_CLASS( CRoboCop, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void UpdateOnRemove( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_MACHINE; }
	void SetYawSpeed( void ) override { pev->yaw_speed = ( m_Activity == ACT_TURN_LEFT || m_Activity == ACT_TURN_RIGHT ) ? 180 : 90; }
	void SetObjectCollisionBox( void ) override
	{
		pev->absmin = GetAbsOrigin() + Vector( -80, -80, 0 );
		pev->absmax = GetAbsOrigin() + Vector( 80, 80, 214 );
	}

	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void SetActivity( Activity NewActivity ) override;

	BOOL CheckMeleeAttack1( float flDot, float flDist ) override
	{
		return m_flNextFist <= gpGlobals->time && flDot >= 0.8f && flDist <= GetSkillValue( "robocop_sw_radius" );
	}
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckRangeAttack1( float flDot, float flDist ) override
	{
		return m_flNextLaser <= gpGlobals->time && flDot >= 0.8f && flDist > GetSkillValue( "robocop_sw_radius" ) && flDist < 4096.0f;
	}
	BOOL CheckRangeAttack2( float flDot, float flDist ) override { return FALSE; }

	void PrescheduleThink( void ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;

	Schedule_t *GetScheduleOfType( int Type ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

private:
	void FistAttack( void );
	void RemoveEffects( void );
	void UpdateLaser( void );
	void EnsureBeamAndSpot( void );
	void SetBeamPos( const Vector &pos );
	void HeadControls( float angleX, float angleY, bool atOnce );
	void AimLaser( void );
	void Wreck( void );

	EHANDLE	m_hEye;
	EHANDLE	m_hBeam;	// beam and spot are made anew after loading
	EHANDLE	m_hSpot;
	Vector	m_vecAimPos;
	BOOL	m_fAimed;
	int	m_iBeamBrightness;
	int	m_iSpotBrightness;
	int	m_iLaserFlags;
	float	m_flHeadX;
	float	m_flHeadY;
	float	m_flNextLaser;
	float	m_flNextFist;
	float	m_flSparkTime;
	int	m_iGibModel;
};

LINK_ENTITY_TO_CLASS( monster_robocop, CRoboCop );

BEGIN_DATADESC( CRoboCop )
	DEFINE_FIELD( m_hEye, FIELD_EHANDLE ),
	DEFINE_FIELD( m_vecAimPos, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_fAimed, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iBeamBrightness, FIELD_INTEGER ),
	DEFINE_FIELD( m_iSpotBrightness, FIELD_INTEGER ),
	DEFINE_FIELD( m_iLaserFlags, FIELD_INTEGER ),
	DEFINE_FIELD( m_flHeadX, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHeadY, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextLaser, FIELD_TIME ),
	DEFINE_FIELD( m_flNextFist, FIELD_TIME ),
	DEFINE_FIELD( m_flSparkTime, FIELD_TIME ),
END_DATADESC()

static Task_t tlRoboCopLaser[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_ROBOCOP_LASERFAIL },
	{ TASK_STOP_MOVING, 0 },
	{ TASK_FACE_ENEMY, 0 },
	{ TASK_SET_ACTIVITY, (float)ACT_RANGE_ATTACK1 },
	{ TASK_ROBOCOP_LASER_CHARGE, 2.0f },
	{ TASK_ROBOCOP_LASER_SOUND, 0 },
	{ TASK_ROBOCOP_LASER_ON, 1.0f },
	{ TASK_ROBOCOP_MORTAR_SPAWN, 0.1f },
	{ TASK_ROBOCOP_LASER_OFF, 1.0f },
};
static Schedule_t slRoboCopLaser[] =
{
	{ tlRoboCopLaser, ARRAYSIZE( tlRoboCopLaser ),
	bits_COND_TASK_FAILED | bits_COND_CAN_MELEE_ATTACK1 | bits_COND_HEAVY_DAMAGE, 0, "RoboCopLaser" },
};

static Task_t tlRoboCopLaserFail[] =
{
	{ TASK_ROBOCOP_LASER_OFF, 0 },
	{ TASK_SET_ACTIVITY, (float)ACT_IDLE },
	{ TASK_WAIT, 0.5f },
	{ TASK_WAIT_PVS, 0 },
};
static Schedule_t slRoboCopLaserFail[] =
{
	{ tlRoboCopLaserFail, ARRAYSIZE( tlRoboCopLaserFail ), bits_COND_CAN_ATTACK, 0, "RoboCopLaserFail" },
};

DEFINE_CUSTOM_SCHEDULES( CRoboCop )
{
	slRoboCopLaser,
	slRoboCopLaserFail,
}; IMPLEMENT_CUSTOM_SCHEDULES( CRoboCop, CBaseMonster );

void CRoboCop::Spawn( void )
{
	Precache();

	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/robocop.mdl" );
	UTIL_SetSize( pev, Vector( -40, -40, 0 ), Vector( 40, 40, 200 ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = DONT_BLEED;
	if( !pev->health )
		pev->health = GetSkillValue( "robocop_health" );
	m_flFieldOfView = VIEW_FIELD_WIDE;
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_MELEE_ATTACK1 | bits_CAP_RANGE_ATTACK1;

	MonsterInit();
	// the laser reaches far
	m_flDistTooFar = 4096.0f;

	CSprite *pEye = CreateSpriteFromVisual( GetVisual( VISUAL_EYE ), GetAbsOrigin( ));
	if( pEye )
	{
		pEye->SetAttachment( edict(), 1 );
		pEye->SetBrightness( 0 );
	}
	m_hEye = pEye;

	m_flNextFist = gpGlobals->time + 1.0f;
	m_vecAimPos = GetAbsOrigin();
}

void CRoboCop::Precache( void )
{
	PrecacheSoundScript( SOUND_HOOK_ROBOCOP_PAIN );
	PRECACHE_MODEL( pev->model ? (char *)STRING( pev->model ) : "models/robocop.mdl" );
	PRECACHE_MODEL( "models/grenade.mdl" );
	m_iGibModel = PRECACHE_MODEL( "models/metalplategibs.mdl" );
	for( const sound_script_default_t &sound : SOUNDS )
		PrecacheSoundScript( sound );
	PrecacheVisual( VISUAL_EYE );
	PrecacheVisual( VISUAL_SPOT );
	PrecacheVisual( VISUAL_BEAM );
	for( const visual_default_t &wave : VISUAL_WAVES )
		PrecacheVisual( wave );
}

void CRoboCop::RemoveEffects( void )
{
	for( EHANDLE *effect : { &m_hEye, &m_hBeam, &m_hSpot } )
	{
		if( *effect != NULL )
			UTIL_Remove( *effect );
		*effect = NULL;
	}
}

void CRoboCop::UpdateOnRemove( void )
{
	RemoveEffects();
	BaseClass::UpdateOnRemove();
}

void CRoboCop::EnsureBeamAndSpot( void )
{
	if( pev->deadflag != DEAD_NO )
		return;

	if( m_hBeam == NULL )
	{
		CBeam *pBeam = CreateBeamFromVisual( GetVisual( VISUAL_BEAM ));
		if( pBeam )
		{
			pBeam->PointEntInit( m_vecAimPos, entindex( ));
			pBeam->SetEndAttachment( 1 );
			pBeam->SetBrightness( m_iBeamBrightness );
			pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
		}
		m_hBeam = pBeam;
	}

	if( m_hSpot == NULL )
	{
		CSprite *pSpot = CreateSpriteFromVisual( GetVisual( VISUAL_SPOT ), m_vecAimPos );
		if( pSpot )
		{
			pSpot->SetBrightness( m_iSpotBrightness );
			pSpot->pev->spawnflags |= SF_SPRITE_TEMPORARY;
		}
		m_hSpot = pSpot;
	}
}

void CRoboCop::SetBeamPos( const Vector &pos )
{
	m_vecAimPos = pos;
	EnsureBeamAndSpot();

	if( m_hBeam != NULL )
	{
		CBeam *pBeam = static_cast<CBeam *>( (CBaseEntity *)m_hBeam );
		pBeam->SetStartPos( pos );
		pBeam->RelinkBeam();
	}
	if( m_hSpot != NULL )
		m_hSpot->SetAbsOrigin( pos );
}

// brightness of eye, beam and spot, pulsing with the stage of the attack
void CRoboCop::UpdateLaser( void )
{
	float fraction = 0.0f;
	if( m_iLaserFlags & LF_ROBOCOP_LOWBRIGHTNESS )
		fraction = fabs( sin( gpGlobals->time ));
	else if( m_iLaserFlags & LF_ROBOCOP_HIGHBRIGHTNESS )
		fraction = fabs( sin( gpGlobals->time * 5.0f ));
	else if( m_iLaserFlags & LF_ROBOCOP_FULLBRIGHTNESS )
		fraction = 0.875f;

	if( m_hEye != NULL )
		m_hEye->pev->renderamt = ( m_iLaserFlags & LF_ROBOCOP_LASER ) ? 255.0f * fraction : 0.0f;

	m_iBeamBrightness = ( m_iLaserFlags & LF_ROBOCOP_BEAM ) ? (int)( 255.0f * fraction ) : 0;
	m_iSpotBrightness = ( m_iLaserFlags & LF_ROBOCOP_BEAMSPOT ) ? (int)( 255.0f * fraction ) : 0;

	if( m_iBeamBrightness || m_iSpotBrightness )
		EnsureBeamAndSpot();
	if( m_hBeam != NULL )
		m_hBeam->pev->renderamt = m_iBeamBrightness;
	if( m_hSpot != NULL )
		m_hSpot->pev->renderamt = m_iSpotBrightness;
}

void CRoboCop::HeadControls( float angleX, float angleY, bool atOnce )
{
	angleY = bound( -45.0f, (float)UTIL_AngleDiff( angleY, 0.0f ), 45.0f );
	if( atOnce )
	{
		m_flHeadX = angleX;
		m_flHeadY = angleY;
	}
	else
	{
		m_flHeadX = UTIL_ApproachAngle( angleX, m_flHeadX, 4 );
		m_flHeadY = UTIL_ApproachAngle( angleY, m_flHeadY, 8 );
	}
	SetBoneController( 0, m_flHeadY );
	SetBoneController( 1, m_flHeadX );
}

void CRoboCop::PrescheduleThink( void )
{
	// the attack was broken off
	if( m_pSchedule != slRoboCopLaser && ( m_iLaserFlags & LF_ROBOCOP_BEAM ))
	{
		HeadControls( 0, 0, true );
		m_iLaserFlags = 0;
	}
	if( m_pSchedule != slRoboCopLaser && m_flNextLaser <= gpGlobals->time )
		m_iLaserFlags = LF_ROBOCOP_LASER | LF_ROBOCOP_LOWBRIGHTNESS;

	UpdateLaser();
	BaseClass::PrescheduleThink();
}

void CRoboCop::FistAttack( void )
{
	const float radius = GetSkillValue( "robocop_sw_radius" );
	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector source = GetAbsOrigin() + gpGlobals->v_right * 12.0f + gpGlobals->v_forward * 95.0f;

	for( int i = 0; i < 3; i++ )
		SendVisualWave( source + Vector( 0, 0, 16 ), radius / (( i + 1 ) * 0.2f ), GetVisual( VISUAL_WAVES[i] ));

	CBaseEntity *pEntity = NULL;
	while(( pEntity = UTIL_FindEntityInSphere( pEntity, GetAbsOrigin(), radius )) != NULL )
	{
		if( pEntity == this || pEntity->pev->takedamage == DAMAGE_NO )
			continue;

		Vector delta = pEntity->Center() - source;
		float share = Q_max( 0.0f, radius - delta.Length( )) / radius;

		if( !FVisible( pEntity ))
		{
			// behind walls only players and breakable things feel it
			if( pEntity->IsPlayer( ))
				share *= 0.5f;
			else if( !FClassnameIs( pEntity->pev, "func_breakable" ) && !FClassnameIs( pEntity->pev, "func_pushable" ))
				share = 0;
		}

		if( pEntity->IsPlayer( ))
		{
			delta = delta.Normalize();
			pEntity->SetAbsVelocity( pEntity->GetAbsVelocity() + Vector( delta.x * share * 600.0f, delta.y * share * 600.0f, share * 450.0f ));
			pEntity->pev->punchangle.x = 5;
		}
		if( share > 0 )
			pEntity->TakeDamage( pev, pev, GetSkillValue( "robocop_dmg_fist" ) * share, DMG_SONIC );
	}

	UTIL_ScreenShake( GetAbsOrigin(), 12.0f, 100.0f, 2.0f, 1000 );
	EmitSoundScript( "RoboCop.Fist" );
}

void CRoboCop::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case ROBOCOP_AE_RIGHT_FOOT:
	case ROBOCOP_AE_LEFT_FOOT:
		UTIL_ScreenShake( GetAbsOrigin(), 4.0f, 3.0f, 1.0f, 250.0f );
		EmitSoundScript( "RoboCop.Step" );
		break;
	case ROBOCOP_AE_FIST:
		FistAttack();
		m_flNextLaser = gpGlobals->time + 2.0f;
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

void CRoboCop::SetActivity( Activity NewActivity )
{
	BaseClass::SetActivity( NewActivity );
	m_flGroundSpeed = 220.0f;
}

void CRoboCop::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( IsAlive() && !( bitsDamageType & ROBOCOP_DAMAGE ))
	{
		if( pev->dmgtime != gpGlobals->time || RANDOM_LONG( 0, 100 ) < 20 )
		{
			UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 0.5f, 1.5f ));
			pev->dmgtime = gpGlobals->time;
		}
		return;
	}
	BaseClass::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CRoboCop::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	EmitSoundScript( "RoboCop.Pain" );
	if( IsAlive( ))
	{
		if( !( bitsDamageType & ROBOCOP_DAMAGE ))
			flDamage *= 0.01f;
		if( bitsDamageType & DMG_BLAST )
			SetConditions( bits_COND_LIGHT_DAMAGE );
	}
	return BaseClass::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CRoboCop::Killed( entvars_t *pevAttacker, int iGib )
{
	RemoveEffects();
	BaseClass::Killed( pevAttacker, GIB_NEVER );
}

Schedule_t *CRoboCop::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_RANGE_ATTACK1:	return slRoboCopLaser;
	case SCHED_ROBOCOP_LASERFAIL:	return slRoboCopLaserFail;
	}
	return BaseClass::GetScheduleOfType( Type );
}

void CRoboCop::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_ROBOCOP_LASER_CHARGE:
		EmitSoundScript( "RoboCop.Charge" );
		m_iLaserFlags = LF_ROBOCOP_LASER | LF_ROBOCOP_HIGHBRIGHTNESS;
		m_flWaitFinished = gpGlobals->time + pTask->flData;
		m_flNextFist = m_flNextLaser = gpGlobals->time + 9.0f;
		m_fAimed = FALSE;
		break;
	case TASK_ROBOCOP_LASER_ON:
		m_iLaserFlags = LF_ROBOCOP_LASER | LF_ROBOCOP_BEAM | LF_ROBOCOP_BEAMSPOT | LF_ROBOCOP_FULLBRIGHTNESS;
		m_flWaitFinished = gpGlobals->time + pTask->flData;
		SetBeamPos( m_vecAimPos );
		m_failSchedule = 0;
		UpdateLaser();
		break;
	case TASK_ROBOCOP_MORTAR_SPAWN:
		ExplosionCreate( m_vecAimPos, g_vecZero, edict(), (int)GetSkillValue( "robocop_dmg_mortar" ), TRUE );
		UTIL_ScreenShake( m_vecAimPos, 25.0f, 150.0f, 1.0f, 750 );
		m_flWaitFinished = gpGlobals->time + pTask->flData;
		break;
	case TASK_ROBOCOP_LASER_SOUND:
		EmitSoundScript( "RoboCop.Laser" );
		TaskComplete();
		break;
	case TASK_ROBOCOP_LASER_OFF:
		HeadControls( 0, 0, true );
		m_iLaserFlags = 0;
		UpdateLaser();
		m_flNextFist = gpGlobals->time + 2.0f;
		m_flNextLaser = gpGlobals->time + 1.0f;
		StopSoundScript( "RoboCop.Charge" );
		TaskComplete();
		break;
	case TASK_DIE:
		// glows while it breaks down
		m_flWaitFinished = gpGlobals->time + ROBOCOP_DEATH_DURATION;
		m_flSparkTime = gpGlobals->time + 0.3f;
		m_iLaserFlags = 0;
		pev->renderamt = 15;
		pev->renderfx = kRenderFxGlowShell;
		pev->rendercolor = Vector( 67, 85, 255 );
		pev->health = 0;
		EmitSoundScript( "RoboCop.Die" );
		BaseClass::StartTask( pTask );
		break;
	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

// follows the enemy with the head while the laser charges
void CRoboCop::AimLaser( void )
{
	const Vector enemyPos = m_hEnemy->Center();
	Vector target = enemyPos;
	TraceResult tr;

	// marks the ground below a walking enemy
	if( m_hEnemy->pev->movetype != MOVETYPE_FLY )
	{
		UTIL_TraceLine( enemyPos, enemyPos - Vector( 0, 0, 4096 ), ignore_monsters, edict(), &tr );
		target = tr.vecEndPos;
	}

	Vector source, angles;
	GetAttachment( 0, source, angles );
	const Vector dir = ( target - source ).Normalize();

	UTIL_TraceLine( source, source + dir * 4096.0f, dont_ignore_monsters, edict(), &tr );
	if( tr.pHit == m_hEnemy->edict( ))
		m_vecAimPos = target;
	else if( !m_fAimed || tr.flFraction == 1.0f )
		m_vecAimPos = tr.vecEndPos;
	m_fAimed = TRUE;

	Vector aim = UTIL_VecToAngles( dir );
	aim.y = UTIL_AngleDiff( aim.y, GetAbsAngles().y );
	if( fabs( aim.y ) > 60.0f )
	{
		TaskFail();
		return;
	}
	HeadControls( -aim.x, aim.y, false );
}

// the wreck loses its plates and burns
void CRoboCop::Wreck( void )
{
	const Vector origin = GetAbsOrigin();
	StopSoundScript( "RoboCop.Die" );

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( TE_BREAKMODEL );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_COORD( 200 ); // size
		WRITE_COORD( 200 );
		WRITE_COORD( 128 );
		WRITE_COORD( 0 ); // velocity
		WRITE_COORD( 0 );
		WRITE_COORD( 0 );
		WRITE_BYTE( 200 ); // randomness
		WRITE_SHORT( m_iGibModel );
		WRITE_BYTE( 20 ); // pieces
		WRITE_BYTE( 20 ); // duration
		WRITE_BYTE( BREAK_METAL );
	MESSAGE_END();

	SpawnExplosion( origin, 70, 0, 150 );

	const int trails = RANDOM_LONG( 2, 4 );
	for( int i = 0; i < trails; i++ )
		CBaseEntity::Create( "fire_trail", origin, g_vecZero, NULL );

	pev->renderamt = 0;
	pev->renderfx = kRenderFxNone;
	pev->rendercolor = g_vecZero;
	SetBodygroup( 0, 1 );
}

void CRoboCop::RunTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_ROBOCOP_LASER_ON:
	case TASK_ROBOCOP_MORTAR_SPAWN:
		if( gpGlobals->time > m_flWaitFinished )
			TaskComplete();
		break;
	case TASK_ROBOCOP_LASER_CHARGE:
		if( m_hEnemy == NULL )
		{
			TaskFail();
			break;
		}
		if( gpGlobals->time > m_flWaitFinished )
			TaskComplete();
		AimLaser();
		break;
	case TASK_DIE:
		if( m_fSequenceFinished && pev->frame >= 255.0f && m_flWaitFinished <= gpGlobals->time )
		{
			Wreck();
			BaseClass::RunTask( pTask );
			break;
		}
		if( gpGlobals->time <= m_flSparkTime )
		{
			Vector head, angles;
			GetAttachment( 0, head, angles );
			Vector spark = GetAbsOrigin();
			spark.x = ( spark.x + head.x ) * 0.5f + RANDOM_FLOAT( -pev->size.x, pev->size.x ) * 0.3f;
			spark.y = ( spark.y + head.y ) * 0.5f + RANDOM_FLOAT( -pev->size.y, pev->size.y ) * 0.3f;
			spark.z += RANDOM_FLOAT( 0, 4 );
			CBaseEntity::Create( "spark_shower", spark, g_vecZero, NULL );
			EmitSoundScript( "RoboCop.Spark" );
			m_flSparkTime = gpGlobals->time + 0.5f;
		}
		break;
	default:
		BaseClass::RunTask( pTask );
		break;
	}
}
