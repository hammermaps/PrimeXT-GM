/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// headcrab.cpp - tiny, jumpy alien parasite
//=========================================================

#include	"headcrab.h"
#include "entity_sounds.h"
#include "../entity_templates.h"

LINK_ENTITY_TO_CLASS( monster_headcrab, CHeadCrab );

BEGIN_DATADESC( CHeadCrab )
	DEFINE_FUNCTION( LeapTouch ),
END_DATADESC()

Task_t	tlHCRangeAttack1[] =
{
	{ TASK_STOP_MOVING,			(float)0		},
	{ TASK_FACE_IDEAL,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE	},
	{ TASK_FACE_IDEAL,			(float)0		},
	{ TASK_WAIT_RANDOM,			(float)0.5		},
};

Schedule_t	slHCRangeAttack1[] =
{
	{ 
		tlHCRangeAttack1,
		ARRAYSIZE ( tlHCRangeAttack1 ), 
		bits_COND_ENEMY_OCCLUDED	|
		bits_COND_NO_AMMO_LOADED,
		0,
		"HCRangeAttack1"
	},
};

Task_t	tlHCRangeAttack1Fast[] =
{
	{ TASK_STOP_MOVING,			(float)0		},
	{ TASK_FACE_IDEAL,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
	{ TASK_SET_ACTIVITY,		(float)ACT_IDLE	},
};

Schedule_t	slHCRangeAttack1Fast[] =
{
	{ 
		tlHCRangeAttack1Fast,
		ARRAYSIZE ( tlHCRangeAttack1Fast ), 
		bits_COND_ENEMY_OCCLUDED	|
		bits_COND_NO_AMMO_LOADED,
		0,
		"HCRAFast"
	},
};

DEFINE_CUSTOM_SCHEDULES( CHeadCrab )
{
	slHCRangeAttack1,
	slHCRangeAttack1Fast,
};

static const sound_script_default_t SOUND_LEAP = { "Headcrab.Leap", CHAN_WEAPON,
	{ "headcrab/hc_attack1.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_IDLE = { "Headcrab.Idle", CHAN_VOICE,
	{ "headcrab/hc_idle1.wav", "headcrab/hc_idle2.wav", "headcrab/hc_idle3.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_ALERT = { "Headcrab.Alert", CHAN_VOICE,
	{ "headcrab/hc_alert1.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_PAIN = { "Headcrab.Pain", CHAN_VOICE,
	{ "headcrab/hc_pain1.wav", "headcrab/hc_pain2.wav", "headcrab/hc_pain3.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_ATTACK = { "Headcrab.Attack", CHAN_VOICE,
	{ "headcrab/hc_attack2.wav", "headcrab/hc_attack3.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_DIE = { "Headcrab.Die", CHAN_VOICE,
	{ "headcrab/hc_die1.wav", "headcrab/hc_die2.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };
static const sound_script_default_t SOUND_BITE = { "Headcrab.Bite", CHAN_WEAPON,
	{ "headcrab/hc_headbite.wav" }, PITCH_NORM, 1.0f, ATTN_IDLE };

IMPLEMENT_CUSTOM_SCHEDULES( CHeadCrab, CBaseMonster );

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int	CHeadCrab :: Classify ( void )
{
	return m_iClass ? m_iClass : CLASS_ALIEN_PREY;
}

//=========================================================
// Center - returns the real center of the headcrab.  The 
// bounding box is much larger than the actual creature so 
// this is needed for targeting
//=========================================================
Vector CHeadCrab :: Center ( void )
{
	return Vector( GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z + 6 );
}


Vector CHeadCrab :: BodyTarget( const Vector &posSrc ) 
{ 
	return Center( );
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CHeadCrab :: SetYawSpeed ( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_IDLE:			
		ys = 30;
		break;
	case ACT_RUN:			
	case ACT_WALK:			
		ys = 20;
		break;
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 60;
		break;
	case ACT_RANGE_ATTACK1:	
		ys = 30;
		break;
	default:
		ys = 30;
		break;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//=========================================================
void CHeadCrab :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
		case HC_AE_JUMPATTACK:
		{
			ClearBits( pev->flags, FL_ONGROUND );

			// take him off ground so engine doesn't instantly reset onground 
			UTIL_SetOrigin( this, GetAbsOrigin() + Vector ( 0, 0, 1 ));
			UTIL_MakeVectors( GetAbsAngles() );

			Vector vecJumpDir;
			if (m_hEnemy != NULL)
			{
				float gravity = g_psv_gravity->value;
				if (gravity <= 1)
					gravity = 1;

				// How fast does the headcrab need to travel to reach that height given gravity?
				float height = (m_hEnemy->EyePosition().z - GetAbsOrigin().z);
				if (height < 16)
					height = 16;
				height = Q_min( height, EntityTemplates_LeapHeight( this, height ));
				float speed = sqrt( 2 * gravity * height );
				float time = speed / gravity;

				// Scale the sideways velocity to get there at the right time
				vecJumpDir = (m_hEnemy->EyePosition() - GetAbsOrigin());
				vecJumpDir = vecJumpDir * ( 1.0 / time );

				// Speed to offset gravity at the desired height
				vecJumpDir.z = speed;

				// Don't jump too far/fast
				float distance = vecJumpDir.Length();
				
				const float maxSpeed = EntityTemplates_LeapSpeed( this, 650.0f );
				if (distance > maxSpeed)
				{
					vecJumpDir = vecJumpDir * ( maxSpeed / distance );
				}
			}
			else
			{
				// jump hop, don't care where
				vecJumpDir = Vector( gpGlobals->v_forward.x, gpGlobals->v_forward.y, gpGlobals->v_up.z ) * 350;
			}

			if ( RANDOM_LONG(0,2) != 0 )
				AttackSound();

			SetAbsVelocity( vecJumpDir );
			m_flNextAttack = gpGlobals->time + 2;
		}
		break;

		default:
			CBaseMonster::HandleAnimEvent( pEvent );
			break;
	}
}

//=========================================================
// Spawn
//=========================================================
void CHeadCrab :: Spawn()
{
	Precache( );

	if (pev->model)
		SET_MODEL(ENT(pev), STRING(pev->model)); //LRC
	else
		SET_MODEL(ENT(pev), "models/headcrab.mdl");
	UTIL_SetSize(pev, Vector(-12, -12, 0), Vector(12, 12, 24));

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	m_bloodColor		= BLOOD_COLOR_GREEN;
	pev->effects		= 0;
	if (!pev->health) pev->health	= GetSkillValue( "headcrab_health" );
	pev->view_ofs		= Vector ( 0, 0, 20 );// position of the eyes relative to monster's origin.
	pev->yaw_speed		= 5;//!!! should we put this in the monster's changeanim function since turn rates may vary with state/anim?
	m_flFieldOfView		= 0.5;// indicates the width of this monster's forward view cone ( as a dotproduct result )
	m_MonsterState		= MONSTERSTATE_NONE;

	MonsterInit();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CHeadCrab :: Precache()
{

	if (pev->model)
		PRECACHE_MODEL((char*)STRING(pev->model)); //LRC
	else
		PRECACHE_MODEL("models/headcrab.mdl");

	PrecacheSoundScript( SOUND_IDLE );
	PrecacheSoundScript( SOUND_ALERT );
	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_ATTACK );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_BITE );
	PrecacheSoundScript( SOUND_LEAP );
	if( !FStrEq( SoundPrefix(), "Headcrab" ))
	{
		for( const sound_script_default_t *sound : { &SOUND_IDLE, &SOUND_ALERT, &SOUND_PAIN, &SOUND_ATTACK, &SOUND_DIE, &SOUND_BITE, &SOUND_LEAP } )
			PrecacheSoundScript( va( "%s%s", SoundPrefix(), strchr( sound->name, '.' )), *sound );
	}
}	


//=========================================================
// RunTask 
//=========================================================
void CHeadCrab :: RunTask ( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
	case TASK_RANGE_ATTACK2:
		{
			if ( m_fSequenceFinished )
			{
				TaskComplete();
				SetTouch( NULL );
				m_IdealActivity = ACT_IDLE;
			}
			break;
		}
	default:
		{
			CBaseMonster :: RunTask(pTask);
		}
	}
}

//=========================================================
// LeapTouch - this is the headcrab's touch function when it
// is in the air
//=========================================================
void CHeadCrab :: LeapTouch ( CBaseEntity *pOther )
{
	if ( !pOther->pev->takedamage )
	{
		return;
	}

	if ( pOther->Classify() == Classify() )
	{
		return;
	}

	// Don't hit if back on ground
	if ( !FBitSet( pev->flags, FL_ONGROUND ) )
	{
		BiteSound();
		
		pOther->TakeDamage( pev, pev, EntityTemplates_LeapDamage( this, GetDamageAmount( )), DMG_SLASH );
		EntityTemplates_LeapPunch( this, pOther );
	}

	SetTouch( NULL );
}

//=========================================================
// PrescheduleThink
//=========================================================
void CHeadCrab :: PrescheduleThink ( void )
{
	// make the crab coo a little bit in combat state
	if ( m_MonsterState == MONSTERSTATE_COMBAT && RANDOM_FLOAT( 0, 5 ) < 0.1 )
	{
		IdleSound();
	}
}

void CHeadCrab :: StartTask ( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;

	switch ( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
		{
			LeapSound();
			m_IdealActivity = ACT_RANGE_ATTACK1;
			SetTouch( &CHeadCrab::LeapTouch );
			break;
		}
	default:
		{
			CBaseMonster :: StartTask( pTask );
		}
	}
}


//=========================================================
// CheckRangeAttack1
//=========================================================
BOOL CHeadCrab :: CheckRangeAttack1 ( float flDot, float flDist )
{
	if ( FBitSet( pev->flags, FL_ONGROUND ) && flDist <= 256 && flDot >= 0.65 )
	{
		return TRUE;
	}
	return FALSE;
}

//=========================================================
// CheckRangeAttack2
//=========================================================
BOOL CHeadCrab :: CheckRangeAttack2 ( float flDot, float flDist )
{
	return FALSE;
	// BUGBUG: Why is this code here?  There is no ACT_RANGE_ATTACK2 animation.  I've disabled it for now.
#if 0
	if ( FBitSet( pev->flags, FL_ONGROUND ) && flDist > 64 && flDist <= 256 && flDot >= 0.5 )
	{
		return TRUE;
	}
	return FALSE;
#endif
}

int CHeadCrab :: TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	// Don't take any acid damage -- BigMomma's mortar is acid
	if ( bitsDamageType & DMG_ACID )
		flDamage = 0;

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

//=========================================================
// IdleSound
//=========================================================

void CHeadCrab :: IdleSound ( void )
{
	EmitSoundScript( va( "%s.Idle", SoundPrefix( )), GetVoice() );
}

//=========================================================
// AlertSound 
//=========================================================
void CHeadCrab :: AlertSound ( void )
{
	EmitSoundScript( va( "%s.Alert", SoundPrefix( )), GetVoice() );
}

//=========================================================
// AlertSound 
//=========================================================
void CHeadCrab :: PainSound ( void )
{
	EmitSoundScript( va( "%s.Pain", SoundPrefix( )), GetVoice() );
}

//=========================================================
// DeathSound 
//=========================================================
void CHeadCrab :: DeathSound ( void )
{
	EmitSoundScript( va( "%s.Die", SoundPrefix( )), GetVoice() );
}

void CHeadCrab :: LeapSound ( void )
{
	EmitSoundScript( va( "%s.Leap", SoundPrefix( )), GetVoice() );
}

void CHeadCrab :: AttackSound ( void )
{
	EmitSoundScript( va( "%s.Attack", SoundPrefix( )), GetVoice() );
}

void CHeadCrab :: BiteSound ( void )
{
	EmitSoundScript( va( "%s.Bite", SoundPrefix( )), GetVoice() );
}

Schedule_t* CHeadCrab :: GetScheduleOfType ( int Type )
{
	switch	( Type )
	{
		case SCHED_RANGE_ATTACK1:
		{
			return &slHCRangeAttack1[ 0 ];
		}
		break;
	}

	return CBaseMonster::GetScheduleOfType( Type );
}
