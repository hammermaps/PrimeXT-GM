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
// Allied specialists of Opposing Force: both carry a pistol, one a cutting torch, the other one medicine
#include "ally_grunt.h"
#include "beam.h"
#include "entity_sounds.h"
#include "game_features.h"
#include "scripted_sequence.h"
#include "skill_values.h"
#include "studio.h"
#include "visuals.h"
#include "entity_templates.h"

constexpr float PISTOL_DISTANCE = 1024.0f;
constexpr int CLIP_EAGLE = 7, CLIP_HANDGUN = 17;

static const sound_script_default_t SOUND_EAGLE = { "NPC.DesertEagle", CHAN_WEAPON, { "weapons/desert_eagle_fire.wav" }, { 1.0f, 1.15f } };
static const sound_script_default_t SOUND_RELOAD_EAGLE = { "NPC.ReloadDesertEagle", CHAN_WEAPON, { "weapons/desert_eagle_reload.wav" } };
static const sound_script_default_t SOUND_HANDGUN = { "NPC.Handgun", CHAN_WEAPON, { "weapons/pl_gun3.wav" }, { 1.0f, 1.15f } };

class CAllySpecialist : public CAllyGrunt
{
	DECLARE_CLASS( CAllySpecialist, CAllyGrunt );
public:
	void Shoot( void ) override;

	DECLARE_DATADESC();

protected:
	enum { PISTOL_NONE, PISTOL_EAGLE, PISTOL_HANDGUN };

	const char *GunToDrop( void ) override { return m_iPistol == PISTOL_EAGLE ? "weapon_eagle" : "weapon_9mmhandgun"; }
	bool CanShootOnRope( void ) override { return false; }
	void TakePistol( int pistol, bool grenades );	// the weapons of the map have other numbers than those of the grunt

	int	m_iPistol;
};

BEGIN_DATADESC( CAllySpecialist )
	DEFINE_FIELD( m_iPistol, FIELD_INTEGER ),
END_DATADESC()

void CAllySpecialist::TakePistol( int pistol, bool grenades )
{
	RemoveAllWeapons();
	if( pistol != PISTOL_NONE )
		AddWeapon( HGRUNT_9MMAR );
	if( grenades )
		AddWeapon( HGRUNT_HANDGRENADE );
	m_iPistol = pistol;
	m_cClipSize = m_cAmmoLoaded = pistol == PISTOL_EAGLE ? CLIP_EAGLE : pistol == PISTOL_HANDGUN ? CLIP_HANDGUN : 0;
}

void CAllySpecialist::Shoot( void )
{
	if( m_iPistol == PISTOL_EAGLE )
		FireShot( { 1, VECTOR_CONE_2DEGREES, PISTOL_DISTANCE, BULLET_PLAYER_357, 4, (int)GetSkillValue( "357_bullet" ), 0, 0 } );
	else
		FireShot( { 1, VECTOR_CONE_2DEGREES, PISTOL_DISTANCE, BULLET_MONSTER_9MM, 4, 0, m_iBrassShell, TE_BOUNCE_SHELL } );
}

//=========================================================
// Torch - the flame is switched by the animations, the tank on the back explodes
//=========================================================
class CAllyTorch : public CAllySpecialist
{
	DECLARE_CLASS( CAllyTorch, CAllySpecialist );
public:
	void Activate( void ) override;
	void UpdateOnRemove( void ) override;
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void PrescheduleThink( void ) override;
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType ) override;
	void Killed( entvars_t *pevAttacker, int iGib ) override;

	DECLARE_DATADESC();

protected:
	const char *DefaultModel( void ) override { return "models/hgrunt_torch.mdl"; }
	float DefaultHealth( void ) override { return GetSkillValue( "torch_ally_health" ); }
	float GrenadeSpeed( void ) override { return GetSkillValue( "torch_ally_gspeed" ); }
	float KickDamage( void ) override { return GetSkillValue( "torch_ally_kick" ); }
	void Equip( void ) override;
	void PrecacheGuns( void ) override;
	const char *SoundName( Sound sound ) override;
	const char *VoiceSound( int sound ) override;
	int VoicePitch( void ) override { return 95; }
	bool HasGun( void ) override { return pev->body == BODY_EAGLE && m_iPistol != PISTOL_NONE; }
	void HideGun( void ) override { pev->body = BODY_NOTHING; }

