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

// Archer: a fish from Xen that bites in the water and throws lightning. Ported from halflife-featureful.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "animation.h"
#include "weapons.h"
#include "beam.h"
#include "soundent.h"
#include "entity_sounds.h"
#include "visuals.h"
#include "skill_values.h"
#include "entity_templates.h"

// silent unless sound/soundscripts.json gives them files
static const sound_script_default_t SOUND_HOOK_ARCHER_IDLE = { "Archer.Idle", CHAN_VOICE, {} };

#define ARCHER_AE_BITE			1
#define ARCHER_AE_ZAP			2
#define ARCHER_AE_ZAP_ALT		3

#define ARCHER_ACCELERATE		20.0f
#define ARCHER_SWIM_SPEED		100.0f
#define ARCHER_SWIM_ACCEL		100.0f
#define ARCHER_SWIM_DECEL		50.0f
#define ARCHER_TURN_RATE		100.0f
#define ARCHER_FRAMETIME		0.1f
#define ARCHER_ATTACK_DISTANCE		260.0f
#define ARCHER_BEAM_DISTANCE		360.0f

static const sound_script_default_t SOUND_BITE = { "Archer.Bite", CHAN_VOICE,
	{ "bullchicken/bc_bite1.wav" } };
static const sound_script_default_t SOUND_ALERT = { "Archer.Alert", CHAN_VOICE,
	{ "ichy/ichy_alert1.wav" }, { 105, 110 } };
static const sound_script_default_t SOUND_PAIN = { "Archer.Pain", CHAN_VOICE,
	{ "ichy/ichy_pain1.wav" }, { 105, 110 } };
static const sound_script_default_t SOUND_DIE = { "Archer.Die", CHAN_VOICE,
	{ "ichy/ichy_die1.wav", "ichy/ichy_die3.wav" }, { 105, 110 } };
static const sound_script_default_t SOUND_POWERUP = { "Archer.ZapPowerup", CHAN_WEAPON,
	{ "debris/zap1.wav" }, { 110, 120 }, 0.8f, ATTN_STATIC };
static const sound_script_default_t SOUND_ELECTRO = { "Archer.Electro", CHAN_STATIC,
	{ "weapons/electro4.wav" }, { 140, 160 }, 0.5f };

static const visual_default_t VISUAL_ZAP_BEAM = visual_default_t( "Archer.ZapBeam" ).Model( "sprites/lgtning.spr" )
	.Color( 32, 96, 255 ).Alpha( 255 ).Beam( 50, 20 ).Life( 0.4f );
static const visual_default_t VISUAL_POWERUP_LIGHT = visual_default_t( "Archer.PowerupLight" )
	.Radius( 150.0f ).Color( 32, 96, 255 ).Life( 0.5f ).Decay( 80.0f );
static const visual_default_t VISUAL_ZAP_LIGHT = visual_default_t( "Archer.ZapLight" )
	.Radius( 200.0f ).Color( 32, 96, 255 ).Life( 1.0f ).Decay( 80.0f );

