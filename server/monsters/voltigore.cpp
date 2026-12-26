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
// Voltigore of Opposing Force and its young
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "squadmonster.h"
#include "beam.h"
#include "charged_bolt.h"
#include "entity_sounds.h"
#include "skill_values.h"
#include "soundent.h"
#include "visuals.h"
#include "weapons.h"

enum
{
	VOLTIGORE_AE_THROW = 1,
	VOLTIGORE_AE_PUNCH_BOTH = 12,
	VOLTIGORE_AE_PUNCH_SINGLE = 13,
	VOLTIGORE_AE_STEP = 14,		// only of the young
	VOLTIGORE_AE_GIB = 2002,
};

constexpr int BOLT_ATTACHMENT = 3;	// the other ones are the claws

class CVoltigore : public CSquadMonster
{
	DECLARE_CLASS( CVoltigore, CSquadMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_RACEX_SHOCK; }
	bool IsDisplaceable( void ) const override { return true; }
	void SetYawSpeed( void ) override { pev->yaw_speed = ( m_Activity == ACT_TURN_LEFT || m_Activity == ACT_TURN_RIGHT ) ? 80 : 70; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;

	void IdleSound( void ) override;
	void AlertSound( void ) override;
	void PainSound( void ) override;
	void DeathSound( void ) override;

	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override { return FALSE; }
	BOOL CheckMeleeAttack1( float flDot, float flDist ) override;
	BOOL CheckMeleeAttack2( float flDot, float flDist ) override { return FALSE; }
	void RunAI( void ) override;
	void StartTask( Task_t *pTask ) override;
	Schedule_t *GetSchedule( void ) override;
	Schedule_t *GetScheduleOfType( int Type ) override;

	const char *OwnGibs( int &count ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void GibMonster( void ) override;
	void UpdateOnRemove( void ) override;
	void DyingThink( void );

	DECLARE_DATADESC();
	CUSTOM_SCHEDULES;

protected:
	// what differs for the young
	struct traits_t
	{
		const char	*model;
		const char	*health;
		const char	*damage;
		Vector		mins, maxs;
		float		eyes;		// height
		float		reach;
		float		punch;		// how strong the view and the body of the victim move
	};
	virtual const traits_t &Traits( void );
	virtual const char *SoundName( int sound );
	virtual void PrecacheSounds( void );
	virtual bool ExplodesOnDeath( void ) { return true; }

	enum { SOUND_OF_IDLE, SOUND_OF_ALERT, SOUND_OF_PAIN, SOUND_OF_DEATH, SOUND_OF_HIT, SOUND_OF_MISS };

private:
	void Punch( bool both );
	void ChargeBolt( void );
	void ThrowBolt( void );
	void DropBolt( void );
	Vector BoltPosition( void );
	void DeathLightning( float side );

	float	m_flNextBoltTime;
	float	m_flNextPainTime;
	EHANDLE	m_hBeams[3];	// from the claws to the bolt
	EHANDLE	m_hBolt;	// not thrown yet
	bool	m_fGibbed;
};

LINK_ENTITY_TO_CLASS( monster_alien_voltigore, CVoltigore );

BEGIN_DATADESC( CVoltigore )
	DEFINE_FIELD( m_flNextBoltTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextPainTime, FIELD_TIME ),
	DEFINE_ARRAY( m_hBeams, FIELD_EHANDLE, 3 ),
	DEFINE_FIELD( m_hBolt, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fGibbed, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( DyingThink ),
END_DATADESC()

static const sound_script_default_t SOUND_IDLE = { "Voltigore.Idle", CHAN_VOICE,
	{ "voltigore/voltigore_idle1.wav", "voltigore/voltigore_idle2.wav", "voltigore/voltigore_idle3.wav" } };
static const sound_script_default_t SOUND_ALERT = { "Voltigore.Alert", CHAN_VOICE,
	{ "voltigore/voltigore_alert1.wav", "voltigore/voltigore_alert2.wav", "voltigore/voltigore_alert3.wav" } };
static const sound_script_default_t SOUND_PAIN = { "Voltigore.Pain", CHAN_VOICE,
	{ "voltigore/voltigore_pain1.wav", "voltigore/voltigore_pain2.wav", "voltigore/voltigore_pain3.wav", "voltigore/voltigore_pain4.wav" } };
static const sound_script_default_t SOUND_DIE = { "Voltigore.Die", CHAN_VOICE,
	{ "voltigore/voltigore_die1.wav", "voltigore/voltigore_die2.wav", "voltigore/voltigore_die3.wav" } };
static const sound_script_default_t SOUND_CHARGE = { "Voltigore.BeamAttack", CHAN_STATIC, { "debris/beamstart2.wav" }, { 140, 160 }, 0.5f };
static const sound_script_default_t SOUND_BABY_STEP = { "BabyVoltigore.Footstep", CHAN_BODY,
	{ "voltigore/voltigore_footstep1.wav", "voltigore/voltigore_footstep2.wav", "voltigore/voltigore_footstep3.wav" }, 130 };
static const sound_script_default_t SOUND_BABY_ATTACK = { "BabyVoltigore.Attack", CHAN_VOICE,
	{ "voltigore/voltigore_attack_melee1.wav", "voltigore/voltigore_attack_melee2.wav" }, 130 };

static const visual_default_t VISUAL_CHARGE_BEAM = visual_default_t( "Voltigore.ChargeBeam" ).Model( "sprites/lgtning.spr" )
	.Color( 180, 16, 255 ).Alpha( 255 ).Beam( 50, 20, 0 );
static const visual_default_t VISUAL_DEATH_BEAM = visual_default_t( "Voltigore.DeathBeam" ).Model( "sprites/lgtning.spr" )
	.Color( 180, 16, 255 ).Alpha( 255 ).Beam( 30, 128, 0 );

static Task_t tlVoltigoreRangeAttack1[] =
{
	{ TASK_STOP_MOVING,	0.0f },
	{ TASK_FACE_ENEMY,	0.0f },
	{ TASK_RANGE_ATTACK1,	0.0f },
	{ TASK_SET_ACTIVITY,	(float)ACT_IDLE },
};

static Schedule_t slVoltigoreRangeAttack1[] =
{
	{
		tlVoltigoreRangeAttack1,
		ARRAYSIZE( tlVoltigoreRangeAttack1 ),
		bits_COND_NEW_ENEMY | bits_COND_ENEMY_DEAD | bits_COND_HEAVY_DAMAGE,
		0,
		"Voltigore Range Attack1"
	},
};

static Task_t tlVoltigoreVictoryDance[] =
{
	{ TASK_STOP_MOVING,			0.0f },
	{ TASK_WAIT,				0.2f },
	{ TASK_GET_PATH_TO_ENEMY_CORPSE,	50.0f },
	{ TASK_WALK_PATH,			0.0f },
	{ TASK_WAIT_FOR_MOVEMENT,		0.0f },
	{ TASK_FACE_ENEMY,			0.0f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_STAND },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.2f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.2f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.2f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_VICTORY_DANCE },
	{ TASK_GET_HEALTH_FROM_FOOD,		0.2f },
	{ TASK_PLAY_SEQUENCE,			(float)ACT_STAND },
};

static Schedule_t slVoltigoreVictoryDance[] =
{
	{
		tlVoltigoreVictoryDance,
		ARRAYSIZE( tlVoltigoreVictoryDance ),
		bits_COND_NEW_ENEMY | bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE,
		0,
		"VoltigoreVictoryDance"
	},
};

DEFINE_CUSTOM_SCHEDULES( CVoltigore )
{
	slVoltigoreRangeAttack1,
	slVoltigoreVictoryDance,
};

IMPLEMENT_CUSTOM_SCHEDULES( CVoltigore, CSquadMonster );

const CVoltigore::traits_t &CVoltigore::Traits( void )
{
	static const traits_t traits = { "models/voltigore.mdl", "voltigore_health", "voltigore_dmg_punch",
		Vector( -80.0f, -80.0f, 0.0f ), Vector( 80.0f, 80.0f, 90.0f ), 84.0f, 128.0f, 1.5f };
	return traits;
}

const char *CVoltigore::SoundName( int sound )
{
	static const char *const names[] = { "Voltigore.Idle", "Voltigore.Alert", "Voltigore.Pain", "Voltigore.Die", "Voltigore.AttackHit", "Voltigore.AttackMiss" };
	return names[sound];
}

void CVoltigore::PrecacheSounds( void )
{
	for( const sound_script_default_t *sound : { &SOUND_IDLE, &SOUND_ALERT, &SOUND_PAIN, &SOUND_DIE, &SOUND_CHARGE } )
		PrecacheSoundScript( *sound );
	PrecacheSoundScript( SoundName( SOUND_OF_HIT ), SOUND_NPC_ATTACK_HIT );
	PrecacheSoundScript( SoundName( SOUND_OF_MISS ), SOUND_NPC_ATTACK_MISS );

	// played by the model
	for( const char *file : { "footstep1", "footstep2", "footstep3", "run_grunt1", "run_grunt2", "attack_melee1", "attack_melee2",
		"eat", "attack_shock", "communicate3" } )
		PRECACHE_SOUND( (char *)STRING( ALLOC_STRING( va( "voltigore/voltigore_%s.wav", file ))));
}

void CVoltigore::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : Traits().model );
	PrecacheSounds();
	if( ExplodesOnDeath( ))
	{
		PRECACHE_MODEL( "models/vgibs.mdl" );
		PrecacheVisual( VISUAL_CHARGE_BEAM );
		PrecacheVisual( VISUAL_DEATH_BEAM );
		UTIL_PrecacheOther( "charged_bolt" );
	}
}

