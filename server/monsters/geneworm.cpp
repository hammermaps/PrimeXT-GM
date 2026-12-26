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
// Gene worm of Opposing Force. The map activates it, lasers named "left_eye_laser" and "right_eye_laser" blind it,
// then its orifice can be hurt until it sends a shock trooper. This repeats until it dies.
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "entities/geneworm_effects.h"
#include "entity_sounds.h"
#include "skill_values.h"
#include "visuals.h"
#include "weapons.h"
#include "entity_templates.h"

enum { SKIN_OPEN, SKIN_LEFT_HURT, SKIN_RIGHT_HURT, SKIN_CLOSED };
enum { ATTACHMENT_MOUTH, ATTACHMENT_ORIFICE, ATTACHMENT_RIGHT_EYE, ATTACHMENT_LEFT_EYE };
enum { HITGROUP_LEFT_EYE = 4, HITGROUP_RIGHT_EYE, HITGROUP_ORIFICE };
enum
{
	GENEWORM_AE_SPIT = 0,
	GENEWORM_AE_PORTAL = 2,
	GENEWORM_AE_LEFT_ON,		// triggers of the map that hurt
	GENEWORM_AE_LEFT_OFF,
	GENEWORM_AE_RIGHT_ON,
	GENEWORM_AE_RIGHT_OFF,
	GENEWORM_AE_CENTER_ON,
	GENEWORM_AE_CENTER_OFF,
	GENEWORM_AE_MAD,
};

constexpr float FAR_AUDIBLE = 0.1f;
constexpr float ORIFICE_OPEN_TIME = 20.0f;
constexpr int WOUNDS_TO_DIE = 4;

class CGeneWorm : public CBaseMonster
{
	DECLARE_CLASS( CGeneWorm, CBaseMonster );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_RACEX_SHOCK; }
	void SetObjectCollisionBox( void ) override;
	Vector EyePosition( void ) override { return Attachment( ATTACHMENT_MOUTH ); }

	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	void UpdateOnRemove( void ) override;

	void StartThink( void );
	void HuntThink( void );
	void DyingThink( void );
	void CommandUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void HitTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

private:
	Vector Attachment( int number );
	void PlayFromStart( const char *sequence );
	void HurtEye( bool left, entvars_t *laser, float damage, const Vector &direction, TraceResult *tr, int damageType );
	void HurtOrifice( float damage, TraceResult *tr );
	void PlayPain( void );
	void NextActivity( void );
	bool Attack( void );
	void Spit( void );
	void RemoveGlow( void );
	void SwitchHurtTriggers( const char *targetName, USE_TYPE useType );
	bool Blind( void ) const { return m_fLeftEyeHit && m_fRightEyeHit; }

	Vector	m_posTarget;
	float	m_flLastSeen;
	float	m_flHitTime;
	float	m_flNextMeleeTime;
	float	m_flNextRangeTime;
	float	m_flNextMadTime;
	float	m_flOrificeCloseTime;
	float	m_flSpitEndTime;
	float	m_flDeathStart;
	int	m_iWounds;
	bool	m_fWasHit;
	bool	m_fLeftEyeHit;
	bool	m_fRightEyeHit;
	bool	m_fGetMad;
	bool	m_fOrificeHit;
	bool	m_fSpawningTrooper;
	bool	m_fSpitting;
	bool	m_fActivated;
	bool	m_fEntered;
	bool	m_fTeleported;
	EHANDLE	m_hGlow;		// in the orifice, becomes the portal of the trooper
};

LINK_ENTITY_TO_CLASS( monster_geneworm, CGeneWorm );