class CArcher : public CBaseMonster
{
	DECLARE_CLASS( CArcher, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void Activate( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_ALIEN_MONSTER; }

	void EXPORT SwimThink( void );
	void EXPORT DeadThink( void );

	int SequenceForActivity( Activity activity ) override;
	void SetActivity( Activity NewActivity ) override;
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;

	void AlertSound( void ) override
	{
		EmitSoundScript( "Archer.Alert" );
		m_flAttackSoundTime = gpGlobals->time + RANDOM_FLOAT( 1.5f, 3.0f );
	}
	void IdleSound( void ) override { EmitSoundScript( "Archer.Idle" ); }
	void PainSound( void ) override { EmitSoundScript( "Archer.Pain" ); }
	void DeathSound( void ) override { EmitSoundScript( "Archer.Die" ); }

	DECLARE_DATADESC();

private:
	void RecalculateWaterlevel( void );
	void SwitchState( void );
	float ForwardCheckDistance( void ) { return pev->size.x * 3.5f; }
	float ObstacleDistance( CBaseEntity *pTarget );
	float TraceFraction( const Vector &vecOffset );
	void MakeVectors( void );
	void UpdateMotion( float turnSpeed, float obstacleFactor );
	void Zap( void );
	Vector BeamStart( void );

	float	m_flTurning;
	float	m_flAccelerate;
	float	m_flTop, m_flBottom, m_flHeight;
	float	m_flWaterTime, m_flSideTime, m_flZTime, m_flStateTime;
	float	m_flAttackSoundTime, m_flLastAttackTime;
	bool	m_fAttacking;
};

LINK_ENTITY_TO_CLASS( monster_archer, CArcher );
LINK_ENTITY_TO_CLASS( monster_archerfish, CArcher );

BEGIN_DATADESC( CArcher )
	DEFINE_FIELD( m_flTurning, FIELD_FLOAT ),
	DEFINE_FIELD( m_flAccelerate, FIELD_FLOAT ),
	DEFINE_FIELD( m_flTop, FIELD_FLOAT ),
	DEFINE_FIELD( m_flBottom, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHeight, FIELD_FLOAT ),
	DEFINE_FIELD( m_flWaterTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSideTime, FIELD_TIME ),
	DEFINE_FIELD( m_flZTime, FIELD_TIME ),
	DEFINE_FIELD( m_flStateTime, FIELD_TIME ),
	DEFINE_FIELD( m_flAttackSoundTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastAttackTime, FIELD_TIME ),
	DEFINE_FIELD( m_fAttacking, FIELD_BOOLEAN ),
	DEFINE_FUNCTION( SwimThink ),
	DEFINE_FUNCTION( DeadThink ),
END_DATADESC()

void CArcher::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/archer.mdl" );
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 12 ));

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_FLY;
	SetBits( pev->flags, FL_SWIM );
	if( !pev->health )
		pev->health = GetSkillValue( "archer_health" );
	m_bloodColor = BLOOD_COLOR_YELLOW;
	m_flFieldOfView = VIEW_FIELD_FULL;
	m_flDistLook = 750.0f;

	MonsterInit();
	SetThink( &CArcher::SwimThink );
	SetUse( NULL );
	pev->view_ofs = g_vecZero;

	m_flTurning = 0;
	SetActivity( ACT_WALK );
	SetState( MONSTERSTATE_IDLE );
	m_flStateTime = gpGlobals->time + 0.5f;
}

void CArcher::Precache( void )
{
	PrecacheSoundScript( SOUND_HOOK_ARCHER_IDLE );
	PRECACHE_MODEL( pev->model ? (char *)STRING( pev->model ) : "models/archer.mdl" );
	PrecacheVisual( VISUAL_ZAP_BEAM );
	PrecacheSoundScript( SOUND_BITE );
	PrecacheSoundScript( SOUND_ALERT );
	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_POWERUP );
	PrecacheSoundScript( SOUND_ELECTRO );
	PrecacheVisual( VISUAL_POWERUP_LIGHT );
	PrecacheVisual( VISUAL_ZAP_LIGHT );
}

void CArcher::Activate( void )
{
	RecalculateWaterlevel();
	CBaseMonster::Activate();
}

// the range of heights it swims in
void CArcher::RecalculateWaterlevel( void )
{
	const Vector vecOrigin = GetAbsOrigin();
	const Vector vecDown = vecOrigin - Vector( 0, 0, 400 );

	TraceResult tr;
	UTIL_TraceLine( vecOrigin, vecDown, missile, edict(), &tr );
	m_flBottom = tr.flFraction != 1.0f ? tr.vecEndPos.z + 1.0f : vecDown.z;
	m_flTop = UTIL_WaterLevel( vecOrigin, vecOrigin.z, vecOrigin.z + 400.0f ) - 1.0f;

	if( m_flTop <= m_flBottom )
		m_flTop = m_flBottom + 1.0f;

	const float fraction = bound( 0.1f, pev->size.z * 2.0f / ( m_flTop - m_flBottom ), 0.2f );
	const float bottom = m_flBottom * ( 1.0f - fraction ) + m_flTop * fraction;
	m_flTop = m_flBottom * fraction + m_flTop * ( 1.0f - fraction );
	m_flBottom = bottom;
	m_flHeight = RANDOM_FLOAT( m_flBottom, m_flTop );
	m_flWaterTime = gpGlobals->time + RANDOM_FLOAT( 5.0f, 7.0f );
}