void CVoltigore::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : Traits().model );
	UTIL_SetSize( pev, Traits().mins, Traits().maxs );

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_STEP;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	pev->effects = 0;
	if( !pev->health )
		pev->health = SkillValue( Traits().health );
	m_flFieldOfView = 0.2f;
	m_MonsterState = MONSTERSTATE_NONE;
	m_afCapability = bits_CAP_SQUAD | bits_CAP_TURN_HEAD;
	m_flNextBoltTime = gpGlobals->time;

	MonsterInit();
	pev->view_ofs = Vector( 0.0f, 0.0f, Traits().eyes );
}

const char *CVoltigore::OwnGibs( int &count )
{
	if( !ExplodesOnDeath( ))
		return NULL;
	count = 10;
	return "models/vgibs.mdl";
}

void CVoltigore::IdleSound( void ) { EmitSoundScript( SoundName( SOUND_OF_IDLE )); }
void CVoltigore::AlertSound( void ) { EmitSoundScript( SoundName( SOUND_OF_ALERT )); }
void CVoltigore::DeathSound( void ) { EmitSoundScript( SoundName( SOUND_OF_DEATH )); }

void CVoltigore::PainSound( void )
{
	if( gpGlobals->time < m_flNextPainTime )
		return;
	EmitSoundScript( SoundName( SOUND_OF_PAIN ));
	m_flNextPainTime = gpGlobals->time + 0.6f;
}

