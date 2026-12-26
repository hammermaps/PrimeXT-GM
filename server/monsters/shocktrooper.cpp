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
// Shock trooper of Opposing Force: a soldier of Race X with a shock rifle and spores
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "hgrunt.h"
#include "entity_sounds.h"
#include "shock_beam.h"
#include "skill_values.h"
#include "spore.h"
#include "visuals.h"
#include "entity_templates.h"

constexpr int GROUP_GUN = 1;
constexpr int GUN_HIDDEN = 1;
constexpr int LAST_BLINK_SKIN = 3;

class CShockTrooper : public CHGrunt
{
	DECLARE_CLASS( CShockTrooper, CHGrunt );
public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void MonsterThink( void ) override;
	int Classify( void ) override { return m_iClass ? m_iClass : CLASS_RACEX_SHOCK; }
	int IRelationship( CBaseEntity *pTarget ) override { return CSquadMonster::IRelationship( pTarget ); }
	const char *OwnGibs( int &count ) override { count = 6; return "models/strooper_gibs.mdl"; }
	BOOL CheckRangeAttack1( float flDot, float flDist ) override;
	BOOL CheckRangeAttack2( float flDot, float flDist ) override;
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void PainSound( void ) override;
	void DeathSound( void ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override
	{
		CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );	// no helmet
	}

	DECLARE_DATADESC();

protected:
	const char *DefaultModel( void ) override { return "models/strooper.mdl"; }
	float DefaultHealth( void ) override { return GetSkillValue( "shocktrooper_health" ) * GetSkillValue( "shocktrooper_health_factor" ); }
	float GrenadeSpeed( void ) override { return GetSkillValue( "shocktrooper_gspeed" ); }
	float KickDamage( void ) override { return GetSkillValue( "shocktrooper_kick" ); }
	void SetHull( void ) override { UTIL_SetSize( pev, Vector( -24.0f, -24.0f, 0.0f ), Vector( 24.0f, 24.0f, 72.0f )); }
	void Equip( void ) override;
	void PrecacheSounds( void ) override;
	const char *SentenceGroup( int sentence ) override;
	int &Question( void ) override;
	const char *ShootSequence( void ) override { return m_fStanding ? "standing_mp5" : "crouching_mp5"; }
	Schedule_t *RangeAttackSchedule( void ) override;
	void DropGuns( bool gibbed ) override;

private:
	void ShootBeam( void );
	void ThrowSpore( void );

	bool	m_fRightClaw;
	float	m_flRechargeTime;
	float	m_flBlinkTime;
};

LINK_ENTITY_TO_CLASS( monster_shocktrooper, CShockTrooper );

BEGIN_DATADESC( CShockTrooper )
	DEFINE_FIELD( m_fRightClaw, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flRechargeTime, FIELD_TIME ),
	DEFINE_FIELD( m_flBlinkTime, FIELD_TIME ),
END_DATADESC()

static const sound_script_default_t SOUND_PAIN = { "ShockTrooper.Pain", CHAN_VOICE,
	{ "shocktrooper/shock_trooper_pain1.wav", "shocktrooper/shock_trooper_pain2.wav", "shocktrooper/shock_trooper_pain3.wav",
	"shocktrooper/shock_trooper_pain4.wav", "shocktrooper/shock_trooper_pain5.wav" } };
static const sound_script_default_t SOUND_DIE = { "ShockTrooper.Die", CHAN_VOICE,
	{ "shocktrooper/shock_trooper_die1.wav", "shocktrooper/shock_trooper_die2.wav", "shocktrooper/shock_trooper_die3.wav", "shocktrooper/shock_trooper_die4.wav" } };
static const sound_script_default_t SOUND_FIRE = { "ShockTrooper.Fire", CHAN_WEAPON, { "weapons/shock_fire.wav" } };

static const visual_default_t VISUAL_FLASH = visual_default_t( "ShockTrooper.MuzzleFlash" ).Model( "sprites/muzzle_shock.spr" )
	.RenderMode( kRenderTransAdd ).Scale( 0.4f ).Alpha( 128 );