void CArcher::SwitchState( void )
{
	m_flStateTime = gpGlobals->time + RANDOM_FLOAT( 2.0f, 4.0f );

	if( m_MonsterState == MONSTERSTATE_COMBAT )
	{
		m_hEnemy = NULL;
		SetState( MONSTERSTATE_IDLE );
		m_flSideTime = 0;
		return;
	}

	CBaseEntity *pEnemy = BestVisibleEnemy();
	if( pEnemy && pEnemy->IsAlive( ))
	{
		m_hEnemy = pEnemy;
		m_vecEnemyLKP = pEnemy->GetAbsOrigin();
		SetState( MONSTERSTATE_COMBAT );
		m_flStateTime = gpGlobals->time + RANDOM_FLOAT( 18.0f, 25.0f );
		AlertSound();
	}
}

int CArcher::SequenceForActivity( Activity activity )
{
	if( activity == ACT_RANGE_ATTACK1 )
		return LookupSequence( "shoot" );
	return CBaseMonster::SequenceForActivity( activity );
}

void CArcher::SetActivity( Activity NewActivity )
{
	CBaseMonster::SetActivity( NewActivity );

	if( NewActivity == ACT_RANGE_ATTACK1 )
	{
		m_fAttacking = true;
		EmitSoundScript( "Archer.ZapPowerup" );
		SendVisualLight( BeamStart(), GetVisual( VISUAL_POWERUP_LIGHT ));
	}
	else if( NewActivity == ACT_MELEE_ATTACK1 )
	{
		m_fAttacking = true;
	}
}

Vector CArcher::BeamStart( void )
{
	UTIL_MakeVectors( GetAbsAngles( ));
	return GetAbsOrigin() + gpGlobals->v_forward * 16.0f + Vector( 0, 0, 16 );
}

void CArcher::Zap( void )
{
	const Vector vecStart = BeamStart();
	const Vector vecAim = ShootAtEnemy( vecStart );

	TraceResult tr;
	UTIL_TraceLine( vecStart, vecStart + vecAim * ARCHER_BEAM_DISTANCE, dont_ignore_monsters, edict(), &tr );

	const visual_t *visual = GetVisual( VISUAL_ZAP_BEAM );
	CBeam *pBeam = CreateBeamFromVisual( visual );
	if( pBeam )
	{
		pBeam->PointEntInit( tr.vecEndPos, entindex( ));
		pBeam->LiveForTime( Visual_Pick( visual->life ));
		pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
	}

	CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
	if( pEntity && pEntity->pev->takedamage )
	{
		ClearMultiDamage();
		pEntity->TraceAttack( pev, GetSkillValue( "archer_dmg_zap" ), vecAim, &tr, DMG_SHOCK );
		ApplyMultiDamage( pev, pev );
	}
	EmitSoundScript( "Archer.Electro" );
	SendVisualLight( vecStart, GetVisual( VISUAL_ZAP_LIGHT ));
}

