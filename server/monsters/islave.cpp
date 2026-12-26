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
// Alien slave monster
//=========================================================

#include	"islave.h"
#include "skill_values.h"
#include "entity_sounds.h"
#include "visuals.h"
#include "entity_templates.h"

extern Schedule_t	slSlaveHeal[];

LINK_ENTITY_TO_CLASS( monster_alien_slave, CISlave );
LINK_ENTITY_TO_CLASS( monster_vortigaunt, CISlave );

BEGIN_DATADESC( CISlave )
	DEFINE_FIELD( m_iBravery, FIELD_INTEGER ),
	DEFINE_AUTO_ARRAY( m_pBeam, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_iBeams, FIELD_INTEGER ),
	DEFINE_FIELD( m_flNextAttack, FIELD_TIME ),
	DEFINE_FIELD( m_voicePitch, FIELD_INTEGER ),
	DEFINE_FIELD( m_hDead, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flEnergy, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextHealCheck, FIELD_TIME ),
	DEFINE_FIELD( m_fWasRevived, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flFullHealth, FIELD_FLOAT ),
END_DATADESC()

// colours of their own, a template can change all beams of one vortigaunt with them
static const visual_default_t VISUAL_ZAP_COLOR = visual_default_t( "Vortigaunt.ZapBeamColor" ).Color( 180, 255, 96 );
static const visual_default_t VISUAL_ARM_COLOR = visual_default_t( "Vortigaunt.ArmBeamColor" ).Color( 96, 128, 16 );
static const visual_default_t VISUAL_LIGHT_COLOR = visual_default_t( "Vortigaunt.BeamLightColor" ).Color( 255, 180, 96 );
static const visual_default_t VISUAL_ZAP_BEAM = visual_default_t( "Vortigaunt.ZapBeam" ).Model( "sprites/lgtning.spr" ).Alpha( 255 ).Beam( 50, 20 );
static const visual_default_t VISUAL_POWERUP_BEAM = visual_default_t( "Vortigaunt.PowerupBeam" ).Model( "sprites/lgtning.spr" ).Alpha( 64 ).Beam( 30, 80 );
static const visual_default_t VISUAL_REVIVAL_BEAM = visual_default_t( "Vortigaunt.RevivalBeam" ).Model( "sprites/lgtning.spr" ).Alpha( 255 ).Beam( 30, 80 );
static const visual_default_t VISUAL_POWERUP_LIGHT = visual_default_t( "Vortigaunt.PowerupLight" ).Radius( 120.0f );

static const sound_script_default_t SOUND_IDLE = { "Vortigaunt.Idle", CHAN_VOICE,
	{ "SLV_IDLE" }, PITCH_NORM, 0.85f };
static const sound_script_default_t SOUND_ALERT = { "Vortigaunt.Alert", CHAN_VOICE,
	{ "SLV_ALERT" }, PITCH_NORM, 0.85f };
static const sound_script_default_t SOUND_ZAP_POWERUP = { "Vortigaunt.ZapPowerup", CHAN_WEAPON,
	{ "debris/zap4.wav" } };
static const sound_script_default_t SOUND_ZAP_SHOOT = { "Vortigaunt.ZapShoot", CHAN_WEAPON,
	{ "hassault/hw_shoot1.wav" }, { 130, 160 } };
static const sound_script_default_t SOUND_PAIN = { "Vortigaunt.Pain", CHAN_WEAPON,
	{ "aslave/slv_pain1.wav", "aslave/slv_pain2.wav" } };
static const sound_script_default_t SOUND_DIE = { "Vortigaunt.Die", CHAN_WEAPON,
	{ "aslave/slv_die1.wav", "aslave/slv_die2.wav" } };

extern DLL_GLOBAL int		g_iSkillLevel;

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int	CISlave :: Classify ( void )
{
	return m_iClass ? m_iClass : CLASS_ALIEN_MILITARY;
}