BOOL CVoltigore::CheckRangeAttack1( float flDot, float flDist )
{
	if( IsMoving() && flDist >= 512.0f )
		return FALSE;	// would fall too far behind
	if( flDist <= 128.0f || flDist > 1024.0f || flDot < 0.5f || gpGlobals->time < m_flNextBoltTime )
		return FALSE;

	Vector start, angles;
	GetAttachment( BOLT_ATTACHMENT, start, angles );
	TraceResult tr;
	UTIL_TraceLine( start, m_hEnemy->BodyTarget( start ), dont_ignore_monsters, edict(), &tr );
	const bool free = tr.flFraction == 1.0f || tr.pHit == m_hEnemy->edict();
	m_flNextBoltTime = gpGlobals->time + ( free ? RANDOM_FLOAT( 1.5f, 5.0f ) : 0.2f );
	return free;
}

BOOL CVoltigore::CheckMeleeAttack1( float flDot, float flDist )
{
	return HasConditions( bits_COND_SEE_ENEMY ) && flDist <= Traits().reach && flDot >= 0.6f;
}

Vector CVoltigore::BoltPosition( void )
{
	Vector forward, right, up;
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, right, up );
	return GetAbsOrigin() + forward * 50.0f + up * 32.0f;
}

void CVoltigore::ChargeBolt( void )
{
	const Vector origin = BoltPosition();
	for( int i = 0; i < 3; i++ )
	{
		CBeam *beam = CreateBeamFromVisual( GetVisual( VISUAL_CHARGE_BEAM ));
		m_hBeams[i] = beam;
		if( !beam )
			continue;
		beam->PointEntInit( origin, entindex( ));
		beam->SetEndAttachment( i + 1 );
	}
	m_hBolt = CChargedBolt::Hold( this, origin );
	EmitSoundScript( SOUND_CHARGE.name );
}

