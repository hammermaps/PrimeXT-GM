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

#include "weapon_alien.h"
#include "player.h"
#include "gamerules.h"
#include "beam.h"
#include "skill_values.h"
#include "grapple_target.h"
#include "weapons/alien_weapons.h"
#include "server_weapon_layer_impl.h"

static const char MODEL_TIP[] = "models/shock_effect.mdl";
static const char SPRITE_TONGUE[] = "sprites/tongue.spr";
static const float PULL_SPEED = 450.0f;
static const int GRAPPLE_VOLUME = 450;

static const sound_script_default_t SOUNDS[] =
{
	{ "Grapple.Fire", CHAN_WEAPON, { "weapons/bgrapple_fire.wav" }, 125, 0.98f },
	{ "Grapple.Release", CHAN_WEAPON, { "weapons/bgrapple_release.wav" } },
	{ "Grapple.Pull", CHAN_STATIC, { "weapons/bgrapple_pull.wav" }, 125, 0.98f },
	{ "Grapple.Impact", CHAN_STATIC, { "weapons/bgrapple_impact.wav" }, 125, 0.98f },
	{ "Grapple.Cough", CHAN_STATIC, { "weapons/bgrapple_cough.wav" } },
	{ "Grapple.Bite", CHAN_VOICE, { "barnacle/bcl_chew1.wav", "barnacle/bcl_chew2.wav", "barnacle/bcl_chew3.wav" }, 125 },
};

// end of the tongue: flies until it touches something and stays there
class CGrappleTip : public CBaseEntity
{
	DECLARE_CLASS( CGrappleTip, CBaseEntity );
public:
	void Precache() override { PRECACHE_MODEL( MODEL_TIP ); }
	void Spawn() override;
	int ObjectCaps() override { return BaseClass::ObjectCaps() | FCAP_DONT_SAVE; }

	void EXPORT FlyThink();
	void EXPORT TongueTouch( CBaseEntity *pOther );

	DECLARE_DATADESC();

	EHANDLE			m_hTarget;
	grapple_size_t	m_size = GRAPPLE_NOT_A_TARGET;
	bool			m_touched = false;
};

LINK_ENTITY_TO_CLASS( grapple_tip, CGrappleTip );

BEGIN_DATADESC( CGrappleTip )
	DEFINE_FUNCTION( FlyThink ),
	DEFINE_FUNCTION( TongueTouch ),
END_DATADESC()

void CGrappleTip::Spawn()
{
	Precache();
	pev->classname = MAKE_STRING( "grapple_tip" );
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;
	SET_MODEL( edict(), MODEL_TIP );
	pev->rendermode = kRenderTransTexture;	// only the tongue is visible, the model would shine blue
	pev->renderamt = 0;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	RelinkEntity( TRUE );
	SetThink( &CGrappleTip::FlyThink );
	SetTouch( &CGrappleTip::TongueTouch );
	pev->nextthink = gpGlobals->time + 0.02f;
}

void CGrappleTip::FlyThink()
{
	UTIL_MakeVectors( GetAbsAngles( ));
	const Vector old = GetAbsVelocity();
	Vector velocity = old * 0.2f + gpGlobals->v_forward * ( old.Length() * 0.8f + 400.0f );
	const float maxSpeed = g_pGameRules->IsMultiplayer() ? 2000.0f : 750.0f;
	if( velocity.Length() > maxSpeed )
		velocity = velocity.Normalize() * maxSpeed;
	SetAbsVelocity( velocity );
	pev->nextthink = gpGlobals->time + 0.02f;
}

void CGrappleTip::TongueTouch( CBaseEntity *pOther )
{
	const Vector direction = GetAbsVelocity();
	SetAbsVelocity( g_vecZero );
	SetTouch( NULL );
	SetThink( NULL );
	m_touched = true;
	if( !pOther )
		return;

	m_size = Grapple_SizeOf( pOther );
	if( m_size == GRAPPLE_NOT_A_TARGET && pOther->IsBSPModel( ))
	{
		const Vector start = GetAbsOrigin(), end = start + direction.Normalize() * 64.0f;
		const char *texture = TRACE_TEXTURE( pOther->edict(), start, end );
		if( texture && !Q_strnicmp( texture, "xeno_grapple", 12 ))
			m_size = GRAPPLE_FIXED;
	}
	m_hTarget = pOther;
}