int CISlave::IRelationship( CBaseEntity *pTarget )
{
	if ( (pTarget->IsPlayer()) )
		if ( (pev->spawnflags & SF_MONSTER_WAIT_UNTIL_PROVOKED ) && ! (m_afMemory & bits_MEMORY_PROVOKED ))
			return R_NO;
	return CBaseMonster::IRelationship( pTarget );
}


void CISlave :: CallForHelp( char *szClassname, float flDist, EHANDLE hEnemy, Vector &vecLocation )
{
	// ALERT( at_aiconsole, "help " );

	// skip ones not on my netname
	if ( FStringNull( pev->netname ))
		return;

	CBaseEntity *pEntity = NULL;

	while(( pEntity = UTIL_FindEntityByString( pEntity, "netname", STRING( pev->netname ))) != NULL )
	{
		float d = (GetAbsOrigin() - pEntity->GetAbsOrigin()).Length();
		if (d < flDist)
		{
			CBaseMonster *pMonster = pEntity->MyMonsterPointer( );
			if (pMonster)
			{
				pMonster->m_afMemory |= bits_MEMORY_PROVOKED;
				pMonster->PushEnemy( hEnemy, vecLocation );
			}
		}
	}
}


//=========================================================
// ALertSound - scream
//=========================================================
void CISlave :: AlertSound( void )
{
	if ( m_hEnemy != NULL )
	{
		EmitSoundScript( "Vortigaunt.Alert", GetVoice() );

		CallForHelp( "monster_alien_slave", 512, m_hEnemy, m_vecEnemyLKP );
	}
}

//=========================================================
// IdleSound
//=========================================================
void CISlave :: IdleSound( void )
{
	if (RANDOM_LONG( 0, 2 ) == 0)
	{
		EmitSoundScript( "Vortigaunt.Idle", GetVoice() );
	}

#if 0
	int side = RANDOM_LONG( 0, 1 ) * 2 - 1;

	ClearBeams( );
	ArmBeam( side );

	UTIL_MakeAimVectors( GetAbsAngles() );
	Vector vecSrc = GetAbsOrigin() + gpGlobals->v_right * 2 * side;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSrc );
		WRITE_BYTE( TE_DLIGHT );
		WRITE_COORD( vecSrc.x );	// X
		WRITE_COORD( vecSrc.y );	// Y
		WRITE_COORD( vecSrc.z );	// Z
		WRITE_BYTE( 8 );		// radius * 0.1
		WRITE_BYTE( 255 );		// r
		WRITE_BYTE( 180 );		// g
		WRITE_BYTE( 96 );		// b
		WRITE_BYTE( 10 );		// time * 10
		WRITE_BYTE( 0 );		// decay * 0.1
	MESSAGE_END( );

	EMIT_SOUND_DYN( ENT(pev), CHAN_WEAPON, "debris/zap1.wav", 1, ATTN_NORM, 0, 100 );
#endif
}

//=========================================================
// PainSound
//=========================================================
void CISlave :: PainSound( void )
{
	if (RANDOM_LONG( 0, 2 ) == 0)
	{
		EmitSoundScript( "Vortigaunt.Pain", GetVoice() );
	}
}

//=========================================================
// DieSound
//=========================================================

void CISlave :: DeathSound( void )
{
	EmitSoundScript( "Vortigaunt.Die", GetVoice() );
}


//=========================================================
// ISoundMask - returns a bit mask indicating which types
// of sounds this monster regards. 
//=========================================================
int CISlave :: ISoundMask ( void) 
{
	return	bits_SOUND_WORLD	|
			bits_SOUND_COMBAT	|
			bits_SOUND_DANGER	|
			bits_SOUND_PLAYER;
}