void CVoltigore::ThrowBolt( void )
{
	CBaseEntity *bolt = m_hBolt;
	if( !bolt )
		return;

	m_hBolt = NULL;
	DropBolt();	// only the beams are left
	const Vector direction = ShootAtEnemy( bolt->GetAbsOrigin( ));
	bolt->SetAbsAngles( UTIL_VecToAngles( direction ));
	static_cast<CChargedBolt *>( bolt )->Throw( direction * CChargedBolt::SPEED );
	CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), 384, 0.3f );
}

void CVoltigore::DropBolt( void )
{
	for( EHANDLE &beam : m_hBeams )
	{
		UTIL_Remove( beam );
		beam = NULL;
	}
	UTIL_Remove( m_hBolt );
	m_hBolt = NULL;
}

void CVoltigore::RunAI( void )
{
	if( m_hBolt != NULL )
	{
		const Vector origin = BoltPosition();
		UTIL_SetOrigin( m_hBolt, origin );
		for( EHANDLE &handle : m_hBeams )
		{
			if( handle == NULL )
				continue;
			CBeam *beam = static_cast<CBeam *>( (CBaseEntity *)handle );
			beam->SetStartPos( origin );
			beam->RelinkBeam();
		}
	}
	BaseClass::RunAI();
}

void CVoltigore::Punch( bool both )
{
	CBaseEntity *pHurt = CheckTraceHullAttack( Traits().reach, (int)SkillValue( Traits().damage ), DMG_CLUB );
	if( !pHurt )
	{
		EmitSoundScript( SoundName( SOUND_OF_MISS ));
		return;
	}

	if( FBitSet( pHurt->pev->flags, FL_MONSTER | FL_CLIENT ))
	{
		const float strength = Traits().punch;
		pHurt->pev->punchangle.x = both ? 5.0f + 10.0f * strength : 10.0f * strength;
		pHurt->pev->punchangle.z = both ? 0.0f : -10.0f * strength;
		const Vector push = both ? gpGlobals->v_forward * 100.0f : gpGlobals->v_right * -100.0f;
		pHurt->SetAbsVelocity( pHurt->GetAbsVelocity() + ( push + gpGlobals->v_up * 65.0f ) * strength );
	}
	EmitSoundScript( SoundName( SOUND_OF_HIT ));

	Vector claw, angles;
	GetAttachment( 0, claw, angles );
	SpawnBlood( claw, pHurt->BloodColor(), 25 );
}