private:
	enum { BODY_EAGLE, BODY_TORCH, BODY_NOTHING };
	enum { WEAPON_OF_EAGLE = 1, WEAPON_OF_TORCH, WEAPON_OF_GRENADE };
	enum { AE_SHOW_GUN = 17, AE_SHOW_TORCH, AE_HIDE_TORCH, AE_FLAME_ON, AE_FLAME_OFF };

	void LightFlame( bool sparks );
	void UpdateFlame( void );
	void PutOutFlame( void );
	void ExplodeTank( void );

	EHANDLE	m_hFlame;	// don't save, is created again
	bool	m_bFlame;
	bool	m_bTankHit;
	Vector	m_vecTankHit;
};

LINK_ENTITY_TO_CLASS( monster_human_torch_ally, CAllyTorch );

BEGIN_DATADESC( CAllyTorch )
	DEFINE_FIELD( m_bFlame, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bTankHit, FIELD_BOOLEAN ),
END_DATADESC()

static const visual_default_t VISUAL_FLAME = visual_default_t( "TorchGrunt.Beam" ).Model( "sprites/xbeam3.spr" ).Color( 0, 0, 255 ).Alpha( 255 )
	.Beam( 5, 0, 20 ).BeamFlags( BEAM_FSHADEIN );
static const visual_default_t VISUAL_FLAME_LIGHT = visual_default_t( "TorchGrunt.DynLight" ).Color( 251, 68, 36 ).Life( 0.15f ).Radius( { 40, 120 } );

void CAllyTorch::PrecacheGuns( void )
{
	PrecacheSoundScript( SoundName( SOUND_OF_BURST ), SOUND_EAGLE );
	PrecacheSoundScript( SoundName( SOUND_OF_RELOAD ), SOUND_RELOAD_EAGLE );
	PRECACHE_SOUND( "fgrunt/torch_light.wav" );	// of the model
	PRECACHE_SOUND( "fgrunt/torch_cut_loop.wav" );
	PrecacheVisual( VISUAL_FLAME );
	PrecacheVisual( VISUAL_FLAME_LIGHT );
}

const char *CAllyTorch::SoundName( Sound sound )
{
	return sound == SOUND_OF_RELOAD ? "TorchGrunt.ReloadDesertEagle" : "TorchGrunt.DesertEagle";
}

const char *CAllyTorch::VoiceSound( int sound )
{
	static const char *const names[] = { "TorchGrunt.Pain", "TorchGrunt.Die", "TorchGrunt.CallMedic" };
	return names[sound];
}

void CAllyTorch::Equip( void )
{
	const bool eagle = !m_bHaveWeapons || HasWeapon( WEAPON_OF_EAGLE );
	const bool torch = HasWeapon( WEAPON_OF_TORCH ), grenades = m_bHaveWeapons && HasWeapon( WEAPON_OF_GRENADE );
	TakePistol( eagle ? PISTOL_EAGLE : PISTOL_NONE, grenades );
	pev->body = eagle ? BODY_EAGLE : torch ? BODY_TORCH : BODY_NOTHING;
}

void CAllyTorch::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case AE_SHOW_GUN:
		pev->body = m_iPistol != PISTOL_NONE ? BODY_EAGLE : BODY_TORCH;
		break;
	case AE_SHOW_TORCH:
		pev->body = BODY_TORCH;
		break;
	case AE_HIDE_TORCH:
		pev->body = BODY_NOTHING;
		break;
	case AE_FLAME_ON:
		LightFlame( true );
		break;
	case AE_FLAME_OFF:
		PutOutFlame();
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

void CAllyTorch::LightFlame( bool sparks )
{
	enum { ATTACHMENT_TIP = 3, ATTACHMENT_NOZZLE = 4 };	// numbers of the client start at 1

	PutOutFlame();
	m_bFlame = true;
	CBeam *beam = CreateBeamFromVisual( GetVisual( VISUAL_FLAME ));
	if( !beam )
		return;
	beam->EntsInit( entindex(), entindex( ));
	beam->SetStartAttachment( ATTACHMENT_NOZZLE );
	beam->SetEndAttachment( ATTACHMENT_TIP );
	SetBits( beam->pev->spawnflags, SF_BEAM_TEMPORARY );
	m_hFlame = beam;
	if( sparks )
	{
		Vector position, angles;
		GetAttachment( ATTACHMENT_TIP - 1, position, angles );
		UTIL_Sparks( position );
	}
}

