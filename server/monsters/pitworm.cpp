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
// Pit worm of Opposing Force. It stays in its pit and moves up and down between four heights that the map gives.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "beam.h"
#include "entity_sounds.h"
#include "entities/env_sprite.h"
#include "skill_values.h"
#include "soundent.h"
#include "visuals.h"
#include "weapons.h"
#include "entity_templates.h"

enum { PITWORM_AE_SWIPE = 1, PITWORM_AE_EYEBLAST_START = 2, PITWORM_AE_EYEBLAST_END = 4 };
enum { CONTROLLER_EYE_YAW, CONTROLLER_EYE_PITCH, CONTROLLER_BODY_YAW };

constexpr int HITGROUP_EYE = 1;
constexpr float EYE_LIMIT = 45.0f;		// degrees to each side
constexpr float CLAW_REACH = 425.0f;
constexpr float BEAM_REACH = 1280.0f;
constexpr float FAR_AUDIBLE = 0.1f;		// attenuation of its voice

enum { LEVEL_DEAD, LEVEL_LOW, LEVEL_MIDDLE, LEVEL_TOP, LEVEL_COUNT };	// of the heights of the pit worm

class CPitWorm : public CBaseMonster
{
	DECLARE_CLASS( CPitWorm, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_RACEX_SHOCK; }
	int ObjectCaps( void ) override { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void SetObjectCollisionBox( void ) override;
	Vector EyePosition( void ) override;

	void IdleSound( void ) override;
	void AlertSound( void ) override;
	void DeathSound( void ) override;
	void PainSound( void ) override;

	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	void UpdateOnRemove( void ) override;

	void StartupThink( void );
	void HuntThink( void );
	void DyingThink( void );
	void CommandUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void HitTouch( CBaseEntity *pOther );

	void LockTopLevel( void );	// from now on it stays below the highest level

	DECLARE_DATADESC();

private:
	void PlayFromStart( const char *sequence );
	void Blink( void );
	void NextActivity( void );
	bool Attack( void );
	const char *ChooseAttack( float distance, float side );
	void TrackEnemy( void );
	void Move( void );
	void ShootBeam( void );
	void StrafeBeam( void );
	void TraceBeam( TraceResult &tr );
	void BeamHit( TraceResult &tr );
	void StopBeam( void );
	void StopAttacking( void ) { m_fAttacking = m_fLockHeight = m_fLockYaw = false; }

	Vector	m_vecEnemyPos;		// where it saw the enemy last
	float	m_flLastSeen;

	Vector	m_posBeam;
	float	m_flBeamOffset;		// to the side, the beam sweeps over the target
	float	m_flBeamDir;
	float	m_flBeamExpireTime;
	EHANDLE	m_hBeam;
	EHANDLE	m_hGlow;

	float	m_flTorsoYaw, m_flIdealTorsoYaw;
	float	m_flHeadYaw, m_flIdealHeadYaw;
	float	m_flHeadPitch, m_flIdealHeadPitch;

	float	m_flLevels[LEVEL_COUNT];	// heights of its origin
	float	m_flTargetLevels[LEVEL_COUNT];	// an enemy above one of them belongs to this level
	int	m_iLevel;
	float	m_flDesiredHeight;
	float	m_flLevelSpeed;		// units per think

	bool	m_fAttacking;
	bool	m_fLockHeight;
	bool	m_fLockYaw;
	bool	m_fWasHit;
	bool	m_fAlerted;
	bool	m_fTopLevelLocked;
	bool	m_fBlinked;

	float	m_flTakeHitTime;		// can't be hurt before
	float	m_flHitTime;
	float	m_flNextMeleeTime;
	float	m_flNextPainTime;
	float	m_flDeathStartTime;
	float	m_flLastBlinkTime;
};

LINK_ENTITY_TO_CLASS( monster_pitworm, CPitWorm );
LINK_ENTITY_TO_CLASS( monster_pitworm_up, CPitWorm );

BEGIN_DATADESC( CPitWorm )
	DEFINE_FIELD( m_vecEnemyPos, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_flLastSeen, FIELD_TIME ),
	DEFINE_FIELD( m_posBeam, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_flBeamOffset, FIELD_FLOAT ),
	DEFINE_FIELD( m_flBeamDir, FIELD_FLOAT ),
	DEFINE_FIELD( m_flBeamExpireTime, FIELD_TIME ),
	DEFINE_FIELD( m_hBeam, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hGlow, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flTorsoYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flIdealTorsoYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHeadYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flIdealHeadYaw, FIELD_FLOAT ),
	DEFINE_FIELD( m_flHeadPitch, FIELD_FLOAT ),
	DEFINE_FIELD( m_flIdealHeadPitch, FIELD_FLOAT ),
	DEFINE_ARRAY( m_flLevels, FIELD_FLOAT, LEVEL_COUNT ),
	DEFINE_ARRAY( m_flTargetLevels, FIELD_FLOAT, LEVEL_COUNT ),
	DEFINE_FIELD( m_iLevel, FIELD_INTEGER ),
	DEFINE_FIELD( m_flDesiredHeight, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLevelSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_fAttacking, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fLockHeight, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fLockYaw, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fWasHit, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fAlerted, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fTopLevelLocked, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fBlinked, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flTakeHitTime, FIELD_TIME ),
	DEFINE_FIELD( m_flHitTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextMeleeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextPainTime, FIELD_TIME ),
	DEFINE_FIELD( m_flDeathStartTime, FIELD_TIME ),
	DEFINE_FIELD( m_flLastBlinkTime, FIELD_TIME ),
	DEFINE_FUNCTION( StartupThink ),
	DEFINE_FUNCTION( HuntThink ),
	DEFINE_FUNCTION( DyingThink ),
	DEFINE_FUNCTION( CommandUse ),
	DEFINE_FUNCTION( HitTouch ),
END_DATADESC()

static const sound_script_default_t SOUND_HIT_GROUND = { "PitWorm.HitGround", CHAN_WEAPON, { "tentacle/te_strike1.wav", "tentacle/te_strike2.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_BLAST = { "PitWorm.Blast", CHAN_VOICE, { "pitworm/pit_worm_attack_eyeblast.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_SWIPE = { "PitWorm.Swipe", CHAN_VOICE,
	{ "pitworm/pit_worm_attack_swipe1.wav", "pitworm/pit_worm_attack_swipe2.wav", "pitworm/pit_worm_attack_swipe3.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_SHOOT = { "PitWorm.Shoot", CHAN_WEAPON, { "debris/beamstart3.wav", "debris/beamstart8.wav" }, { 95, 105 } };
static const sound_script_default_t SOUND_PAIN = { "PitWorm.Pain", CHAN_VOICE,
	{ "pitworm/pit_worm_flinch1.wav", "pitworm/pit_worm_flinch2.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ALERT = { "PitWorm.Alert", CHAN_VOICE, { "pitworm/pit_worm_alert.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_IDLE = { "PitWorm.Idle", CHAN_VOICE,
	{ "pitworm/pit_worm_idle1.wav", "pitworm/pit_worm_idle2.wav", "pitworm/pit_worm_idle3.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_DIE = { "PitWorm.Die", CHAN_VOICE, { "pitworm/pit_worm_death.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const char *const SOUND_ATTACK_HIT = "PitWorm.AttackHit";

static const visual_default_t VISUAL_BEAM = visual_default_t( "PitWorm.Beam" ).Model( "sprites/laserbeam.spr" ).Color( 0, 255, 32 ).Alpha( 128 ).Beam( 80, 0 );
static const visual_default_t VISUAL_GLOW = visual_default_t( "PitWorm.EyeGlow" ).Model( "sprites/tele1.spr" ).RenderMode( kRenderGlow )
	.Color( 0, 255, 0 ).Alpha( 255 ).RenderFx( kRenderFxNoDissipation ).Scale( 0.75f ).Framerate( 10.0f );
static const visual_default_t VISUAL_LIGHT = visual_default_t( "PitWorm.EyeLight" ).Color( 128, 255, 128 ).Radius( 128.0f ).Life( 0.1f );

void CPitWorm::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/pit_worm_up.mdl" );
	for( const sound_script_default_t *sound : { &SOUND_HIT_GROUND, &SOUND_BLAST, &SOUND_SWIPE, &SOUND_SHOOT, &SOUND_PAIN, &SOUND_ALERT, &SOUND_IDLE, &SOUND_DIE } )
		PrecacheSoundScript( *sound );
	PrecacheSoundScript( SOUND_ATTACK_HIT, SOUND_NPC_ATTACK_HIT );
	PrecacheVisual( VISUAL_BEAM );
	PrecacheVisual( VISUAL_GLOW );
	PrecacheVisual( VISUAL_LIGHT );
}

void CPitWorm::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/pit_worm_up.mdl" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	UTIL_SetSize( pev, Vector( -32.0f, -32.0f, 0.0f ), Vector( 32.0f, 32.0f, 64.0f ));
	RelinkEntity( TRUE );

	SetBits( pev->flags, FL_MONSTER | FL_FLY );
	pev->takedamage = DAMAGE_AIM;
	if( !pev->health )
		pev->health = GetSkillValue( "pitworm_health" );
	pev->max_health = pev->health;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	m_flFieldOfView = m_flCustomFieldOfView ? m_flCustomFieldOfView : 0.5f;

	PlayFromStart( "idle" );
	InitBoneControllers();

	const float height = GetAbsOrigin().z;
	for( int i = 0; i < LEVEL_COUNT; i++ )
	{
		m_flTargetLevels[i] = height;
		m_flLevels[i] = height - ( i == LEVEL_TOP ? 350.0f : 300.0f );
	}
	m_iLevel = LEVEL_DEAD;
	m_flDesiredHeight = height;
	m_flLevelSpeed = 10.0f;
	m_flLastBlinkTime = gpGlobals->time;

	SetThink( &CPitWorm::StartupThink );
	SetTouch( &CPitWorm::HitTouch );
	SetNextThink( 0.1f );
}

// the hitboxes of the model reach this far
void CPitWorm::SetObjectCollisionBox( void )
{
	pev->absmin = GetAbsOrigin() + Vector( -400.0f, -400.0f, 0.0f );
	pev->absmax = GetAbsOrigin() + Vector( 400.0f, 400.0f, 850.0f );
}

Vector CPitWorm::EyePosition( void )
{
	Vector eye, angles;
	GetAttachment( 0, eye, angles );
	return eye;
}

void CPitWorm::IdleSound( void ) { EmitSoundScript( SOUND_IDLE.name ); }
void CPitWorm::AlertSound( void ) { EmitSoundScript( SOUND_ALERT.name ); }
void CPitWorm::DeathSound( void ) { EmitSoundScript( SOUND_DIE.name ); }

void CPitWorm::PainSound( void )
{
	if( gpGlobals->time < m_flNextPainTime )
		return;
	EmitSoundScript( SOUND_PAIN.name );
	m_flNextPainTime = gpGlobals->time + RANDOM_FLOAT( 2.0f, 5.0f );
}

void CPitWorm::PlayFromStart( const char *sequence )
{
	pev->sequence = Q_max( LookupSequence( sequence ), 0 );
	pev->frame = 0;
	ResetSequenceInfo();
}

void CPitWorm::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case PITWORM_AE_SWIPE:
		EmitSoundScript( SOUND_HIT_GROUND.name );
		if( pev->sequence == LookupSequence( "attack" ))
			UTIL_ScreenShake( GetAbsOrigin(), 12.0f, 100.0f, 2.0f, 1000.0f );
		else
			UTIL_ScreenShake( GetAbsOrigin(), 4.0f, 3.0f, 1.0f, 750.0f );
		break;
	case PITWORM_AE_EYEBLAST_START:
		if( m_hEnemy != NULL )
		{
			m_posBeam = m_hEnemy->GetAbsOrigin() + Vector( 0.0f, 0.0f, 24.0f );
			ShootBeam();
		}
		m_fLockYaw = true;
		break;
	case PITWORM_AE_EYEBLAST_END:
		m_fLockYaw = true;
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

// only the eye can be hurt, and this makes the worm flinch instead of killing it
void CPitWorm::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( ptr->iHitgroup != HITGROUP_EYE )
	{
		if( pev->dmgtime != gpGlobals->time || RANDOM_LONG( 0, 10 ) == 0 )
		{
			UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 0.5f, 1.5f ));
			pev->dmgtime = gpGlobals->time;
		}
		return;
	}
	if( gpGlobals->time <= m_flTakeHitTime || pev->takedamage == DAMAGE_NO )
		return;

	pev->health -= flDamage;
	if( pev->health <= 0.0f )
	{
		pev->health = pev->max_health;
		m_fWasHit = true;
		m_flTakeHitTime = gpGlobals->time + RANDOM_FLOAT( 2.0f, 4.0f );
	}

	if( m_bloodColor != DONT_BLEED )
	{
		SpawnBlood( ptr->vecEndPos - vecDir * 4.0f, m_bloodColor, flDamage * 10.0f );
		TraceBleed( flDamage, vecDir, ptr, bitsDamageType );
	}

	CBaseEntity *attacker = pevAttacker ? CBaseEntity::Instance( pevAttacker ) : NULL;
	if( m_hEnemy == NULL && attacker && attacker != this && attacker->MyMonsterPointer( ))
		m_hEnemy = attacker;
	if( pev->skin == 0 )
	{
		pev->skin = 1;
		m_flLastBlinkTime = gpGlobals->time;
	}
}

int CPitWorm::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( pev->deadflag == DEAD_NO && EntityTemplates_PainSound( this, flDamage ))
		PainSound();
	return 0;
}

void CPitWorm::CommandUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	switch( useType )
	{
	case USE_ON:
		if( pActivator )
			CSoundEnt::InsertSound( bits_SOUND_WORLD, pActivator->GetAbsOrigin(), 1024, 1.0f );
		break;
	case USE_OFF:
	case USE_TOGGLE:
		pev->takedamage = DAMAGE_NO;
		pev->health = 0;
		SetThink( &CPitWorm::DyingThink );
		SetNextThink( 0 );
		break;
	default:
		break;
	}
}

void CPitWorm::UpdateOnRemove( void )
{
	StopBeam();
	BaseClass::UpdateOnRemove();
}

void CPitWorm::StartupThink( void )
{
	static const char *const nodes[LEVEL_COUNT] = { "pw_tleveldead", "pw_tlevel1", "pw_tlevel2", "pw_tlevel3" };
	static const char *const starts[LEVEL_COUNT] = { "pw_leveldead", "pw_level1", "pw_level2", "pw_level3" };

	m_iLevel = LEVEL_MIDDLE;
	for( int i = 0; i < LEVEL_COUNT; i++ )
	{
		if( CBaseEntity *node = UTIL_FindEntityByTargetname( NULL, nodes[i] ))
		{
			m_flTargetLevels[i] = node->GetAbsOrigin().z;
			m_flLevels[i] = m_flTargetLevels[i] - ( i == LEVEL_TOP ? 350.0f : 300.0f );
		}
		if( !FStringNull( pev->target ) && FStrEq( STRING( pev->target ), starts[i] ))
			m_iLevel = i;
	}
	m_flDesiredHeight = m_flLevels[m_iLevel];
	pev->view_ofs = EyePosition() - GetAbsOrigin();

	SetThink( &CPitWorm::HuntThink );
	SetUse( &CPitWorm::CommandUse );
	SetNextThink( 0.1f );
}

void CPitWorm::DyingThink( void )
{
	SetNextThink( 0.1f );
	GlowShellUpdate();
	DispatchAnimEvents();
	StudioFrameAdvance();

	if( pev->deadflag == DEAD_NO )
	{
		pev->deadflag = DEAD_DYING;
		m_flDeathStartTime = gpGlobals->time;
		m_flDesiredHeight = m_flLevels[LEVEL_DEAD];
		m_flLevelSpeed = 5.0f;
		PlayFromStart( "death" );
		DeathSound();
		StopBeam();
		SetUse( NULL );
		SetTouch( NULL );
		return;
	}

	if( gpGlobals->time - m_flDeathStartTime > 3.0f )
		Move();
	if( fabs( GetAbsOrigin().z - m_flLevels[LEVEL_DEAD] ) < 16.0f )
	{
		pev->deadflag = DEAD_DEAD;
		SetThink( &CBaseEntity::SUB_Remove );
	}
}

void CPitWorm::Blink( void )
{
	if( pev->skin == 0 && gpGlobals->time - m_flLastBlinkTime >= 6.0f && m_hBeam == NULL )
	{
		pev->skin = 1;
		m_flLastBlinkTime = gpGlobals->time;
	}
	else if( pev->skin )
		pev->skin = pev->skin >= 5 ? 0 : pev->skin + 1;
}

void CPitWorm::HuntThink( void )
{
	SetNextThink( 0.1f );
	GlowShellUpdate();
	DispatchAnimEvents();
	StudioFrameAdvance();

	if( m_hBeam != NULL )
	{
		if( m_hEnemy != NULL && m_flBeamExpireTime > gpGlobals->time )
			StrafeBeam();
		else
			StopBeam();
	}
	Blink();

	if( m_fWasHit )
	{
		m_fWasHit = false;
		StopAttacking();
		StopBeam();
		PlayFromStart( RANDOM_LONG( 0, 1 ) ? "flinch1" : "flinch2" );
		PainSound();
	}
	else if( m_fSequenceFinished )
	{
		if( m_fAttacking )
			m_flNextMeleeTime = gpGlobals->time + 0.25f;
		const int previous = pev->sequence;
		NextActivity();
		if( pev->sequence != previous || !m_fSequenceLoops )
		{
			pev->frame = 0;
			ResetSequenceInfo();
		}
	}

	if( m_hEnemy != NULL && FVisible( m_hEnemy ))
	{
		m_flLastSeen = gpGlobals->time;
		m_vecEnemyPos = m_hEnemy->GetAbsOrigin() + Vector( 0.0f, 0.0f, 24.0f );
	}

	Move();
	if( m_hEnemy != NULL && m_hBeam == NULL )
		TrackEnemy();
}

void CPitWorm::HitTouch( CBaseEntity *pOther )
{
	if( pOther->pev->modelindex == pev->modelindex || m_flHitTime > gpGlobals->time || !pOther->pev->takedamage )
		return;

	// only if the hitboxes were hit
	const TraceResult tr = UTIL_GetGlobalTrace();
	if( !tr.pHit || tr.pHit->v.modelindex != pev->modelindex )
		return;

	pOther->TakeDamage( pev, pev, GetSkillValue( "pitworm_dmg_swipe" ), DMG_CRUSH | DMG_SLASH );
	pOther->pev->punchangle.z = 15.0f;
	pOther->SetAbsVelocity( pOther->GetAbsVelocity() + Vector( 0.0f, 0.0f, 200.0f ));
	EmitSoundScript( SOUND_ATTACK_HIT );
	m_flHitTime = gpGlobals->time + 1.0f;
}

void CPitWorm::NextActivity( void )
{
	StopAttacking();

	if( m_hEnemy != NULL )
	{
		const bool lost = gpGlobals->time > m_flLastSeen + 15.0f && ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length() > 700.0f;
		if( !m_hEnemy->IsAlive() || lost )
		{
			m_hEnemy = NULL;
			m_flIdealHeadYaw = 0.0f;
		}
	}
	if( m_hEnemy == NULL )
	{
		Look( 4096 );
		m_hEnemy = BestVisibleEnemy();
		if( m_hEnemy != NULL )
		{
			m_flLastSeen = gpGlobals->time;
			m_vecEnemyPos = m_hEnemy->GetAbsOrigin() + Vector( 0.0f, 0.0f, 24.0f );
		}
	}

	if( m_hEnemy != NULL && !m_fAlerted )
	{
		m_fAlerted = true;
		AlertSound();
		pev->sequence = LookupSequence( "scream" );
		return;
	}
	if( !m_fAlerted )
		return;

	const bool arrived = GetAbsOrigin().z == m_flDesiredHeight;
	if( arrived && fabs( m_flIdealTorsoYaw - m_flTorsoYaw ) <= 10.0f && Attack( ))
		return;
	if( RANDOM_LONG( 0, 2 ) == 0 )
		IdleSound();
	pev->sequence = LookupSequence( arrived ? "idle2" : "idle" );
}

// The claws reach through the doors of the pit on some sides of some levels, and hurt there also if the enemy hides behind the wall.
const char *CPitWorm::ChooseAttack( float distance, float side )
{
	if( !FVisible( m_vecEnemyPos ))
	{
		if( distance < 600.0f )
			return NULL;
		if( m_iLevel == LEVEL_MIDDLE && side >= 30.0f )
			return "doorclaw1";
		if( m_iLevel == LEVEL_LOW && side <= -30.0f )
			return "doorclaw2";
		if( m_iLevel == LEVEL_LOW && side >= 30.0f )
			return "doorclaw3";
		return NULL;
	}

	const bool far = distance > CLAW_REACH;
	switch( m_iLevel )
	{
	case LEVEL_TOP:
		return far ? "eyeblast" : RANDOM_LONG( 0, 1 ) ? "platclaw1" : "platclaw2";
	case LEVEL_MIDDLE:
		if( side >= 30.0f )
			return "doorclaw1";
		return far || side >= -50.0f ? "eyeblast" : "attack";
	case LEVEL_LOW:
		if( side >= 50.0f )
			return "doorclaw3";
		if( side <= -30.0f )
			return "doorclaw2";
		return far ? "eyeblast" : "attacklow";
	default:
		return "eyeblast";	// the enemy stands below, there is no room for the claws
	}
}

bool CPitWorm::Attack( void )
{
	if( m_hEnemy == NULL || m_flNextMeleeTime > gpGlobals->time )
		return false;

	const Vector toEnemy = m_vecEnemyPos - GetAbsOrigin();
	const float side = UTIL_AngleDiff( UTIL_VecToYaw( toEnemy ), GetAbsAngles().y );
	const char *attack = ChooseAttack( ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length2D(), side );
	const int sequence = attack ? LookupSequence( attack ) : -1;
	if( sequence < 0 )
		return false;

	pev->sequence = sequence;
	if( !strncmp( attack, "doorclaw", 8 ))
	{
		m_flIdealHeadYaw = 0.0f;
		m_fLockYaw = true;
	}
	EmitSoundScript( FStrEq( attack, "eyeblast" ) ? SOUND_BLAST.name : SOUND_SWIPE.name );
	m_fAttacking = true;
	m_fLockHeight = true;
	return true;
}

void CPitWorm::ShootBeam( void )
{
	StopBeam();
	CBeam *beam = CreateBeamFromVisual( GetVisual( VISUAL_BEAM ));
	if( !beam )
		return;
	m_hBeam = beam;

	// starts beside the target, on the side to which the head already looks
	m_flBeamDir = m_flHeadYaw > 0.0f ? -1.0f : 1.0f;
	m_flBeamOffset = -80.0f * m_flBeamDir;
	m_flBeamExpireTime = gpGlobals->time + 0.9f;
	if( fabs( m_flHeadYaw - m_flBeamDir * 25.0f ) > EYE_LIMIT )
		m_flIdealHeadYaw += m_flBeamDir * 50.0f;

	TraceResult tr;
	TraceBeam( tr );
	beam->PointEntInit( tr.vecEndPos, entindex( ));
	beam->SetEndAttachment( 1 );
	const Vector eye = EyePosition();
	beam->DoSparks( eye, eye );
	BeamHit( tr );
	EmitSoundScript( SOUND_SHOOT.name );

	if( CSprite *glow = CreateSpriteFromVisual( GetVisual( VISUAL_GLOW ), eye ))
	{
		m_hGlow = glow;
		glow->SetAttachment( edict(), 1 );
		glow->TurnOn();
	}
}

void CPitWorm::StrafeBeam( void )
{
	m_flBeamOffset += m_flBeamDir * 20.0f;
	TraceResult tr;
	TraceBeam( tr );
	CBeam *beam = static_cast<CBeam *>( (CBaseEntity *)m_hBeam );
	beam->SetStartPos( tr.vecEndPos );
	beam->RelinkBeam();
	BeamHit( tr );
}

void CPitWorm::TraceBeam( TraceResult &tr )
{
	const Vector eye = EyePosition();
	const Vector direction = ( m_posBeam - eye ).Normalize();
	const Vector right = CrossProduct( direction, Vector( 0.0f, 0.0f, 1.0f )).Normalize();
	UTIL_TraceLine( eye, eye + right * m_flBeamOffset + direction * BEAM_REACH, dont_ignore_monsters, edict(), &tr );
	SendVisualLight( eye, GetVisual( VISUAL_LIGHT ));
}

void CPitWorm::BeamHit( TraceResult &tr )
{
	CBaseEntity *victim = CBaseEntity::Instance( tr.pHit );
	if( victim && victim->pev->takedamage )
	{
		ClearMultiDamage();
		victim->TraceAttack( pev, GetSkillValue( "pitworm_dmg_beam" ), ( tr.vecEndPos - EyePosition( )).Normalize(), &tr, DMG_ENERGYBEAM );
		ApplyMultiDamage( pev, pev );
	}
	else if( tr.flFraction != 1.0f && m_hBeam != NULL )
	{
		UTIL_DecalTrace( &tr, "{shot1" );
		static_cast<CBeam *>( (CBaseEntity *)m_hBeam )->DoSparks( tr.vecEndPos, tr.vecEndPos );
	}
}

void CPitWorm::StopBeam( void )
{
	if( m_hBeam != NULL )
		UTIL_Remove( m_hBeam );
	if( m_hGlow != NULL )
		UTIL_Remove( m_hGlow );
	m_hBeam = m_hGlow = NULL;
}

static bool Approach( float &value, float target, float step )
{
	if( value == target )
		return false;
	value = value < target ? Q_min( value + step, target ) : Q_max( value - step, target );
	return true;
}

void CPitWorm::Move( void )
{
	Vector origin = GetAbsOrigin();
	if( Approach( origin.z, m_flDesiredHeight, m_flLevelSpeed ))
		UTIL_SetOrigin( this, origin );
	if( Approach( m_flTorsoYaw, m_flIdealTorsoYaw, 5.0f ))
		SetBoneController( CONTROLLER_BODY_YAW, m_flTorsoYaw );
	if( Approach( m_flHeadYaw, m_flIdealHeadYaw, 5.0f ))
		SetBoneController( CONTROLLER_EYE_YAW, m_flHeadYaw );
	if( Approach( m_flHeadPitch, m_flIdealHeadPitch, 5.0f ))
		SetBoneController( CONTROLLER_EYE_PITCH, m_flHeadPitch );
}

void CPitWorm::TrackEnemy( void )
{
	const Vector eye = EyePosition(), enemyEye = m_hEnemy->EyePosition();
	Vector fromBody = enemyEye - GetAbsOrigin();
	fromBody.z = enemyEye.z - eye.z;
	m_flIdealHeadPitch = bound( -EYE_LIMIT, UTIL_AngleDiff( UTIL_VecToAngles( fromBody ).x, GetAbsAngles().x ), EYE_LIMIT );

	float side = UTIL_AngleDiff( UTIL_VecToYaw( enemyEye - eye ), GetAbsAngles().y );
	if( !m_fLockYaw )
	{
		// the walls of the pit leave less room on some levels
		side = bound( m_iLevel == LEVEL_LOW ? -30.0f : -50.0f, side, m_iLevel == LEVEL_MIDDLE ? 30.0f : 50.0f );
		m_flIdealTorsoYaw = side;
	}
	if( !m_fAttacking )
		m_flIdealHeadYaw = bound( -EYE_LIMIT, m_flTorsoYaw - side, EYE_LIMIT );

	if( m_fLockHeight )
		return;
	const float height = m_hEnemy->GetAbsOrigin().z;
	if( height <= m_flTargetLevels[LEVEL_LOW] )
		m_iLevel = LEVEL_DEAD;
	else if( height <= m_flTargetLevels[LEVEL_MIDDLE] )
		m_iLevel = LEVEL_LOW;
	else if( m_fTopLevelLocked || height <= m_flTargetLevels[LEVEL_TOP] )
		m_iLevel = LEVEL_MIDDLE;
	else
		m_iLevel = LEVEL_TOP;
	m_flDesiredHeight = m_flLevels[m_iLevel];
}

void CPitWorm::LockTopLevel( void )
{
	m_fTopLevelLocked = true;
	if( m_iLevel != LEVEL_TOP || pev->deadflag != DEAD_NO )
		return;
	pev->health = pev->max_health;
	m_fWasHit = true;
	m_iLevel = LEVEL_MIDDLE;
	m_flTakeHitTime = gpGlobals->time + RANDOM_FLOAT( 2.0f, 4.0f );
	m_flDesiredHeight = m_flLevels[LEVEL_MIDDLE];
}

// drives the worm away from the highest level for good
class CPitWormSteamLock : public CPointEntity
{
	DECLARE_CLASS( CPitWormSteamLock, CPointEntity );
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		for( const char *classname : { "monster_pitworm", "monster_pitworm_up" } )
		{
			CBaseEntity *worm = NULL;
			while(( worm = UTIL_FindEntityByClassname( worm, classname )) != NULL )
				static_cast<CPitWorm *>( worm )->LockTopLevel();
		}
	}
};

LINK_ENTITY_TO_CLASS( info_pitworm_steam_lock, CPitWormSteamLock );

class CPitWormGib : public CBaseEntity
{
	DECLARE_CLASS( CPitWormGib, CBaseEntity );
public:
	void Spawn( void ) override;
	void Precache( void ) override { PRECACHE_MODEL( "models/pit_worm_gibs.mdl" ); }
	void FloatThink( void );