void CVoltigore::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case VOLTIGORE_AE_THROW:
		ThrowBolt();
		break;
	case VOLTIGORE_AE_PUNCH_SINGLE:
		Punch( false );
		break;
	case VOLTIGORE_AE_PUNCH_BOTH:
		Punch( true );
		break;
	case VOLTIGORE_AE_GIB:
		pev->health = 0;
		GibMonster();
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

void CVoltigore::StartTask( Task_t *pTask )
{
	DropBolt();
	if( pTask->iTask == TASK_RANGE_ATTACK1 )
		ChargeBolt();

	BaseClass::StartTask( pTask );
	if( pTask->iTask == TASK_DIE && ExplodesOnDeath( ))
		SetThink( &CVoltigore::DyingThink );
}

Schedule_t *CVoltigore::GetSchedule( void )
{
	if( m_MonsterState != MONSTERSTATE_COMBAT || HasConditions( bits_COND_ENEMY_DEAD ))
		return BaseClass::GetSchedule();

	if( HasConditions( bits_COND_NEW_ENEMY ))
		return GetScheduleOfType( SCHED_WAKE_ANGRY );
	if( HasConditions( bits_COND_ENEMY_OCCLUDED ))
		return GetScheduleOfType( SCHED_CHASE_ENEMY );
	if( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ))
		return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
	if( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
		return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
	return GetScheduleOfType( SCHED_CHASE_ENEMY );
}

Schedule_t *CVoltigore::GetScheduleOfType( int Type )
{
	switch( Type )
	{
	case SCHED_RANGE_ATTACK1:
		return slVoltigoreRangeAttack1;
	case SCHED_VICTORY_DANCE:
		return slVoltigoreVictoryDance;
	}
	return BaseClass::GetScheduleOfType( Type );
}

void CVoltigore::Killed( entvars_t *pevAttacker, int iGib )
{
	DropBolt();
	BaseClass::Killed( pevAttacker, iGib );
}

void CVoltigore::UpdateOnRemove( void )
{
	DropBolt();
	BaseClass::UpdateOnRemove();
}

void CVoltigore::GibMonster( void )
{
	if( m_fGibbed )
		return;
	m_fGibbed = true;
	if( !ExplodesOnDeath( ))
	{
		BaseClass::GibMonster();
		return;
	}

	// bursts
	pev->renderfx = kRenderFxExplode;
	pev->rendercolor = Vector( 255.0f, 0.0f, 0.0f );
	pev->framerate = 0;
	BaseClass::GibMonster();
	pev->nextthink = gpGlobals->time + 0.15f;
}

// Lightning to the closest of three random places on one side
void CVoltigore::DeathLightning( float side )
{
	Vector forward, right, up;
	UTIL_MakeVectorsPrivate( GetAbsAngles(), forward, right, up );
	const Vector start = GetAbsOrigin() + forward * 32.0f + right * ( side * 16.0f ) + up * 36.0f;

	TraceResult tr;
	tr.flFraction = 1.0f;
	for( int i = 0; i < 3; i++ )
	{
		const Vector direction = right * ( side * RANDOM_FLOAT( 0.0f, 1.0f )) + up * RANDOM_FLOAT( -1.0f, 1.0f );
		TraceResult ray;
		UTIL_TraceLine( start, start + direction * 512.0f, dont_ignore_monsters, edict(), &ray );
		if( ray.flFraction < tr.flFraction )
			tr = ray;
	}
	CBeam *beam = tr.flFraction < 1.0f ? CreateBeamFromVisual( GetVisual( VISUAL_DEATH_BEAM )) : NULL;
	if( !beam )
		return;

	const Vector center = GetAbsOrigin() + Vector( 0.0f, 0.0f, 32.0f );
	CBaseEntity *hit = CBaseEntity::Instance( tr.pHit );
	if( hit && hit->pev->takedamage != DAMAGE_NO )
	{
		beam->PointEntInit( center, hit->entindex( ));
	}
	else
	{
		beam->PointsInit( tr.vecEndPos, center );
		beam->SetNoise( Q_min( (int)( beam->GetNoise() * 1.5f ), 255 ));
	}
	SetBits( beam->pev->spawnflags, SF_BEAM_TEMPORARY );
	beam->SetThink( &CBaseEntity::SUB_Remove );
	beam->pev->nextthink = gpGlobals->time + 0.6f;
}