LINK_ENTITY_TO_CLASS( weapon_grapple, CGrapple );

BEGIN_DATADESC( CGrapple )
	DEFINE_FIELD( m_active, FIELD_BOOLEAN ),
END_DATADESC()

CGrapple::CGrapple() :
	m_active( FALSE ),
	m_missed( false ),
	m_wasStuck( false ),
	m_shootTime( 0.0f ),
	m_biteTime( 0.0f )
{
	m_pWeaponContext = std::make_unique<CGrappleWeaponContext>( std::make_unique<CServerWeaponLayerImpl>( this ));
}

void CGrapple::Spawn()
{
	Precache();
	SET_MODEL( edict(), "models/w_bgrap.mdl" );
	FallInit();
}

void CGrapple::Precache()
{
	PRECACHE_MODEL( "models/w_bgrap.mdl" );
	PRECACHE_MODEL( "models/v_bgrap.mdl" );
	PRECACHE_MODEL( "models/p_bgrap.mdl" );
	PRECACHE_MODEL( SPRITE_TONGUE );
	PRECACHE_SOUND( "weapons/alienweap_draw.wav" );
	PRECACHE_SOUND( "weapons/bgrapple_wait.wav" );
	for( const sound_script_default_t &sound : SOUNDS )
		PrecacheSoundScript( sound );
	UTIL_PrecacheOther( "grapple_tip" );
}

int CGrapple::AddToPlayer( CBasePlayer *pPlayer )
{
	if( !BaseClass::AddToPlayer( pPlayer ))
		return FALSE;
	pPlayer->NotifyWeaponPickup( m_pWeaponContext->m_iId );
	return TRUE;
}

void CGrapple::UpdateOnRemove()
{
	RemoveTongue();
	BaseClass::UpdateOnRemove();
}

void CGrapple::RemoveTongue()
{
	UTIL_Remove( m_hTip );
	UTIL_Remove( m_hBeam );
	m_hTip = m_hBeam = NULL;
}

void CGrapple::Attack()
{
	CBaseWeaponContext *context = m_pWeaponContext.get();
	context->m_flNextPrimaryAttack = context->m_flTimeWeaponIdle = 0.1f;	// the attack ends a moment after the button is released
	if( m_missed )
		return;

	m_pPlayer->m_iWeaponVolume = GRAPPLE_VOLUME;
	if( !m_active )
	{
		m_active = TRUE;
		m_wasStuck = false;
		m_shootTime = gpGlobals->time + ( g_pGameRules->IsMultiplayer() ? 0.01f : 0.35f );
		context->SendWeaponAnim( BGRAPPLE_FIRE );
		m_pPlayer->EmitSoundScript( "Grapple.Fire" );
	}
	else if( m_shootTime > 0.0f )
	{
		if( gpGlobals->time >= m_shootTime )
			Shoot();
	}
	else if( CGrappleTip *tip = static_cast<CGrappleTip *>( (CBaseEntity *)m_hTip ))
	{
		if( tip->m_touched )
			Pull();
	}
	else
	{
		// after loading a saved game, or the target took it along
		Release();
		m_missed = true;
	}
	context->m_flNextPrimaryAttack = 0.0f;
}

void CGrapple::Shoot()
{
	m_shootTime = 0.0f;
	m_pWeaponContext->SendWeaponAnim( BGRAPPLE_FIREWAITING );
	m_pPlayer->EmitSoundScript( "Grapple.Pull" );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector eyes = m_pPlayer->GetGunPosition(), forward = gpGlobals->v_forward;
	Vector origin = eyes + forward * 16.0f + gpGlobals->v_right * 8.0f - gpGlobals->v_up * 8.0f;

	TraceResult tr;
	UTIL_TraceLine( eyes, origin, dont_ignore_monsters, m_pPlayer->edict(), &tr );
	if( tr.flFraction < 1.0f )
		origin = eyes;
	UTIL_TraceLine( eyes, eyes + forward * 8192.0f, dont_ignore_monsters, m_pPlayer->edict(), &tr );
	Vector direction = ( tr.vecEndPos - origin ).Normalize();
	if( DotProduct( direction, forward ) < 0.7f )
		direction = forward;

	CGrappleTip *tip = GetClassPtr( (CGrappleTip *)NULL );
	UTIL_SetOrigin( tip, origin );
	tip->SetAbsAngles( UTIL_VecToAngles( direction ));
	tip->pev->owner = m_pPlayer->edict();
	tip->Spawn();
	m_hTip = tip;

	CBeam *beam = CBeam::BeamCreate( SPRITE_TONGUE, 16 );
	beam->EntsInit( tip->entindex(), m_pPlayer->entindex( ));
	beam->SetFlags( BEAM_FSOLID );
	beam->SetBrightness( 100 );
	beam->SetEndAttachment( 1 );
	SetBits( beam->pev->spawnflags, SF_BEAM_TEMPORARY );
	m_hBeam = beam;
	m_biteTime = gpGlobals->time;
}