void CArcher::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case ARCHER_AE_BITE:
	{
		m_flLastAttackTime = gpGlobals->time;
		EmitSoundScript( "Archer.Bite" );

		CBaseEntity *pEnemy = m_hEnemy;
		if( !pEnemy )
			break;

		Vector vecDir = pEnemy->GetAbsOrigin() - GetAbsOrigin();
		if( ( pEnemy->BodyTarget( GetAbsOrigin()) - GetAbsOrigin()).Length() > pev->size.x * 3.0f )
			break;

		UTIL_MakeVectors( GetAbsAngles( ));
		Vector vecFace = gpGlobals->v_forward;
		vecDir.z = vecFace.z = 0;

		if( DotProduct( vecDir.Normalize(), vecFace.Normalize()) > 0.7f )
		{
			if( FBitSet( pEnemy->pev->flags, FL_CLIENT ))
				pEnemy->pev->punchangle = Vector( 5, 0, -12 );
			pEnemy->TakeDamage( pev, pev, GetSkillValue( "archer_dmg_bite" ), DMG_SLASH );
		}
		break;
	}
	case ARCHER_AE_ZAP:
	case ARCHER_AE_ZAP_ALT:
		m_flLastAttackTime = gpGlobals->time;
		Zap();
		m_flNextAttack = gpGlobals->time + RANDOM_FLOAT( 2.5f, 7.0f );
		break;
	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

// the lightning of its own kind does not hurt it
void CArcher::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	CBaseEntity *pAttacker = FBitSet( bitsDamageType, DMG_SHOCK ) ? CBaseEntity::Instance( pevAttacker ) : NULL;

	if( pAttacker && ( IRelationship( pAttacker ) == R_AL || FClassnameIs( pevAttacker, STRING( pev->classname ))))
		return;

	CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CArcher::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	// pushed back a little
	SetAbsVelocity( pevInflictor ? ( GetAbsOrigin() - pevInflictor->origin ).Normalize() * 25.0f : g_vecZero );

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CArcher::Killed( entvars_t *pevAttacker, int iGib )
{
	CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
	if( pOwner )
	{
		Remember( bits_MEMORY_KILLED );
		pOwner->DeathNotice( pev );
	}

	if( ShouldGibMonster( iGib ))
	{
		CallGibMonster();
		return;
	}

	if( pev->waterlevel )
	{
		// sinks slowly and turns
		SetAbsAngles( Vector( 0, GetAbsAngles().y, 0 ));
		SetLocalAvelocity( RANDOM_LONG( 0, 99 ) < 70 ? Vector( 0, RANDOM_LONG( -720, 720 ), 0 ) : g_vecZero );
		pev->gravity = 0.02f;
		ClearBits( pev->flags, FL_ONGROUND );
	}

	SetActivity( ACT_DIESIMPLE );
	pev->movetype = MOVETYPE_TOSS;
	pev->takedamage = DAMAGE_NO;
	pev->deadflag = DEAD_DEAD;
	SetThink( &CArcher::DeadThink );
	SetNextThink( 0.1f );
	DeathSound();
	FCheckAITrigger();
}

void CArcher::DeadThink( void )
{
	if( m_fSequenceFinished && ( pev->waterlevel || FBitSet( pev->flags, FL_ONGROUND )))
	{
		pev->solid = SOLID_NOT;
		SetThink( NULL );
		StopAnimation();
		return;
	}

	StudioFrameAdvance();
	SetNextThink( 0.1f );
}

// swimming moves against the pitch of the model
void CArcher::MakeVectors( void )
{
	Vector angles = GetAbsAngles();
	angles.x = -angles.x;
	UTIL_MakeVectors( angles );
}

float CArcher::TraceFraction( const Vector &vecOffset )
{
	TraceResult tr;
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecOffset, missile, edict(), &tr );
	return tr.flFraction;
}

float CArcher::ObstacleDistance( CBaseEntity *pTarget )
{
	TraceResult tr;

	MakeVectors();
	const Vector vecAhead = gpGlobals->v_forward * ForwardCheckDistance();
	UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + vecAhead, missile, edict(), &tr );

	if( tr.fStartSolid )
		pev->speed = -ARCHER_SWIM_SPEED * 0.5f;

	if( tr.flFraction != 1.0f )
	{
		if( !pTarget || tr.pHit != pTarget->edict() || fabs( m_flHeight - GetAbsOrigin().z ) > 10.0f )
			return tr.flFraction;
	}

	if( m_flSideTime < gpGlobals->time )
	{
		const Vector vecSide = gpGlobals->v_right * pev->size.x;

		float fraction = TraceFraction( vecAhead + vecSide );
		if( fraction == 1.0f )
			fraction = TraceFraction( vecAhead - vecSide );
		if( fraction != 1.0f )
			return fraction;

		m_flSideTime = gpGlobals->time + 0.5f;
	}
	return 1.0f;
}