void CVoltigore::DyingThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1f;
	DispatchAnimEvents( 0.1f );	// can burst it
	if( m_fGibbed )
		return;
	StudioFrameAdvance( 0.0f );
	if( m_fSequenceFinished )
	{
		GibMonster();
		return;
	}

	DeathLightning( -1.0f );
	DeathLightning( 1.0f );

	const float damage = GetSkillValue( "voltigore_dmg_explode" );
	const float takedamage = pev->takedamage;
	pev->takedamage = DAMAGE_NO;	// not itself
	::RadiusDamage( GetAbsOrigin(), pev, pev, damage, bound( 160.0f, damage * 2.0f, 200.0f ), CLASS_NONE, DMG_SHOCK );
	pev->takedamage = takedamage;
}

// The young only has its claws and leaves an ordinary body.
class CBabyVoltigore : public CVoltigore
{
	DECLARE_CLASS( CBabyVoltigore, CVoltigore );
public:
	BOOL CheckRangeAttack1( float flDot, float flDist ) override { return FALSE; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void StartTask( Task_t *pTask ) override;
	Schedule_t *GetScheduleOfType( int Type ) override
	{
		// the model has no such animation
		return BaseClass::GetScheduleOfType( Type == SCHED_RANGE_ATTACK1 ? SCHED_CHASE_ENEMY : Type );
	}

protected:
	const traits_t &Traits( void ) override;
	const char *SoundName( int sound ) override;
	void PrecacheSounds( void ) override;
	bool ExplodesOnDeath( void ) override { return false; }
};

LINK_ENTITY_TO_CLASS( monster_alien_babyvoltigore, CBabyVoltigore );

const CVoltigore::traits_t &CBabyVoltigore::Traits( void )
{
	static const traits_t traits = { "models/baby_voltigore.mdl", "babyvoltigore_health", "babyvoltigore_dmg_punch",
		Vector( -16.0f, -16.0f, 0.0f ), Vector( 16.0f, 16.0f, 32.0f ), 32.0f, 64.0f, 1.0f };
	return traits;
}

const char *CBabyVoltigore::SoundName( int sound )
{
	static const char *const names[] = { "BabyVoltigore.Idle", "BabyVoltigore.Alert", "BabyVoltigore.Pain", "BabyVoltigore.Die",
		"BabyVoltigore.AttackHit", "BabyVoltigore.AttackMiss" };
	return names[sound];
}

void CBabyVoltigore::PrecacheSounds( void )
{
	// the voice of the grown one, but higher
	const sound_script_default_t *const sounds[] = { &SOUND_IDLE, &SOUND_ALERT, &SOUND_PAIN, &SOUND_DIE, &SOUND_NPC_ATTACK_HIT, &SOUND_NPC_ATTACK_MISS };
	for( int i = 0; i < (int)ARRAYSIZE( sounds ); i++ )
	{
		sound_script_default_t sound = *sounds[i];
		sound.pitch = i < SOUND_OF_HIT ? 180.0f : 130.0f;
		PrecacheSoundScript( SoundName( i ), sound );
	}
	PrecacheSoundScript( SOUND_BABY_STEP );
	PrecacheSoundScript( SOUND_BABY_ATTACK );
}

void CBabyVoltigore::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	if( pEvent->event == VOLTIGORE_AE_STEP )
		EmitSoundScript( SOUND_BABY_STEP.name );
	else
		BaseClass::HandleAnimEvent( pEvent );
}

void CBabyVoltigore::StartTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_MELEE_ATTACK1 )
		EmitSoundScript( SOUND_BABY_ATTACK.name );
	BaseClass::StartTask( pTask );
}