void CShockTrooper::Precache( void )
{
	BaseClass::Precache();
	PRECACHE_MODEL( "models/strooper_gibs.mdl" );
	PrecacheVisual( VISUAL_FLASH );
	UTIL_PrecacheOther( "shock_beam" );
	UTIL_PrecacheOther( "spore" );
	UTIL_PrecacheOther( "monster_shockroach" );
	EntityTemplates_PrecacheChildren( this, "monster_shockroach" );
}

void CShockTrooper::PrecacheSounds( void )
{
	PrecacheSoundScript( SOUND_PAIN );
	PrecacheSoundScript( SOUND_DIE );
	PrecacheSoundScript( SOUND_FIRE );
	PRECACHE_SOUND( "shocktrooper/shock_trooper_attack.wav" );	// played by the model
}

void CShockTrooper::Spawn( void )
{
	BaseClass::Spawn();
	m_bloodColor = BLOOD_COLOR_YELLOW;
	m_flRechargeTime = gpGlobals->time + GetSkillValue( "shocktrooper_rchgspeed" );
	m_flBlinkTime = gpGlobals->time + RANDOM_FLOAT( 3.0f, 7.0f );
}

void CShockTrooper::Equip( void )
{
	m_cClipSize = m_cAmmoLoaded = Q_max( 1, (int)GetSkillValue( "shocktrooper_maxcharge" ));
}

void CShockTrooper::MonsterThink( void )
{
	if( m_cAmmoLoaded < m_cClipSize && m_flRechargeTime <= gpGlobals->time )
	{
		m_cAmmoLoaded++;
		ClearConditions( bits_COND_NO_AMMO_LOADED );
		m_flRechargeTime = gpGlobals->time + GetSkillValue( "shocktrooper_rchgspeed" );
	}

	if( m_flBlinkTime <= gpGlobals->time )
	{
		pev->skin = pev->skin >= LAST_BLINK_SKIN ? 0 : pev->skin + 1;
		m_flBlinkTime = gpGlobals->time + ( pev->skin ? 0.1f : RANDOM_FLOAT( 3.0f, 7.0f ));
	}
	BaseClass::MonsterThink();
}

const char *CShockTrooper::SentenceGroup( int sentence )
{
	static const char *const groups[] = { "ST_GREN", "ST_ALERT", "ST_MONST", "ST_COVER", "ST_THROW", "ST_CHARGE", "ST_TAUNT",
		"ST_CHECK", "ST_QUEST", "ST_IDLE", "ST_CLEAR", "ST_ANSWER" };
	return groups[sentence];
}

// they don't answer human soldiers
int &CShockTrooper::Question( void )
{
	static int question = 0;
	return question;
}

void CShockTrooper::PainSound( void )
{
	if( gpGlobals->time <= m_flNextPainTime )
		return;
	EmitSoundScript( SOUND_PAIN.name );
	m_flNextPainTime = gpGlobals->time + 1.0f;
}

void CShockTrooper::DeathSound( void ) { EmitSoundScript( SOUND_DIE.name ); }

BOOL CShockTrooper::CheckRangeAttack1( float flDot, float flDist )
{
	return m_cAmmoLoaded >= 1 && BaseClass::CheckRangeAttack1( flDot, flDist );
}

BOOL CShockTrooper::CheckRangeAttack2( float flDot, float flDist )
{
	return HasWeapon( HGRUNT_HANDGRENADE ) && BaseClass::CheckRangeAttack2( flDot, flDist );
}

// throws spores more often than a grunt throws grenades
Schedule_t *CShockTrooper::RangeAttackSchedule( void )
{
	const bool eluded = InSquad() && MySquadLeader()->m_fEnemyEluded;
	if( !eluded && HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && RANDOM_LONG( 0, 3 ) == 0 && OccupySlot( bits_SLOTS_HGRUNT_GRENADE ))
		return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
	return BaseClass::RangeAttackSchedule();
}