void CArcher::UpdateMotion( float turnSpeed, float obstacleFactor )
{
	float flapSpeed = fabs( pev->speed - m_flAccelerate ) / ARCHER_ACCELERATE + 1.0f;
	m_flAccelerate = m_flAccelerate * 0.8f + pev->speed * 0.2f;
	pev->framerate = bound( 0.5f, flapSpeed, 1.9f );

	Vector avelocity = GetLocalAvelocity();
	avelocity.y = obstacleFactor == 0.0f ? turnSpeed : turnSpeed * obstacleFactor;

	if( !m_fAttacking )
	{
		if( avelocity.y > 150 )
			m_IdealActivity = ACT_TURN_LEFT;
		else if( avelocity.y < -150 )
			m_IdealActivity = ACT_TURN_RIGHT;
		else if( pev->speed > ARCHER_SWIM_SPEED )
			m_IdealActivity = ACT_RUN;
		else
			m_IdealActivity = ACT_WALK;

		if( m_MonsterState == MONSTERSTATE_COMBAT )
		{
			if( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ))
				m_IdealActivity = ACT_RANGE_ATTACK1;
			else if( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ))
				m_IdealActivity = ACT_MELEE_ATTACK1;
		}
	}

	// nose up or down towards the wanted height, lean into turns
	const float delta = m_flHeight - GetAbsOrigin().z;
	const float targetPitch = delta < -10.0f ? -30.0f : ( delta > 10.0f ? 30.0f : 0.0f );

	Vector angles = GetAbsAngles();
	angles.x = UTIL_Approach( targetPitch, angles.x, 60.0f * ARCHER_FRAMETIME );
	SetAbsAngles( angles );

	avelocity.z = -( angles.z + avelocity.y * 0.25f );
	SetLocalAvelocity( avelocity );

	if( m_Activity != m_IdealActivity )
		SetActivity( m_IdealActivity );

	const float interval = StudioFrameAdvance();
	DispatchAnimEvents( interval );

	if( m_fSequenceFinished )
	{
		m_fAttacking = false;

		if( m_Activity == ACT_RANGE_ATTACK1 || m_Activity == ACT_MELEE_ATTACK1 )
		{
			m_IdealActivity = ACT_WALK;
			SetActivity( m_IdealActivity );
		}
	}
}