BEGIN_DATADESC( CGeneWorm )
	DEFINE_FIELD( m_posTarget, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( m_flLastSeen, FIELD_TIME ),
	DEFINE_FIELD( m_flHitTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextMeleeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextRangeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flNextMadTime, FIELD_TIME ),
	DEFINE_FIELD( m_flOrificeCloseTime, FIELD_TIME ),
	DEFINE_FIELD( m_flSpitEndTime, FIELD_TIME ),
	DEFINE_FIELD( m_flDeathStart, FIELD_TIME ),
	DEFINE_FIELD( m_iWounds, FIELD_INTEGER ),
	DEFINE_FIELD( m_fWasHit, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fLeftEyeHit, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fRightEyeHit, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fGetMad, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fOrificeHit, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fSpawningTrooper, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fSpitting, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fActivated, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fEntered, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fTeleported, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_hGlow, FIELD_EHANDLE ),
	DEFINE_FUNCTION( StartThink ),
	DEFINE_FUNCTION( HuntThink ),
	DEFINE_FUNCTION( DyingThink ),
	DEFINE_FUNCTION( CommandUse ),
	DEFINE_FUNCTION( HitTouch ),
END_DATADESC()

static const sound_script_default_t SOUND_IDLE = { "GeneWorm.Idle", CHAN_BODY,
	{ "geneworm/geneworm_idle1.wav", "geneworm/geneworm_idle2.wav", "geneworm/geneworm_idle3.wav", "geneworm/geneworm_idle4.wav" }, { 95, 105 }, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_DIE = { "GeneWorm.Die", CHAN_VOICE, { "geneworm/geneworm_death.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ATTACK_LEFT = { "GeneWorm.Attack1", CHAN_VOICE, { "geneworm/geneworm_attack_mounted_rocket.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ATTACK_RIGHT = { "GeneWorm.Attack2", CHAN_VOICE, { "geneworm/geneworm_attack_mounted_gun.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ATTACK_CENTER = { "GeneWorm.Attack3", CHAN_VOICE, { "geneworm/geneworm_big_attack_forward.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_SPIT = { "GeneWorm.BeamAttack", CHAN_VOICE, { "geneworm/geneworm_beam_attack.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ENTRY = { "GeneWorm.Entry", CHAN_VOICE, { "geneworm/geneworm_entry.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ORIFICE_OPENS = { "GeneWorm.BigPain1", CHAN_VOICE, { "geneworm/geneworm_final_pain1.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ORIFICE_OPEN = { "GeneWorm.BigPain2", CHAN_VOICE, { "geneworm/geneworm_final_pain2.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ORIFICE_HURT = { "GeneWorm.BigPain3", CHAN_VOICE, { "geneworm/geneworm_final_pain3.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_ORIFICE_CLOSES = { "GeneWorm.BigPain4", CHAN_VOICE, { "geneworm/geneworm_final_pain4.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_EYE_PAIN = { "GeneWorm.EyePain", CHAN_VOICE, { "geneworm/geneworm_shot_in_eye.wav" }, 100, 1.0f, FAR_AUDIBLE };
static const sound_script_default_t SOUND_LAUNCH = { "GeneWorm.LaunchSpawn", CHAN_WEAPON, { "debris/beamstart7.wav" }, { 95, 105 }, 1.0f, FAR_AUDIBLE };

static const visual_default_t VISUAL_EYE_LIGHT = visual_default_t( "GeneWorm.EyeLight" ).Color( 128, 255, 128 ).Radius( 48.0f ).Life( 0.1f );

static const Vector WORM_MINS( -437.0f, -720.0f, -332.0f ), WORM_MAXS( 425.0f, 164.0f, 355.0f );

void CGeneWorm::Precache( void )
{
	PRECACHE_MODEL( pev->model ? STRING( pev->model ) : "models/geneworm.mdl" );
	for( const sound_script_default_t *sound : { &SOUND_IDLE, &SOUND_DIE, &SOUND_ATTACK_LEFT, &SOUND_ATTACK_RIGHT, &SOUND_ATTACK_CENTER, &SOUND_SPIT, &SOUND_ENTRY,
		&SOUND_ORIFICE_OPENS, &SOUND_ORIFICE_OPEN, &SOUND_ORIFICE_HURT, &SOUND_ORIFICE_CLOSES, &SOUND_EYE_PAIN, &SOUND_LAUNCH } )
		PrecacheSoundScript( *sound );
	PrecacheVisual( VISUAL_EYE_LIGHT );
	UTIL_PrecacheOther( "env_genewormcloud" );
	UTIL_PrecacheOther( "env_genewormspawn" );
	EntityTemplates_PrecacheChildren( this, "monster_shocktrooper" );
}

void CGeneWorm::Spawn( void )
{
	Precache();
	SET_MODEL( edict(), pev->model ? STRING( pev->model ) : "models/geneworm.mdl" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_NOT;
	UTIL_SetSize( pev, WORM_MINS, WORM_MAXS );
	RelinkEntity( TRUE );

	SetBits( pev->flags, FL_MONSTER );
	pev->takedamage = DAMAGE_AIM;
	if( !pev->health )
		pev->health = GetSkillValue( "geneworm_health" );
	pev->max_health = pev->health;
	m_bloodColor = BLOOD_COLOR_YELLOW;
	m_flFieldOfView = m_flCustomFieldOfView ? m_flCustomFieldOfView : 0.5f;
	m_MonsterState = MONSTERSTATE_IDLE;

	// invisible until the map activates it
	pev->rendermode = kRenderTransTexture;
	pev->renderamt = 0;

	SetThink( &CGeneWorm::StartThink );
	SetNextThink( 0.1f );
}

void CGeneWorm::SetObjectCollisionBox( void )
{
	pev->absmin = GetAbsOrigin() + WORM_MINS;
	pev->absmax = GetAbsOrigin() + WORM_MAXS;
}

Vector CGeneWorm::Attachment( int number )
{
	Vector origin, angles;
	GetAttachment( number, origin, angles );
	return origin;
}

void CGeneWorm::PlayFromStart( const char *sequence )
{
	pev->sequence = Q_max( LookupSequence( sequence ), 0 );
	pev->frame = 0;
	ResetSequenceInfo();
}

void CGeneWorm::StartThink( void )
{
	pev->view_ofs = EyePosition() - GetAbsOrigin();
	PlayFromStart( "entry" );
	SetUse( &CGeneWorm::CommandUse );
	SetTouch( &CGeneWorm::HitTouch );
	SetThink( &CGeneWorm::HuntThink );
	SetNextThink( 0.1f );
}

void CGeneWorm::CommandUse( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( m_fActivated || ( useType != USE_TOGGLE && useType != USE_ON ))
		return;
	m_fActivated = true;
	PlayFromStart( "entry" );
	EmitSoundScript( SOUND_ENTRY.name );
	pev->solid = SOLID_BBOX;
	RelinkEntity( TRUE );
}

void CGeneWorm::HitTouch( CBaseEntity *pOther )
{
	if( pOther->pev->modelindex == pev->modelindex || m_flHitTime > gpGlobals->time || !pOther->pev->takedamage )
		return;
	const TraceResult tr = UTIL_GetGlobalTrace();
	if( !tr.pHit || tr.pHit->v.modelindex != pev->modelindex )
		return;

	m_flHitTime = gpGlobals->time + 0.5f;
	const bool limb = tr.iHitgroup >= 1 && tr.iHitgroup <= 3;
	pOther->TakeDamage( pev, pev, limb ? 5.0f + tr.iHitgroup * 5.0f : pOther->pev->health, DMG_CRUSH | DMG_SLASH );
	pOther->pev->punchangle.z = 15.0f;
	pOther->SetAbsVelocity( pOther->GetAbsVelocity() + Vector( 0.0f, 0.0f, 200.0f ));
	ClearBits( pOther->pev->flags, FL_ONGROUND );
}

// Explosions weaken the orifice, but only a direct hit counts as a wound.
int CGeneWorm::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	pev->health = Q_max( pev->health - flDamage, 1.0f );
	return 1;
}

void CGeneWorm::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	const bool laser = FClassnameIs( pevAttacker, "env_laser" );
	const bool eye = ptr->iHitgroup == HITGROUP_LEFT_EYE || ptr->iHitgroup == HITGROUP_RIGHT_EYE;

	if( ptr->iHitgroup == HITGROUP_ORIFICE )
	{
		if( !laser )
			HurtOrifice( flDamage, ptr );
		return;
	}
	if( laser && eye && m_fEntered )
	{
		if( !Blind() && !m_fGetMad )
			HurtEye( ptr->iHitgroup == HITGROUP_LEFT_EYE, pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( pev->dmgtime != gpGlobals->time || RANDOM_LONG( 0, 10 ) == 0 )
	{
		if( laser )
			UTIL_Sparks( ptr->vecEndPos );
		else if( FBitSet( bitsDamageType, DMG_BULLET ))
			UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1.0f, 2.0f ));
		pev->dmgtime = gpGlobals->time;
	}
}

void CGeneWorm::HurtEye( bool left, entvars_t *laser, float damage, const Vector &direction, TraceResult *tr, int damageType )
{
	bool &hit = left ? m_fLeftEyeHit : m_fRightEyeHit;
	if( hit || !FStrEq( STRING( laser->targetname ), left ? "left_eye_laser" : "right_eye_laser" ))
	{
		UTIL_Sparks( tr->vecEndPos );
		return;
	}

	hit = true;
	m_fWasHit = true;
	if( Blind( ))
	{
		pev->skin = SKIN_CLOSED;
		m_flOrificeCloseTime = gpGlobals->time + ORIFICE_OPEN_TIME;
	}
	else
	{
		pev->skin = left ? SKIN_LEFT_HURT : SKIN_RIGHT_HURT;
		m_fGetMad = true;
	}
	SpawnBlood( tr->vecEndPos - direction * 4.0f, m_bloodColor, 300.0f );
	TraceBleed( damage, direction, tr, damageType );
}

void CGeneWorm::HurtOrifice( float damage, TraceResult *tr )
{
	if( m_flOrificeCloseTime <= gpGlobals->time || m_fOrificeHit )
		return;
	pev->health -= damage;
	if( pev->health > 0.0f )
		return;

	pev->health = pev->max_health;
	m_fOrificeHit = true;
	m_fWasHit = true;
	m_iWounds++;
	SpawnBlood( tr->vecEndPos, m_bloodColor, 200.0f );
}

void CGeneWorm::HuntThink( void )
{
	SetNextThink( 0.1f );
	if( !m_fActivated )
		return;

	DispatchAnimEvents();
	StudioFrameAdvance();
	GlowShellUpdate();

	if( pev->rendermode == kRenderTransTexture )
	{
		pev->renderamt += 3.0f;
		if( pev->renderamt >= 248.0f )
		{
			pev->renderamt = 255.0f;
			pev->rendermode = kRenderNormal;
		}
	}

	if( m_iWounds >= WOUNDS_TO_DIE )
	{
		SetThink( &CGeneWorm::DyingThink );
		return;
	}

	if( m_fWasHit )
	{
		m_fWasHit = false;
		m_fSpitting = false;
		PlayPain();
	}
	else if( m_fSequenceFinished )
	{
		m_fEntered = true;
		const int previous = pev->sequence;
		NextActivity();
		if( !m_fSequenceLoops || previous != pev->sequence )
		{
			pev->frame = 0;
			ResetSequenceInfo();
		}
	}

	if( !m_fRightEyeHit )
		SendVisualLight( Attachment( ATTACHMENT_RIGHT_EYE ), GetVisual( VISUAL_EYE_LIGHT ));
	if( !m_fLeftEyeHit )
		SendVisualLight( Attachment( ATTACHMENT_LEFT_EYE ), GetVisual( VISUAL_EYE_LIGHT ));
	if( m_hGlow != NULL )
		UTIL_SetOrigin( m_hGlow, Attachment( ATTACHMENT_ORIFICE ));

	float yaw = 0.0f;
	if( m_hEnemy != NULL )
	{
		if( FVisible( m_hEnemy ))
		{
			m_flLastSeen = gpGlobals->time;
			m_posTarget = m_hEnemy->GetAbsOrigin() + Vector( 0.0f, 0.0f, 24.0f );
		}
		yaw = bound( -30.0f, UTIL_AngleDiff( UTIL_VecToYaw( m_posTarget - EyePosition( )), GetAbsAngles().y ), 30.0f );
	}
	SetBoneController( 0, yaw );

	if( m_fSpitting )
		Spit();
}

void CGeneWorm::PlayPain( void )
{
	if( !Blind( ))
	{
		PlayFromStart( m_fLeftEyeHit ? "eyepain1" : "eyepain2" );
		EmitSoundScript( SOUND_EYE_PAIN.name );
	}
	else if( m_fOrificeHit )
	{
		PlayFromStart( "bigpain3" );
		EmitSoundScript( SOUND_ORIFICE_HURT.name );
	}
	else
	{
		PlayFromStart( "bigpain1" );
		EmitSoundScript( SOUND_ORIFICE_OPENS.name );
		RemoveGlow();
		m_hGlow = CGeneWormSpawn::Glow( this, Attachment( ATTACHMENT_ORIFICE ));
	}
}

void CGeneWorm::NextActivity( void )
{
	if( m_hEnemy != NULL )
	{
		const bool lost = gpGlobals->time > m_flLastSeen + 15.0f && ( GetAbsOrigin() - m_hEnemy->GetAbsOrigin( )).Length2D() > 700.0f;
		if( !m_hEnemy->IsAlive() || lost )
			m_hEnemy = NULL;
	}
	if( m_hEnemy == NULL )
	{
		Look( 4096 );
		m_hEnemy = BestVisibleEnemy();
	}

	if( m_fGetMad )
	{
		m_fGetMad = false;
		pev->sequence = LookupSequence( "mad" );
		return;
	}

	if( Blind( ))
	{
		if( gpGlobals->time <= m_flOrificeCloseTime && !m_fOrificeHit )
		{
			pev->sequence = LookupSequence( "bigpain2" );
			EmitSoundScript( SOUND_ORIFICE_OPEN.name );
			return;
		}
		m_flOrificeCloseTime = gpGlobals->time;
		if( !m_fSpawningTrooper )
		{
			m_fSpawningTrooper = true;
			pev->sequence = LookupSequence( "bigpain4" );
			EmitSoundScript( SOUND_ORIFICE_CLOSES.name );
			return;
		}
		m_fLeftEyeHit = m_fRightEyeHit = m_fOrificeHit = m_fSpawningTrooper = false;
		pev->skin = SKIN_OPEN;
	}

	if( m_hEnemy != NULL )
	{
		if( Attack( ))
			return;
		if( m_iWounds > 1 && gpGlobals->time > m_flNextMadTime && RANDOM_LONG( 0, WOUNDS_TO_DIE - m_iWounds ) == 0 && FVisible( m_hEnemy ))
		{
			pev->sequence = LookupSequence( "mad" );
			m_flNextMadTime = gpGlobals->time + 15.0f;
			return;
		}
	}

	static const char *const idle[] = { "idlepain", "idlepain2", "idlepain3" };
	pev->sequence = LookupSequence( idle[Q_min( m_iWounds, 2 )] );
	EmitSoundScript( SOUND_IDLE.name );
}

bool CGeneWorm::Attack( void )
{
	if( m_flNextMeleeTime > gpGlobals->time )
		return false;
	const Vector enemy = m_hEnemy->GetAbsOrigin();
	if( !FVisible( enemy ))
		return false;

	m_posTarget = enemy;
	const float side = UTIL_AngleDiff( UTIL_VecToYaw( enemy - GetAbsOrigin( )), GetAbsAngles().y );
	if( gpGlobals->time > m_flNextRangeTime )
	{
		pev->sequence = LookupSequence( side >= 10.0f ? "dattack2" : side > -10.0f ? "dattack1" : "dattack3" );
		EmitSoundScript( SOUND_SPIT.name );
		m_flNextRangeTime = gpGlobals->time + RANDOM_FLOAT( 10.0f, 15.0f );
	}
	else if(( GetAbsOrigin() - enemy ).Length2D() < 1280.0f )
	{
		if( enemy.z > GetAbsOrigin().z && side >= 10.0f )
		{
			pev->sequence = LookupSequence( "melee1" );
			EmitSoundScript( SOUND_ATTACK_LEFT.name );
		}
		else if( enemy.z <= GetAbsOrigin().z || side > -2.0f )
		{
			pev->sequence = LookupSequence( "melee3" );
			EmitSoundScript( SOUND_ATTACK_CENTER.name );
		}
		else
		{
			pev->sequence = LookupSequence( "melee2" );
			EmitSoundScript( SOUND_ATTACK_RIGHT.name );
		}
	}
	else
		return false;

	m_flNextMeleeTime = gpGlobals->time + RANDOM_FLOAT( 3.0f, 5.0f );
	return true;
}

void CGeneWorm::Spit( void )
{
	if( gpGlobals->time > m_flSpitEndTime )
	{
		m_fSpitting = false;
		return;
	}
	if( m_hEnemy == NULL )
		return;
	const Vector mouth = EyePosition();
	Vector direction = ( m_hEnemy->EyePosition() - mouth ).Normalize();
	direction.z += RANDOM_FLOAT( -0.01f, 0.01f );
	CGeneWormCloud::Shoot( this, mouth, GetAbsAngles(), direction * CGeneWormCloud::SPEED );
}

void CGeneWorm::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case GENEWORM_AE_SPIT:
		m_fSpitting = true;
		m_flSpitEndTime = gpGlobals->time + 2.0f;
		break;
	case GENEWORM_AE_PORTAL:
		if( m_hGlow != NULL )
		{
			UTIL_MakeVectors( GetAbsAngles( ));
			EmitSoundScript( SOUND_LAUNCH.name );
			static_cast<CGeneWormSpawn *>( (CBaseEntity *)m_hGlow )->Launch( Attachment( ATTACHMENT_ORIFICE ), gpGlobals->v_forward * RANDOM_FLOAT( 300.0f, 350.0f ));
			m_hGlow = NULL;
		}
		break;
	case GENEWORM_AE_LEFT_ON: SwitchHurtTriggers( "GeneWormLeftSlash", USE_ON ); break;
	case GENEWORM_AE_LEFT_OFF: SwitchHurtTriggers( "GeneWormLeftSlash", USE_OFF ); break;
	case GENEWORM_AE_RIGHT_ON: SwitchHurtTriggers( "GeneWormRightSlash", USE_ON ); break;
	case GENEWORM_AE_RIGHT_OFF: SwitchHurtTriggers( "GeneWormRightSlash", USE_OFF ); break;
	case GENEWORM_AE_CENTER_ON: SwitchHurtTriggers( "GeneWormCenterSlash", USE_ON ); break;
	case GENEWORM_AE_CENTER_OFF: SwitchHurtTriggers( "GeneWormCenterSlash", USE_OFF ); break;
	case GENEWORM_AE_MAD:
		UTIL_FireTargets( "GeneWormWallHit", this, this, USE_TOGGLE );
		UTIL_ScreenShake( GetAbsOrigin(), 24.0f, 3.0f, 5.0f, 2048.0f );
		break;
	default:
		break;	// the models have the event of a body that falls down in many sequences
	}
}

// Relays and shakes of the map have the same names as the triggers. They only start with USE_ON.
void CGeneWorm::SwitchHurtTriggers( const char *targetName, USE_TYPE useType )
{
	CBaseEntity *target = NULL;
	while(( target = UTIL_FindEntityByTargetname( target, targetName )) != NULL )
	{
		if( target->pev->solid == ( useType == USE_ON ? SOLID_TRIGGER : SOLID_NOT ) || FBitSet( target->pev->flags, FL_KILLME ))
			continue;
		target->Use( this, this, useType, 0.0f );
	}
}

void CGeneWorm::RemoveGlow( void )
{
	if( m_hGlow != NULL )
		UTIL_Remove( m_hGlow );
	m_hGlow = NULL;
}

void CGeneWorm::UpdateOnRemove( void )
{
	RemoveGlow();
	BaseClass::UpdateOnRemove();
}

void CGeneWorm::DyingThink( void )
{
	SetNextThink( 0.1f );
	GlowShellUpdate();
	DispatchAnimEvents();
	StudioFrameAdvance();

	if( pev->deadflag == DEAD_NO )
	{
		pev->deadflag = DEAD_DYING;
		pev->rendermode = kRenderTransTexture;
		pev->renderamt = 255.0f;
		pev->renderfx = kRenderFxNone;
		m_flDeathStart = gpGlobals->time;
		PlayFromStart( "death" );
		EmitSoundScript( SOUND_DIE.name );
		RemoveGlow();

		UTIL_FireTargets( "GeneWormDead", this, this, USE_TOGGLE );
		for( const char *classname : { "monster_shocktrooper", "monster_shockroach" } )
		{
			CBaseEntity *helper = NULL;
			while(( helper = UTIL_FindEntityByClassname( helper, classname )) != NULL )
				helper->SUB_StartFadeOut();
		}
		return;
	}

	pev->renderamt = Q_max( pev->renderamt - 1.0f, 1.0f );
	if( !m_fTeleported && gpGlobals->time - m_flDeathStart >= 15.0f )
	{
		m_fTeleported = true;
		if( CBaseEntity *player = UTIL_PlayerByIndex( 1 ))
		{
			CBaseEntity *teleport = NULL;
			while(( teleport = UTIL_FindEntityByTargetname( teleport, "GeneWormTeleport" )) != NULL )
				teleport->Touch( player );
			UTIL_FireTargets( "GeneWormTeleport", player, player, USE_ON );
		}
	}
	if( m_fSequenceFinished && m_fTeleported )
		UTIL_Remove( this );
}