void CAllyTorch::PutOutFlame( void )
{
	m_bFlame = false;
	if( m_hFlame != NULL )
		UTIL_Remove( m_hFlame );
	m_hFlame = NULL;
}

void CAllyTorch::UpdateFlame( void )
{
	extern void StreakSplash( const Vector &origin, const Vector &direction, int color, int count, int speed, int velocityRange );
	constexpr float REACH = 5.0f;
	constexpr int SPARK_COLOR = 10;

	if( m_hFlame == NULL )
		return;

	Vector start, end, angles;
	GetAttachment( 2, start, angles );
	GetAttachment( 3, end, angles );

	TraceResult tr;
	UTIL_TraceLine( start, start + ( end - start ).Normalize() * REACH, ignore_monsters, edict(), &tr );
	if( tr.flFraction != 1.0f )
	{
		UTIL_Sparks( tr.vecEndPos );
		UTIL_DecalTrace( &tr, "{shot1" );
		StreakSplash( tr.vecEndPos, tr.vecPlaneNormal, SPARK_COLOR, 30, 25, 50 );
	}
	if( const visual_t *visual = GetVisual( VISUAL_FLAME ))
	{
		const float brightness = Visual_Pick( visual->alpha );
		m_hFlame->pev->renderamt = RANDOM_FLOAT( brightness * 0.75f, brightness );
	}
	SendVisualLight( end, GetVisual( VISUAL_FLAME_LIGHT ));
}

void CAllyTorch::Activate( void )
{
	BaseClass::Activate();
	if( m_bFlame && m_hFlame == NULL )
		LightFlame( false );
}

void CAllyTorch::UpdateOnRemove( void )
{
	PutOutFlame();
	BaseClass::UpdateOnRemove();
}

void CAllyTorch::PrescheduleThink( void )
{
	if( m_bFlame )
		UpdateFlame();
	BaseClass::PrescheduleThink();
}

void CAllyTorch::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	constexpr int HITGROUP_TANK = 8;
	if( ptr->iHitgroup == HITGROUP_TANK && FBitSet( bitsDamageType, DMG_BULLET|DMG_SLASH|DMG_BLAST|DMG_CLUB ) && IsAlive( ))
	{
		// Explodes when the damage arrives. Other shots of the same salvo are still being collected.
		UTIL_Ricochet( ptr->vecEndPos, 1.0f );
		m_bTankHit = true;
		m_vecTankHit = ptr->vecEndPos;
		flDamage = pev->health + 1.0f;
		bitsDamageType = ( bitsDamageType & ~DMG_NEVERGIB )|DMG_BLAST|DMG_ALWAYSGIB;
	}
	BaseClass::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

void CAllyTorch::Killed( entvars_t *pevAttacker, int iGib )
{
	PutOutFlame();
	if( m_bTankHit )
	{
		m_bTankHit = false;
		iGib = GIB_ALWAYS;
		ExplodeTank();
	}
	BaseClass::Killed( pevAttacker, iGib );
}

void CAllyTorch::ExplodeTank( void )
{
	constexpr float RADIUS = 125.0f, MAX_DAMAGE = 75.0f;

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, m_vecTankHit );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( m_vecTankHit.x );
		WRITE_COORD( m_vecTankHit.y );
		WRITE_COORD( m_vecTankHit.z );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( 15 );	// scale * 10
		WRITE_BYTE( 15 );	// framerate
		WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();
	Create( "spark_shower", m_vecTankHit, Vector( 0.0f, 0.0f, 1.0f ));

	pev->takedamage = DAMAGE_NO;	// it is dead already
	::RadiusDamage( GetAbsOrigin(), pev, pev, Q_min( pev->max_health, MAX_DAMAGE ), RADIUS, CLASS_NONE, DMG_BLAST );
}

//=========================================================
// Medic - heals the player it follows and wounded friends who call it
//=========================================================
class CAllyMedic : public CAllySpecialist
{
	DECLARE_CLASS( CAllyMedic, CAllySpecialist );
public:
	void Precache( void ) override;
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	void ScheduleChange( void ) override;
	void SetAnswerQuestion( CTalkMonster *pSpeaker ) override;
	float NativeResource( void ) override { return Q_max( m_flMedicine, 0.0f ); }
	void SpendNativeResource( float amount ) override { m_flMedicine -= amount; }
	bool ReadyToHeal( void ) override;
	void StartHealing( CBaseEntity *pPatient ) override;