void CArcher::SwimThink( void )
{
	// nothing to do while nobody can see it
	if( FNullEnt( FIND_CLIENT_IN_PVS( edict( ))) && m_hEnemy == NULL )
	{
		SetNextThink( RANDOM_FLOAT( 1.0f, 1.5f ));
		SetAbsVelocity( g_vecZero );
		return;
	}
	SetNextThink( ARCHER_FRAMETIME );

	float targetSpeed = ARCHER_SWIM_SPEED;
	float turnSpeed = 0.0f;
	CBaseEntity *pTarget = NULL;
	bool wander = false;

	if( m_flWaterTime < gpGlobals->time )
		RecalculateWaterlevel();

	if( m_flStateTime < gpGlobals->time )
		SwitchState();

	ClearConditions( bits_COND_CAN_MELEE_ATTACK1 | bits_COND_CAN_RANGE_ATTACK1 );
	Look( (int)m_flDistLook );

	if( m_MonsterState == MONSTERSTATE_COMBAT )
	{
		pTarget = m_hEnemy;
		if( !pTarget || !pTarget->IsAlive( ))
		{
			SwitchState();
		}
		else if( m_flLastAttackTime == 0.0f || m_flLastAttackTime + 1.0f < gpGlobals->time )
		{
			m_vecEnemyLKP = pTarget->GetAbsOrigin();

			// follows the eyes of the enemy inside the water
			m_flHeight = bound( m_flBottom, pTarget->EyePosition().z - 5.0f, m_flTop );

			const Vector vecToTarget = pTarget->Center() - Center();
			bool missed = false;

			if( HasConditions( bits_COND_SEE_ENEMY ))
			{
				UTIL_MakeVectors( GetAbsAngles( ));
				const float dot = DotProduct( vecToTarget.Normalize(), gpGlobals->v_forward );

				if( vecToTarget.Length() < pev->size.x * 3.0f + 0.1f * pev->speed && pTarget->pev->waterlevel != 0 && dot >= 0.7f )
					SetConditions( bits_COND_CAN_MELEE_ATTACK1 );
				else if( vecToTarget.Length() >= 60.0f && vecToTarget.Length2D() <= ARCHER_ATTACK_DISTANCE && dot >= 0.5f && m_flNextAttack < gpGlobals->time )
					SetConditions( bits_COND_CAN_RANGE_ATTACK1 );

				missed = dot < -0.1f && vecToTarget.Length2D() < pev->size.x * 3.0f;
			}

			if( missed )
			{
				targetSpeed *= 2.0f;
				wander = true;
			}
			else
			{
				const float yawDiff = UTIL_AngleDiff( UTIL_VecToYaw( vecToTarget ), UTIL_AngleMod( GetAbsAngles().y ));
				const Vector velocity = GetAbsVelocity();
				const float heading = atan2( velocity.y, velocity.x ) * 180.0f / M_PI;
				const float wanted = atan2( vecToTarget.y, vecToTarget.x ) * 180.0f / M_PI;
				turnSpeed = bound( -120.0f, 2.0f * UTIL_AngleDiff( wanted, heading ), 120.0f );

				if( yawDiff > -45.0f && yawDiff < 45.0f )
				{
					if( gpGlobals->time > m_flAttackSoundTime )
						AlertSound();
					targetSpeed *= 3.0f;
				}
			}
		}
		else
		{
			targetSpeed *= 2.5f;
			wander = true;
		}
	}
	else
	{
		wander = true;
	}

	if( wander )
	{
		if( m_flZTime < gpGlobals->time )
		{
			m_flHeight = 0.5f * ( m_flHeight + RANDOM_FLOAT( m_flBottom, m_flTop ));
			m_flZTime = gpGlobals->time + RANDOM_FLOAT( 1.0f, 4.0f );
		}
		if( RANDOM_LONG( 0, 100 ) < 10 )
			turnSpeed = RANDOM_LONG( -30, 30 );
		if( ( GetAbsOrigin() - pev->oldorigin ).Length() < 1.0f )
			m_flSideTime = 0;
	}

	float obstacleFactor = 0.0f;
	float fraction = ObstacleDistance( pTarget );
	pev->oldorigin = GetAbsOrigin();

	if( fraction == 1.0f )
	{
		m_flTurning = 0;
		pev->speed = UTIL_Approach( targetSpeed, pev->speed, ARCHER_SWIM_ACCEL * ARCHER_FRAMETIME );
	}
	else
	{
		fraction = Q_max( fraction, 0.1f );
		obstacleFactor = 1.0f / fraction;

		if( m_flTurning == 0 )
		{
			// turn to the side with more room
			const Vector vecAhead = gpGlobals->v_forward * ForwardCheckDistance();
			const Vector vecSide = gpGlobals->v_right * pev->size.x * 0.5f;
			const float delta = TraceFraction( vecAhead + vecSide ) - TraceFraction( vecAhead - vecSide );

			m_flTurning = ( delta > 0.1f || ( delta > -0.1f && RANDOM_LONG( 0, 100 ) < 50 )) ? -ARCHER_TURN_RATE : ARCHER_TURN_RATE;
		}
		pev->speed = UTIL_Approach( -ARCHER_SWIM_SPEED * 0.5f, pev->speed, ARCHER_SWIM_DECEL * ARCHER_FRAMETIME * obstacleFactor );
	}

	MakeVectors();
	SetAbsVelocity( gpGlobals->v_forward * pev->speed );
	UpdateMotion( m_flTurning + turnSpeed, obstacleFactor );
	FCheckAITrigger();
}