void CISlave::Killed( entvars_t *pevAttacker, int iGib )
{
	ClearBeams( );
	CSquadMonster::Killed( pevAttacker, iGib );
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CISlave :: SetYawSpeed ( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_WALK:		
		ys = 50;	
		break;
	case ACT_RUN:		
		ys = 70;
		break;
	case ACT_IDLE:		
		ys = 50;
		break;
	default:
		ys = 90;
		break;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//
// Returns number of events handled, 0 if none.
//=========================================================
void CISlave :: HandleAnimEvent( MonsterEvent_t *pEvent )
{
	// ALERT( at_console, "event %d : %f\n", pEvent->event, pev->frame );
	switch( pEvent->event )
	{
		case ISLAVE_AE_CLAW:
		{
			// SOUND HERE!
			CBaseEntity *pHurt = CheckTraceHullAttack( 70, GetSkillValue( "islave_dmg_claw" ), DMG_SLASH );
			if ( pHurt )
			{
				if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
				{
					pHurt->pev->punchangle.z = -18;
					pHurt->pev->punchangle.x = 5;
				}
				// Play a random attack hit sound
				EmitSoundScript( "Vortigaunt.AttackHit", GetVoice() );
			}
			else
			{
				// Play a random attack miss sound
				EmitSoundScript( "Vortigaunt.AttackMiss", GetVoice() );
			}
		}
		break;

		case ISLAVE_AE_CLAWRAKE:
		{
			CBaseEntity *pHurt = CheckTraceHullAttack( 70, GetSkillValue( "islave_dmg_clawrake" ), DMG_SLASH );
			if ( pHurt )
			{
				if ( pHurt->pev->flags & (FL_MONSTER|FL_CLIENT) )
				{
					pHurt->pev->punchangle.z = -18;
					pHurt->pev->punchangle.x = 5;
				}
				EmitSoundScript( "Vortigaunt.AttackHit", GetVoice() );
			}
			else
			{
				EmitSoundScript( "Vortigaunt.AttackMiss", GetVoice() );
			}
		}
		break;

		case ISLAVE_AE_ZAP_POWERUP:
		{
			// speed up attack depending on the difficulty
			pev->framerate = Q_max( GetSkillValue( "islave_zap_rate" ), 0.1f );

			UTIL_MakeAimVectors( GetAbsAngles() );

			if (m_iBeams == 0)
			{
				visual_t light = *GetVisual( VISUAL_POWERUP_LIGHT );
				if( !light.Has( VISUAL_COLOR ))
					memcpy( light.color, GetVisual( VISUAL_LIGHT_COLOR )->color, sizeof( light.color ));
				if( !light.Has( VISUAL_LIFE ))
					light.life = 2.0f / pev->framerate;
				SendVisualLight( GetAbsOrigin() + gpGlobals->v_forward * 2, &light );

			}
			if (m_hDead != NULL)
			{
				WackBeam( -1, m_hDead );
				WackBeam( 1, m_hDead );
			}
			else
			{
				ArmBeam( -1 );
				ArmBeam( 1 );
				BeamGlow( );
			}

			sound_modifier_t rising;
			rising.pitchShift = m_iBeams * 10;
			EmitSoundScript( "Vortigaunt.ZapPowerup", rising );
			pev->skin = m_iBeams / 2;
		}
		break;

		case ISLAVE_AE_ZAP_SHOOT:
		{
			ClearBeams( );

			if( m_hDead != NULL )
			{
				CBaseEntity *pFriend = m_hDead;
				m_hDead = NULL;

				if( CanBeRevived( pFriend ))
				{
					Revive( (CISlave *)pFriend );
					SpendEnergy( pev->max_health );
				}
				else if( IsWounded( pFriend ) && m_flEnergy > 0.0f )
				{
					const float amount = Q_min( GetSkillValue( "islave_dmg_zap" ), m_flEnergy );
					pFriend->TakeHealth( amount, DMG_GENERIC );
					SpendEnergy( amount );
				}
				else break;

				WackBeam( -1, pFriend );
				WackBeam( 1, pFriend );
				EmitSoundScript( "Vortigaunt.ZapShoot" );
				break;
			}
			ClearMultiDamage();

			UTIL_MakeAimVectors( GetAbsAngles() );

			ZapBeam( -1 );
			ZapBeam( 1 );

			EmitSoundScript( "Vortigaunt.ZapShoot" );
			// STOP_SOUND( ENT(pev), CHAN_WEAPON, "debris/zap4.wav" );
			ApplyMultiDamage(pev, pev);

			m_flNextAttack = gpGlobals->time + RANDOM_FLOAT( 0.5, 4.0 );
		}
		break;

		case ISLAVE_AE_ZAP_DONE:
		{
			ClearBeams( );
		}
		break;

		default:
			CSquadMonster::HandleAnimEvent( pEvent );
			break;
	}
}

//=========================================================
// CheckRangeAttack1 - normal beam attack 
//=========================================================
BOOL CISlave :: CheckRangeAttack1 ( float flDot, float flDist )
{
	if (m_flNextAttack > gpGlobals->time)
	{
		return FALSE;
	}

	return CSquadMonster::CheckRangeAttack1( flDot, flDist );
}

//=========================================================
// CheckRangeAttack2 - check bravery and try to resurect dead comrades
//=========================================================
BOOL CISlave :: CheckRangeAttack2 ( float flDot, float flDist )
{
	return FALSE;

	if (m_flNextAttack > gpGlobals->time)
	{
		return FALSE;
	}

	m_hDead = NULL;
	m_iBravery = 0;

	CBaseEntity *pEntity = NULL;
	while ((pEntity = UTIL_FindEntityByClassname( pEntity, "monster_alien_slave" )) != NULL)
	{
		TraceResult tr;

		UTIL_TraceLine( EyePosition( ), pEntity->EyePosition( ), ignore_monsters, ENT(pev), &tr );
		if (tr.flFraction == 1.0 || tr.pHit == pEntity->edict())
		{
			if (pEntity->pev->deadflag == DEAD_DEAD)
			{
				float d = (GetAbsOrigin() - pEntity->GetAbsOrigin()).Length();
				if (d < flDist)
				{
					m_hDead = pEntity;
					flDist = d;
				}
				m_iBravery--;
			}
			else
			{
				m_iBravery++;
			}
		}
	}
	if (m_hDead != NULL)
		return TRUE;
	else
		return FALSE;
}


//=========================================================
// StartTask
//=========================================================
void CISlave :: StartTask ( Task_t *pTask )
{
	ClearBeams( );

	CSquadMonster :: StartTask ( pTask );
}


//=========================================================
// Spawn
//=========================================================
void CISlave :: Spawn()
{
	Precache( );

	if (pev->model)
		SET_MODEL(ENT(pev), STRING(pev->model)); //LRC
	else
		SET_MODEL(ENT(pev), "models/islave.mdl");
	UTIL_SetSize(pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX);

	pev->solid			= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	m_bloodColor		= BLOOD_COLOR_GREEN;
	pev->effects		= 0;
	if (!pev->health) pev->health	= GetSkillValue( "islave_health" );
	pev->view_ofs		= Vector ( 0, 0, 64 );// position of the eyes relative to monster's origin.
	m_flFieldOfView		= VIEW_FIELD_WIDE; // NOTE: we need a wide field of view so npc will notice player and say hello
	m_MonsterState		= MONSTERSTATE_NONE;
	m_afCapability		= bits_CAP_HEAR | bits_CAP_TURN_HEAD | bits_CAP_RANGE_ATTACK2 | bits_CAP_DOORS_GROUP;

	m_voicePitch		= RANDOM_LONG( 85, 110 );

	MonsterInit();
	m_flFullHealth = pev->health;

	// a leader starts with energy
	if( !m_flEnergy && FBitSet( pev->spawnflags, SF_SQUADMONSTER_LEADER ))
		m_flEnergy = MaxEnergy();
}

void CISlave :: KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "energy" ))
	{
		m_flEnergy = Q_atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

void CISlave :: SpendEnergy( float energy )
{
	// may go below zero, a leader spends less
	m_flEnergy -= FBitSet( pev->spawnflags, SF_SQUADMONSTER_LEADER ) ? energy * 0.5f : energy;
}

bool CISlave :: IsWounded( CBaseEntity *pEntity ) const
{
	return pEntity && pEntity != this && pEntity->IsAlive() && pEntity->pev->health <= Q_min( pEntity->pev->max_health * 0.5f, 20.0f );
}

bool CISlave :: CanBeRevived( CBaseEntity *pEntity ) const
{
	if( !pEntity || pEntity->pev->deadflag != DEAD_DEAD || FBitSet( pEntity->pev->flags, FL_KILLME )
		|| !FClassnameIs( pEntity->pev, STRING( pev->classname )) || ((CISlave *)pEntity )->m_fWasRevived )
		return false;

	// room to stand up
	const Vector origin = pEntity->GetAbsOrigin() + Vector( 0.0f, 0.0f, 38.0f );
	TraceResult tr;
	UTIL_TraceHull( origin, origin - Vector( 0.0f, 0.0f, 2.0f ), dont_ignore_monsters, human_hull, pEntity->edict(), &tr );
	return !tr.fAllSolid && !tr.fStartSolid;
}

void CISlave :: Revive( CISlave *pDead )
{
	pDead->pev->health = pDead->m_flFullHealth;
	pDead->pev->rendermode = kRenderNormal;
	pDead->pev->renderamt = 255;
	pDead->pev->owner = NULL;	// its maker has counted the death already
	pDead->Spawn();
	pDead->m_fWasRevived = true;
	pDead->m_flEnergy = 0.0f;
	if( m_hEnemy != NULL )
		pDead->PushEnemy( m_hEnemy, m_vecEnemyLKP );
}

// Looks for a fallen or hurt friend and goes there
Schedule_t *CISlave :: GetHealSchedule( void )
{
	if( m_flEnergy <= 0.0f || gpGlobals->time < m_flNextHealCheck || HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
		return NULL;
	m_flNextHealCheck = gpGlobals->time + 2.0f;

	const bool canRevive = GetSkillValue( "islave_revival" ) > 0.0f;
	CBaseEntity *pEntity = NULL, *pBest = NULL;
	float best = 784.0f;

	while(( pEntity = UTIL_FindEntityByClassname( pEntity, STRING( pev->classname ))) != NULL )
	{
		const float dist = ( pEntity->GetAbsOrigin() - GetAbsOrigin()).Length();
		if( pEntity == this || dist >= best || !FVisible( pEntity->Center( )))
			continue;
		if(( canRevive && CanBeRevived( pEntity )) || IsWounded( pEntity ))
		{
			pBest = pEntity;
			best = dist;
		}
	}

	if( !pBest )
		return NULL;

	m_hDead = pBest;
	m_hTargetEnt = pBest;
	return slSlaveHeal;
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CISlave :: Precache()
{
	for( const visual_default_t *visual : { &VISUAL_ZAP_COLOR, &VISUAL_ARM_COLOR, &VISUAL_LIGHT_COLOR, &VISUAL_ZAP_BEAM, &VISUAL_POWERUP_BEAM, &VISUAL_REVIVAL_BEAM, &VISUAL_POWERUP_LIGHT } )
		PrecacheVisual( *visual );
	if (pev->model)
		PRECACHE_MODEL((char*)STRING(pev->model)); //LRC
	else
		PRECACHE_MODEL("models/islave.mdl");
	PRECACHE_MODEL("sprites/lgtning.spr");
	PRECACHE_SOUND("debris/zap1.wav");
	PRECACHE_SOUND("weapons/electro4.wav");
	PRECACHE_SOUND("zombie/zo_pain2.wav");
	PRECACHE_SOUND("headcrab/hc_headbite.wav");
	PRECACHE_SOUND("weapons/cbar_miss1.wav");

	UTIL_PrecacheOther( "test_effect" );

	PrecacheSoundScript( "Vortigaunt.AttackHit", SOUND_NPC_ATTACK_HIT );
	PrecacheSoundScript( "Vortigaunt.AttackMiss", SOUND_NPC_ATTACK_MISS );
	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_IDLE );
	PrecacheSoundScript( SOUND_ALERT );
	PrecacheSoundScript( SOUND_ZAP_POWERUP );
	PrecacheSoundScript( SOUND_ZAP_SHOOT );
}	


//=========================================================
// TakeDamage - get provoked when injured
//=========================================================

int CISlave :: TakeDamage( entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
{
	// don't slash one of your own
	if ((bitsDamageType & DMG_SLASH) && pevAttacker && IRelationship( Instance(pevAttacker) ) < R_DL)
		return 0;

	//LRC - if my player reaction has been overridden, leave this alone
	if (m_iPlayerReact == 0)
		m_afMemory |= bits_MEMORY_PROVOKED;

	return CSquadMonster::TakeDamage(pevInflictor, pevAttacker, flDamage, bitsDamageType);
}


void CISlave::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType)
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if (bitsDamageType & DMG_SHOCK)
		return;

	CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}


//=========================================================
// AI Schedules Specific to this monster
//=========================================================



// primary range attack
Task_t	tlSlaveAttack1[] =
{
	{ TASK_STOP_MOVING,			0				},
	{ TASK_FACE_IDEAL,			(float)0		},
	{ TASK_RANGE_ATTACK1,		(float)0		},
};

Schedule_t	slSlaveAttack1[] =
{
	{ 
		tlSlaveAttack1,
		ARRAYSIZE ( tlSlaveAttack1 ), 
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_HEAR_SOUND |
		bits_COND_HEAVY_DAMAGE, 

		bits_SOUND_DANGER,
		"Slave Range Attack1"
	},
};


// to a friend who is down or hurt, then the zap as the attack
Task_t	tlSlaveHeal[] =
{
	{ TASK_STOP_MOVING,				0 },
	{ TASK_MOVE_TO_TARGET_RANGE,	(float)128 },
	{ TASK_FACE_TARGET,				0 },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_RANGE_ATTACK1 },
};