	DECLARE_DATADESC();
};

LINK_ENTITY_TO_CLASS( pitworm_gib, CPitWormGib );

BEGIN_DATADESC( CPitWormGib )
	DEFINE_FUNCTION( FloatThink ),
END_DATADESC()

void CPitWormGib::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "pitworm_gib" );
	pev->movetype = MOVETYPE_BOUNCE;
	pev->friction = 0.55f;
	pev->solid = SOLID_NOT;
	SET_MODEL( edict(), "models/pit_worm_gibs.mdl" );
	pev->body = RANDOM_LONG( 0, Q_max( MODEL_FRAMES( pev->modelindex ), 1 ) - 1 );
	UTIL_SetSize( pev, Vector( -8.0f, -8.0f, -4.0f ), Vector( 8.0f, 8.0f, 16.0f ));
	SetThink( &CPitWormGib::FloatThink );
	SetNextThink( 0.1f );
}

void CPitWormGib::FloatThink( void )
{
	Vector velocity = GetAbsVelocity();
	if( pev->waterlevel == 3 )
	{
		pev->movetype = MOVETYPE_FLY;
		velocity = velocity * 0.8f;
		velocity.z += 8.0f;
		SetLocalAvelocity( GetLocalAvelocity() * 0.9f );
	}
	else
	{
		if( pev->waterlevel == 0 )
			pev->movetype = MOVETYPE_BOUNCE;
		velocity.z -= 8.0f;
	}
	SetAbsVelocity( velocity );
	SetNextThink( 0.1f );
}

// throws one piece in the direction of its angles
class CPitWormGibShooter : public CPointEntity
{
	DECLARE_CLASS( CPitWormGibShooter, CPointEntity );
public:
	void Precache( void ) override { UTIL_PrecacheOther( "pitworm_gib" ); }
	void Spawn( void ) override
	{
		Precache();
		BaseClass::Spawn();
	}
	void KeyValue( KeyValueData *pkvd ) override
	{
		if( FStrEq( pkvd->szKeyName, "m_flVelocity" ))
		{
			pev->speed = Q_atof( pkvd->szValue );
			pkvd->fHandled = TRUE;
		}
		else
			BaseClass::KeyValue( pkvd );
	}
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		CBaseEntity *gib = CVAR_GET_FLOAT( "violence_hgibs" ) != 0.0f ? CBaseEntity::Create( "pitworm_gib", GetAbsOrigin(), g_vecZero ) : NULL;
		if( gib )
		{
			UTIL_MakeVectors( GetAbsAngles( ));
			gib->SetAbsVelocity( gpGlobals->v_forward * pev->speed );
		}
		UTIL_Remove( this );
	}
};

LINK_ENTITY_TO_CLASS( pitworm_gibshooter, CPitWormGibShooter );