	CUSTOM_SCHEDULES;
	DECLARE_DATADESC();

protected:
	const char *DefaultModel( void ) override { return "models/hgrunt_medic.mdl"; }
	float DefaultHealth( void ) override { return GetSkillValue( "medic_ally_health" ); }
	float GrenadeSpeed( void ) override { return GetSkillValue( "medic_ally_gspeed" ); }
	float KickDamage( void ) override { return GetSkillValue( "medic_ally_kick" ); }
	void Equip( void ) override;
	void PrecacheGuns( void ) override;
	const char *SoundName( Sound sound ) override;
	const char *VoiceSound( int sound ) override;
	int VoicePitch( void ) override { return m_iHead == HEAD_BLACK ? 100 : 105; }
	bool HasGun( void ) override { return GetBodygroup( GunGroup( )) == GUN_EAGLE || GetBodygroup( GunGroup( )) == GUN_HANDGUN; }
	void HideGun( void ) override { ShowInHand( GUN_NOTHING ); }
	void DropGuns( bool gibbed ) override;
	Schedule_t *PeacefulSchedule( void ) override;

private:
	enum { HEAD_WHITE, HEAD_BLACK };
	enum { GUN_EAGLE, GUN_HANDGUN, GUN_NEEDLE, GUN_NOTHING };
	enum { WEAPON_OF_EAGLE = 1, WEAPON_OF_HANDGUN, WEAPON_OF_NEEDLE, WEAPON_OF_GRENADE };
	enum { AE_HIDE_GUN = 15, AE_SHOW_NEEDLE, AE_HIDE_NEEDLE, AE_SHOW_GUN };

	int GunGroup( void );	// the last one, the head is before it
	void ShowInHand( int gun ) { SetBodygroup( GunGroup(), gun ); }
	void ShowGun( void ) { ShowInHand( m_iPistol == PISTOL_EAGLE ? GUN_EAGLE : m_iPistol == PISTOL_HANDGUN ? GUN_HANDGUN : GUN_NEEDLE ); }

	bool CanTreat( CBaseEntity *patient );
	bool GiveMedicine( void );
	void EndHealing( void );

	float	m_flMedicine;		// health that is left
	float	m_flNextHealing;
	EHANDLE	m_hLeader;		// the player it follows, while it heals somebody else
	bool	m_bHealing;		// in its schedule
	bool	m_bSaidEmpty;
};

LINK_ENTITY_TO_CLASS( monster_human_medic_ally, CAllyMedic );

BEGIN_DATADESC( CAllyMedic )
	DEFINE_FIELD( m_flMedicine, FIELD_FLOAT ),
	DEFINE_FIELD( m_flNextHealing, FIELD_TIME ),
	DEFINE_FIELD( m_hLeader, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bHealing, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bSaidEmpty, FIELD_BOOLEAN ),
END_DATADESC()

static const sound_script_default_t SOUND_HEAL = { "MedicGrunt.Heal", CHAN_WEAPON, { "fgrunt/medic_give_shot.wav" } };

enum
{
	TASK_MEDIC_ANNOUNCE = LAST_GRUNT_TASK + 1,
	TASK_MEDIC_HEAL,
};

static Task_t tlMedicHeal[] =
{
	{ TASK_MOVE_TO_TARGET_RANGE,		50.0f },
	{ TASK_FACE_TARGET,			0.0f },
	{ TASK_MEDIC_ANNOUNCE,			0.0f },
	{ TASK_PLAY_SEQUENCE_FACE_TARGET,	(float)ACT_ARM },
	{ TASK_MEDIC_HEAL,			100.0f },	// reach
	{ TASK_PLAY_SEQUENCE_FACE_TARGET,	(float)ACT_DISARM },
};

static Schedule_t slMedicHeal[] =
{
	{
		tlMedicHeal,
		ARRAYSIZE( tlMedicHeal ),
		bits_COND_LIGHT_DAMAGE|bits_COND_HEAVY_DAMAGE|bits_COND_HEAR_SOUND|bits_COND_NEW_ENEMY,
		bits_SOUND_DANGER,
		"MedicHeal"
	},
};

DEFINE_CUSTOM_SCHEDULES( CAllyMedic )
{
	slMedicHeal,
};