void CShockTrooper::ShootBeam( void )
{
	if( m_hEnemy == NULL && !InScriptedAction( ))
		return;

	Vector gunPos, gunAngles;
	GetAttachment( 0, gunPos, gunAngles );
	SendVisualSprite( gunPos, GetVisual( VISUAL_FLASH ));

	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector origin = gunPos + gpGlobals->v_forward * 32.0f;
	const Vector direction = ShootAtEnemy( origin );
	const Vector angles = UTIL_VecToAngles( direction );
	CShockBeam::Shoot( this, origin, angles, direction * CShockBeam::SPEED );

	if( m_cAmmoLoaded > 0 )
		m_cAmmoLoaded--;
	SetBlending( 0, -angles.x );
	EmitSoundScript( SOUND_FIRE.name );
	CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), 384, 0.3f );
}

void CShockTrooper::ThrowSpore( void )
{
	if( InScriptedAction( ))
		m_vecTossVelocity = ScriptToss( GetGunPosition(), GrenadeSpeed(), false );
	CSpore::Shoot( this, GetAbsOrigin() + Vector( 0.0f, 0.0f, 98.0f ), GetAbsAngles(), m_vecTossVelocity, CSpore::THROWN );

	m_fThrowGrenade = FALSE;
	m_flNextGrenadeCheck = gpGlobals->time + 6.0f;
}

void CShockTrooper::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case HGRUNT_AE_RELOAD:
		m_cAmmoLoaded = m_cClipSize;
		ClearConditions( bits_COND_NO_AMMO_LOADED );
		break;

	case HGRUNT_AE_BURST1:
		ShootBeam();
		break;

	case HGRUNT_AE_GREN_TOSS:
		ThrowSpore();
		break;

	case HGRUNT_AE_BURST2:
	case HGRUNT_AE_BURST3:
	case HGRUNT_AE_GREN_LAUNCH:
	case HGRUNT_AE_GREN_DROP:
		break;

	case HGRUNT_AE_KICK:
		{
			CBaseEntity *pHurt = Kick();
			BaseClass::HandleAnimEvent( pEvent );
			if( pHurt )
				pHurt->pev->punchangle.z = m_fRightClaw ? -10.0f : 10.0f;
			m_fRightClaw = !m_fRightClaw;
		}
		break;

	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

// The rifle is alive.
void CShockTrooper::DropGuns( bool gibbed )
{
	if( GetBodygroup( GROUP_GUN ) == GUN_HIDDEN || FBitSet( pev->spawnflags, SF_MONSTER_NO_WPN_DROP ))
		return;

	Vector gunPos, gunAngles;
	GetAttachment( 0, gunPos, gunAngles );
	SetBodygroup( GROUP_GUN, GUN_HIDDEN );

	const Vector origin = gibbed ? gunPos + Vector( 0.0f, 0.0f, 32.0f ) : GetAbsOrigin() + Vector( 0.0f, 0.0f, 48.0f );
	CBaseEntity *entity = EntityTemplates_SpawnChild( this, "monster_shockroach", origin, Vector( 0.0f, gunAngles.y, 0.0f ), edict( ));
	CBaseMonster *roach = entity ? entity->MyMonsterPointer() : NULL;
	if( !roach )
		return;

	roach->m_iClass = m_iClass;
	if( ShouldFadeOnDeath( ))
		SetBits( roach->pev->spawnflags, SF_MONSTER_FADECORPSE );
	const float side = gibbed ? 100.0f : 20.0f;
	roach->SetAbsVelocity( Vector( RANDOM_FLOAT( -side, side ), RANDOM_FLOAT( -side, side ), gibbed ? RANDOM_FLOAT( 200.0f, 300.0f ) : RANDOM_FLOAT( 20.0f, 30.0f )));
	roach->SetLocalAvelocity( Vector( 0.0f, gibbed ? RANDOM_FLOAT( 200.0f, 300.0f ) : RANDOM_FLOAT( 20.0f, 40.0f ), 0.0f ));
}