Schedule_t	slSlaveHeal[] =
{
	{
		tlSlaveHeal,
		ARRAYSIZE( tlSlaveHeal ),
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"Slave Heal or Revive"
	},
};

DEFINE_CUSTOM_SCHEDULES( CISlave )
{
	slSlaveAttack1,
	slSlaveHeal,
};

IMPLEMENT_CUSTOM_SCHEDULES( CISlave, CSquadMonster );


//=========================================================
//=========================================================
Schedule_t *CISlave :: GetSchedule( void )
{
	ClearBeams( );

/*
	if (pev->spawnflags)
	{
		pev->spawnflags = 0;
		return GetScheduleOfType( SCHED_RELOAD );
	}
*/

	if ( HasConditions( bits_COND_HEAR_SOUND ) )
	{
		CSound *pSound;
		pSound = PBestSound();

		ASSERT( pSound != NULL );

		if ( pSound && (pSound->m_iType & bits_SOUND_DANGER) )
			return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
		if ( pSound->m_iType & bits_SOUND_COMBAT )
			m_afMemory |= bits_MEMORY_PROVOKED;
	}

	// a friend comes first while nobody is at its throat
	m_hDead = NULL;
	if( m_MonsterState == MONSTERSTATE_COMBAT || m_MonsterState == MONSTERSTATE_ALERT || m_MonsterState == MONSTERSTATE_IDLE )
	{
		if( Schedule_t *pHeal = GetHealSchedule( ))
			return pHeal;
	}

	switch (m_MonsterState)
	{
	case MONSTERSTATE_COMBAT:
// dead enemy
		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
		{
			// call base class, all code to handle dead enemies is centralized there.
			return CBaseMonster :: GetSchedule();
		}

		if (pev->health < 20 || m_iBravery < 0)
		{
			if (!HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
			{
				m_failSchedule = SCHED_CHASE_ENEMY;
				if (HasConditions( bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE))
				{
					return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
				}
				if ( HasConditions ( bits_COND_SEE_ENEMY ) && HasConditions ( bits_COND_ENEMY_FACING_ME ) )
				{
					// ALERT( at_console, "exposed\n");
					return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
				}
			}
		}
		break;
	}
	return CSquadMonster::GetSchedule( );
}


Schedule_t *CISlave :: GetScheduleOfType ( int Type ) 
{
	switch	( Type )
	{
	case SCHED_FAIL:
		if (HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
		{
			return CSquadMonster :: GetScheduleOfType( SCHED_MELEE_ATTACK1 ); ;
		}
		break;
	case SCHED_RANGE_ATTACK1:
		return slSlaveAttack1;
	case SCHED_RANGE_ATTACK2:
		return slSlaveAttack1;
	}
	return CSquadMonster :: GetScheduleOfType( Type );
}


//=========================================================
// ArmBeam - small beam from arm to nearby geometry
//=========================================================

// the beam has the colour of its own visual or the shared one
CBeam *CISlave :: CreateBeam( const visual_default_t &standard, const visual_default_t &colour )
{
	const visual_t *visual = GetVisual( standard );
	CBeam *beam = CreateBeamFromVisual( visual );
	if( beam && !visual->Has( VISUAL_COLOR ))
	{
		const visual_t *shared = GetVisual( colour );
		beam->SetColor( shared->color[0], shared->color[1], shared->color[2] );
	}
	return beam;
}

void CISlave :: ArmBeam( int side )
{
	TraceResult tr;
	float flDist = 1.0;
	
	if (m_iBeams >= ISLAVE_MAX_BEAMS)
		return;

	UTIL_MakeAimVectors( GetAbsAngles() );
	Vector vecSrc = GetAbsOrigin() + gpGlobals->v_up * 36 + gpGlobals->v_right * side * 16 + gpGlobals->v_forward * 32;

	for (int i = 0; i < 3; i++)
	{
		Vector vecAim = gpGlobals->v_right * side * RANDOM_FLOAT( 0, 1 ) + gpGlobals->v_up * RANDOM_FLOAT( -1, 1 );
		TraceResult tr1;
		UTIL_TraceLine ( vecSrc, vecSrc + vecAim * 512, dont_ignore_monsters, ENT( pev ), &tr1);
		if (flDist > tr1.flFraction)
		{
			tr = tr1;
			flDist = tr.flFraction;
		}
	}

	// Couldn't find anything close enough
	if ( flDist == 1.0 )
		return;

	DecalGunshot(&tr, BULLET_PLAYER_CROWBAR, vecSrc, tr.vecEndPos);

	m_pBeam[m_iBeams] = CreateBeam( VISUAL_POWERUP_BEAM, VISUAL_ARM_COLOR );
	if (!m_pBeam[m_iBeams])
		return;

	m_pBeam[m_iBeams]->PointEntInit( tr.vecEndPos, entindex( ) );
	m_pBeam[m_iBeams]->SetEndAttachment( side < 0 ? 2 : 1 );
	m_pBeam[m_iBeams]->pev->spawnflags |= SF_BEAM_TEMPORARY;	// not into savegames and the next map
	m_iBeams++;
}


//=========================================================
// BeamGlow - brighten all beams
//=========================================================
void CISlave :: BeamGlow( )
{
	int b = m_iBeams * 32;
	if (b > 255)
		b = 255;

	for (int i = 0; i < m_iBeams; i++)
	{
		if (m_pBeam[i]->GetBrightness() != 255) 
		{
			m_pBeam[i]->SetBrightness( b );
		}
	}
}


//=========================================================
// WackBeam - regenerate dead colleagues
//=========================================================
void CISlave :: WackBeam( int side, CBaseEntity *pEntity )
{
	Vector vecDest;
	float flDist = 1.0;
	
	if (m_iBeams >= ISLAVE_MAX_BEAMS)
		return;

	if (pEntity == NULL)
		return;

	m_pBeam[m_iBeams] = CreateBeam( VISUAL_REVIVAL_BEAM, VISUAL_ZAP_COLOR );
	if (!m_pBeam[m_iBeams])
		return;

	m_pBeam[m_iBeams]->PointEntInit( pEntity->Center(), entindex( ) );
	m_pBeam[m_iBeams]->SetEndAttachment( side < 0 ? 2 : 1 );
	m_pBeam[m_iBeams]->pev->spawnflags |= SF_BEAM_TEMPORARY;
	m_iBeams++;
}

//=========================================================
// ZapBeam - heavy damage directly forward
//=========================================================
void CISlave :: ZapBeam( int side )
{
	Vector vecSrc, vecAim;
	TraceResult tr;
	CBaseEntity *pEntity;

	if (m_iBeams >= ISLAVE_MAX_BEAMS)
		return;

	vecSrc = GetAbsOrigin() + gpGlobals->v_up * 36;
	vecAim = ShootAtEnemy( vecSrc );
	float deflection = 0.01;
	vecAim = vecAim + side * gpGlobals->v_right * RANDOM_FLOAT( 0, deflection ) + gpGlobals->v_up * RANDOM_FLOAT( -deflection, deflection );
	UTIL_TraceLine ( vecSrc, vecSrc + vecAim * 1024, dont_ignore_monsters, ENT( pev ), &tr);

	m_pBeam[m_iBeams] = CreateBeam( VISUAL_ZAP_BEAM, VISUAL_ZAP_COLOR );
	if (!m_pBeam[m_iBeams])
		return;

	m_pBeam[m_iBeams]->PointEntInit( tr.vecEndPos, entindex( ) );
	m_pBeam[m_iBeams]->SetEndAttachment( side < 0 ? 2 : 1 );
	m_pBeam[m_iBeams]->pev->spawnflags |= SF_BEAM_TEMPORARY;
	m_iBeams++;

	pEntity = CBaseEntity::Instance(tr.pHit);
	if (pEntity != NULL && pEntity->pev->takedamage)
	{
		pEntity->TraceAttack( pev, GetSkillValue( "islave_dmg_zap" ), vecAim.Normalize(), &tr, DMG_SHOCK );

		if( FBitSet( pEntity->pev->flags, FL_CLIENT | FL_MONSTER ) && pEntity->IsAlive( ))
		{
			// it heals itself first, the rest is kept for others
			const float healed = Q_max( 0.0f, Q_min( GetSkillValue( "islave_dmg_zap" ), pev->max_health - pev->health ));
			if( healed > 0.0f )
				TakeHealth( healed, DMG_GENERIC );
			m_flEnergy = Q_min( m_flEnergy + GetSkillValue( "islave_dmg_zap" ) - healed, MaxEnergy( ));
		}
	}
	UTIL_EmitAmbientSound( ENT(pev), tr.vecEndPos, "weapons/electro4.wav", 0.5, ATTN_NORM, 0, RANDOM_LONG( 140, 160 ) );
}


//=========================================================
// ClearBeams - remove all beams
//=========================================================
void CISlave :: ClearBeams( )
{
	for (int i = 0; i < ISLAVE_MAX_BEAMS; i++)
	{
		if (m_pBeam[i])
		{
			UTIL_Remove( m_pBeam[i] );
			m_pBeam[i] = NULL;
		}
	}
	m_iBeams = 0;
	pev->skin = 0;

	StopSoundScript( "Vortigaunt.ZapPowerup" );
}