IMPLEMENT_CUSTOM_SCHEDULES( CAllyMedic, CAllySpecialist );

void CAllyMedic::Precache( void )
{
	BaseClass::Precache();
	PRECACHE_SOUND( "fgrunt/medical.wav" );
}

void CAllyMedic::PrecacheGuns( void )
{
	PrecacheSoundScript( "MedicGrunt.DesertEagle", SOUND_EAGLE );
	PrecacheSoundScript( "MedicGrunt.ReloadDesertEagle", SOUND_RELOAD_EAGLE );
	PrecacheSoundScript( "MedicGrunt.Handgun", SOUND_HANDGUN );
	PrecacheSoundScript( "MedicGrunt.Reload", SOUND_NPC_RELOAD );
	PrecacheSoundScript( SOUND_HEAL );
}

const char *CAllyMedic::SoundName( Sound sound )
{
	if( sound == SOUND_OF_RELOAD )
		return m_iPistol == PISTOL_EAGLE ? "MedicGrunt.ReloadDesertEagle" : "MedicGrunt.Reload";
	return m_iPistol == PISTOL_EAGLE ? "MedicGrunt.DesertEagle" : "MedicGrunt.Handgun";
}

const char *CAllyMedic::VoiceSound( int sound )
{
	static const char *const names[] = { "MedicGrunt.Pain", "MedicGrunt.Die", "MedicGrunt.CallMedic" };
	return names[sound];
}

int CAllyMedic::GunGroup( void )
{
	const studiohdr_t *header = (const studiohdr_t *)GET_MODEL_PTR( edict( ));
	return header ? Q_max( header->numbodyparts - 1, 0 ) : 0;
}

void CAllyMedic::Equip( void )
{
	const bool needleOnly = m_bHaveWeapons && !HasWeapon( WEAPON_OF_EAGLE ) && !HasWeapon( WEAPON_OF_HANDGUN );
	const bool eagle = !m_bHaveWeapons || HasWeapon( WEAPON_OF_EAGLE );
	TakePistol( eagle ? PISTOL_EAGLE : needleOnly ? PISTOL_NONE : PISTOL_HANDGUN, m_bHaveWeapons && HasWeapon( WEAPON_OF_GRENADE ));

	if( m_iHead < HEAD_WHITE || m_iHead > HEAD_BLACK )
		m_iHead = RANDOM_LONG( HEAD_WHITE, HEAD_BLACK );
	ShowGun();
	SetBodygroup( GunGroup() - 1, m_iHead );
	m_voicePitch = VoicePitch();
	m_flMedicine = GetSkillValue( "medic_ally_heal" );
}

void CAllyMedic::DropGuns( bool gibbed )
{
	const bool armed = HasGun() && !FBitSet( pev->spawnflags, SF_MONSTER_NO_WPN_DROP );
	BaseClass::DropGuns( gibbed );
	if( armed && g_features.medic_drop_healthkit && m_flMedicine >= GetSkillValue( "healthkit" ) )
	{
		m_flMedicine = 0.0f;
		DropItem( (char *)"item_healthkit", BodyTarget( GetAbsOrigin( )), GetAbsAngles( ));
	}
}

void CAllyMedic::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case AE_HIDE_GUN:
	case AE_HIDE_NEEDLE:
		ShowInHand( GUN_NOTHING );
		break;
	case AE_SHOW_NEEDLE:
		ShowInHand( GUN_NEEDLE );
		break;
	case AE_SHOW_GUN:
		ShowGun();
		break;
	default:
		BaseClass::HandleAnimEvent( pEvent );
		break;
	}
}

//=========================================================
// healing
//=========================================================
bool CAllyMedic::ReadyToHeal( void )
{
	return IsAlive() && pev->deadflag == DEAD_NO && m_flMedicine > 0.0f && !m_bHealing && gpGlobals->time >= m_flNextHealing
		&& m_hEnemy == NULL && !m_pCine && ( m_MonsterState == MONSTERSTATE_IDLE || m_MonsterState == MONSTERSTATE_ALERT )
		&& ( m_hTargetEnt == NULL || m_hTargetEnt->IsPlayer( ));
}

void CAllyMedic::StartHealing( CBaseEntity *pPatient )
{
	if( IsFollowing( ))
		m_hLeader = m_hTargetEnt;
	m_hTargetEnt = pPatient;
	ClearConditions( bits_COND_CLIENT_PUSH );
	ClearSchedule();
}