void CGrapple::Pull()
{
	CGrappleTip *tip = static_cast<CGrappleTip *>( (CBaseEntity *)m_hTip );
	CBaseEntity *target = tip->m_hTarget;
	if( !target || tip->m_size == GRAPPLE_NOT_A_TARGET )
	{
		Release();
		m_missed = true;
		return;
	}

	if( !m_wasStuck )
	{
		m_wasStuck = true;
		m_pWeaponContext->SendWeaponAnim( BGRAPPLE_FIRETRAVEL );
		m_pPlayer->EmitSoundScript( "Grapple.Impact" );
	}

	if( tip->m_size != GRAPPLE_FIXED )
		UTIL_SetOrigin( tip, target->Center( ));

	// the lighter one moves
	CBaseEntity *moving = tip->m_size == GRAPPLE_SMALL ? target : m_pPlayer;
	const Vector goal = moving == m_pPlayer ? tip->GetAbsOrigin() : m_pPlayer->GetAbsOrigin();
	Vector velocity = moving->GetAbsVelocity() + goal - moving->GetAbsOrigin();
	if( velocity.Length() > PULL_SPEED )
		velocity = velocity.Normalize() * PULL_SPEED;
	if( moving == m_pPlayer )
	{
		if( m_pPlayer->pev->movetype == MOVETYPE_WALK )
			m_pPlayer->pev->movetype = MOVETYPE_FLY;
	}
	else
		ClearBits( moving->pev->flags, FL_ONGROUND );
	moving->SetAbsVelocity( velocity );

	if( tip->m_size != GRAPPLE_FIXED )
		Bite();
}

void CGrapple::Bite()
{
	if( m_biteTime + 0.5f > gpGlobals->time )
		return;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector start = m_pPlayer->GetGunPosition(), end = start + gpGlobals->v_forward * 16.0f;
	TraceResult tr;
	UTIL_TraceLine( start, end, dont_ignore_monsters, m_pPlayer->edict(), &tr );
	if( tr.flFraction >= 1.0f )
		UTIL_TraceHull( start, end, dont_ignore_monsters, head_hull, m_pPlayer->edict(), &tr );

	CBaseEntity *hit = tr.flFraction < 1.0f ? CBaseEntity::Instance( tr.pHit ) : NULL;
	if( !hit || Grapple_SizeOf( hit ) == GRAPPLE_NOT_A_TARGET )
		return;

	m_biteTime = gpGlobals->time;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	m_pPlayer->EmitSoundScript( "Grapple.Bite" );
	const float damage = SkillValue( "plr_grapple" ) * ( g_pGameRules->IsMultiplayer() ? 2.0f : 1.0f );
	ClearMultiDamage();
	hit->TraceAttack( m_pPlayer->pev, damage, gpGlobals->v_forward, &tr, DMG_CLUB );
	ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
}

void CGrapple::Release()
{
	if( !m_active )
		return;

	m_active = FALSE;
	m_shootTime = 0.0f;
	RemoveTongue();
	m_pPlayer->StopSoundScript( "Grapple.Pull" );
	m_pPlayer->EmitSoundScript( "Grapple.Release" );
	m_pWeaponContext->SendWeaponAnim( BGRAPPLE_FIRERELEASE );
	m_pWeaponContext->m_flTimeWeaponIdle = 0.9f;

	if( m_pPlayer->pev->movetype == MOVETYPE_FLY )
		m_pPlayer->pev->movetype = MOVETYPE_WALK;
}