bool CAllyMedic::CanTreat( CBaseEntity *patient )
{
	return patient && patient->IsAlive() && patient->pev->deadflag == DEAD_NO && patient->pev->health < patient->pev->max_health && IRelationship( patient ) <= R_NO;
}

Schedule_t *CAllyMedic::PeacefulSchedule( void )
{
	constexpr float NOTICES_WOUNDS = 128.0f, WOUNDED = 0.75f;
	if( m_hTargetEnt == NULL || m_pCine || !CanTreat( m_hTargetEnt ))
	{
		if( m_hTargetEnt != NULL && !m_hTargetEnt->IsPlayer( ))
			EndHealing();
		return NULL;
	}

	if( m_hTargetEnt->IsPlayer( ))
	{
		if( gpGlobals->time < m_flNextHealing || TargetDistance() > NOTICES_WOUNDS || m_hTargetEnt->pev->health > m_hTargetEnt->pev->max_health * WOUNDED )
			return NULL;
		if( m_flMedicine <= 0.0f )
		{
			if( !m_bSaidEmpty && !IsTalking( ))
			{
				m_bSaidEmpty = true;
				m_hTalkTarget = m_hTargetEnt;
				PlaySentence( "MG_NOTHEAL", 2.0f, VOL_NORM, ATTN_IDLE );
			}
			return NULL;
		}
	}
	m_bHealing = true;
	return slMedicHeal;
}

// is called when a schedule is over, for whatever reason
void CAllyMedic::ScheduleChange( void )
{
	if( m_bHealing )
		EndHealing();
	BaseClass::ScheduleChange();
}

void CAllyMedic::EndHealing( void )
{
	constexpr float PAUSE = 3.0f;	// also if the patient could not be reached

	m_bHealing = false;
	m_flNextHealing = gpGlobals->time + PAUSE;
	if( m_hTargetEnt == NULL || !m_hTargetEnt->IsPlayer( ))
	{
		m_hTargetEnt = m_hLeader != NULL && m_hLeader->IsAlive() ? (CBaseEntity *)m_hLeader : NULL;
		if( m_movementGoal == MOVEGOAL_TARGETENT )
			RouteClear();
	}
	m_hLeader = NULL;
	if( IsAlive() && !HasGun( ))
		ShowGun();
}

void CAllyMedic::SetAnswerQuestion( CTalkMonster *pSpeaker )
{
	if( !m_bHealing )
		BaseClass::SetAnswerQuestion( pSpeaker );
}

bool CAllyMedic::GiveMedicine( void )
{
	constexpr float DOSE = 10.0f;
	CBaseEntity *patient = m_hTargetEnt;
	if( m_flMedicine <= 0.0f || !CanTreat( patient ))
		return false;

	const float dose = Q_min( Q_min( DOSE, m_flMedicine ), patient->pev->max_health - patient->pev->health );
	patient->TakeHealth( dose, DMG_GENERIC );
	m_flMedicine -= dose;
	return true;
}

void CAllyMedic::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_MEDIC_ANNOUNCE:
		m_hTalkTarget = m_hTargetEnt;
		if( !IsTalking( ))
			PlaySentence( "MG_HEAL", 2.0f, VOL_NORM, ATTN_IDLE );
		TaskComplete();
		break;

	case TASK_MEDIC_HEAL:
		m_iTaskStatus = TASKSTATUS_RUNNING;
		if( TargetDistance() <= pTask->flData && GiveMedicine( ))
		{
			EmitSoundScript( SOUND_HEAL.name );
			m_IdealActivity = ACT_MELEE_ATTACK2;
		}
		else TaskComplete();
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

void CAllyMedic::RunTask( Task_t *pTask )
{
	if( pTask->iTask != TASK_MEDIC_HEAL )
	{
		BaseClass::RunTask( pTask );
		return;
	}

	if( m_hTargetEnt == NULL || TargetDistance() > pTask->flData )
	{
		TaskComplete();
		return;
	}
	MakeIdealYaw( m_hTargetEnt->GetAbsOrigin( ));
	ChangeYaw( pev->yaw_speed );
	if( !m_fSequenceFinished )
		return;
	if( GiveMedicine( ))
	{
		EmitSoundScript( SOUND_HEAL.name );
		m_Activity = ACT_RESET;		// once more
	}
	else TaskComplete();
}
