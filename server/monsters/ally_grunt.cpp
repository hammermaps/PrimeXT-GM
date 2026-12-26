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
#include "ally_grunt.h"
#include "defaultai.h"
#include "entity_sounds.h"
#include "key_reader.h"
#include "player.h"
#include "scripted_sequence.h"
#include "skill_values.h"
#include "entity_templates.h"

enum { GROUP_HEAD = 1, GROUP_TORSO, GROUP_GUN };
enum { HEAD_MASK, HEAD_BERET, HEAD_SHOTGUNNER, HEAD_GUNNER, HEAD_GUNNER_BLACK, HEAD_POLICE, HEAD_MAJOR, HEAD_BERET_BLACK, HEAD_COUNT };
enum { TORSO_PACK, TORSO_M249, TORSO_FLAT, TORSO_SHOTGUN };
enum { GUN_OF_9MMAR, GUN_OF_SHOTGUN, GUN_OF_M249, GUN_OF_NONE };

constexpr int CLIP_9MMAR = 36, CLIP_SHOTGUN = 8, CLIP_M249 = 36;

// orders of the guard, they fit everybody who follows the player
extern Schedule_t slBaFollow[], slBaFaceTarget[], slIdleBaStand[];
extern Schedule_t slGruntTakeCover[], slGruntGrenadeCover[];

static int g_fAllyQuestion;	// sentence that waits for the answer of another ally

LINK_ENTITY_TO_CLASS( monster_human_grunt_ally, CAllyGrunt );

BEGIN_DATADESC( CAllyGrunt )
	DEFINE_KEYFIELD( m_iHead, FIELD_INTEGER, "head" ),
END_DATADESC()

DEFINE_CUSTOM_SCHEDULES( CAllyGrunt )
{
	slBaFollow,
	slBaFaceTarget,
	slIdleBaStand,
};

IMPLEMENT_CUSTOM_SCHEDULES( CAllyGrunt, CHGrunt );

static const sound_script_default_t SOUND_PAIN = { "HGruntAlly.Pain", CHAN_VOICE,
	{ "fgrunt/gr_pain1.wav", "fgrunt/gr_pain2.wav", "fgrunt/gr_pain3.wav", "fgrunt/gr_pain4.wav", "fgrunt/gr_pain5.wav", "fgrunt/gr_pain6.wav" } };
static const sound_script_default_t SOUND_DIE = { "HGruntAlly.Die", CHAN_VOICE,
	{ "fgrunt/death1.wav", "fgrunt/death2.wav", "fgrunt/death3.wav", "fgrunt/death4.wav", "fgrunt/death5.wav", "fgrunt/death6.wav" } };
static const sound_script_default_t SOUND_CALL_MEDIC = { "HGruntAlly.CallMedic", CHAN_VOICE, { "fgrunt/medic.wav" } };
static const sound_script_default_t SOUND_M249 = { "NPC.M249", CHAN_WEAPON,
	{ "weapons/saw_fire1.wav", "weapons/saw_fire2.wav", "weapons/saw_fire3.wav" }, { 0.94f, 1.09f } };
static const sound_script_default_t SOUND_RELOAD_M249 = { "HGruntAlly.ReloadM249", CHAN_WEAPON, { "weapons/saw_reload.wav" } };

float CAllyGrunt::DefaultHealth( void ) { return GetSkillValue( "hgrunt_ally_health" ); }
float CAllyGrunt::GrenadeSpeed( void ) { return GetSkillValue( "hgrunt_ally_gspeed" ); }
float CAllyGrunt::KickDamage( void ) { return GetSkillValue( "hgrunt_ally_kick" ); }
int &CAllyGrunt::Question( void ) { return g_fAllyQuestion; }

const char *CAllyGrunt::VoiceSound( int sound )
{
	static const char *const names[] = { "HGruntAlly.Pain", "HGruntAlly.Die", "HGruntAlly.CallMedic" };
	return names[sound];
}

const char *CAllyGrunt::SoundName( Sound sound )
{
	if( sound == SOUND_OF_RELOAD && HasWeapon( FGRUNT_M249 ))
		return SOUND_RELOAD_M249.name;
	static const char *const names[] = { "HGruntAlly.Reload", "HGruntAlly.9MM", "HGruntAlly.GrenadeLaunch", "HGruntAlly.Shotgun" };
	return names[sound];
}

void CAllyGrunt::PrecacheSounds( void )
{
	PrecacheSoundScript( VoiceSound( VOICE_PAIN ), SOUND_PAIN );
	PrecacheSoundScript( VoiceSound( VOICE_DIE ), SOUND_DIE );
	PrecacheSoundScript( VoiceSound( VOICE_MEDIC ), SOUND_CALL_MEDIC );
	PrecacheGuns();
}

void CAllyGrunt::PrecacheGuns( void )
{
	PrecacheSoundScript( "HGruntAlly.Reload", SOUND_NPC_RELOAD );
	PrecacheSoundScript( "HGruntAlly.9MM", SOUND_NPC_9MM );
	PrecacheSoundScript( "HGruntAlly.GrenadeLaunch", SOUND_NPC_GRENADE_LAUNCH );
	PrecacheSoundScript( "HGruntAlly.Shotgun", SOUND_NPC_SHOTGUN );
	PrecacheSoundScript( "HGruntAlly.M249", SOUND_M249 );
	PrecacheSoundScript( SOUND_RELOAD_M249 );
	m_iBulletShell = PRECACHE_MODEL( "models/saw_shell.mdl" );
	m_iBulletLink = PRECACHE_MODEL( "models/saw_link.mdl" );
}

void CAllyGrunt::Precache( void )
{
	BaseClass::Precache();
	TalkInit();
	CTalkMonster::Precache();
	m_voicePitch = VoicePitch();
}

int CAllyGrunt::VoicePitch( void )
{
	return m_iHead == HEAD_SHOTGUNNER || m_iHead == HEAD_GUNNER_BLACK || m_iHead == HEAD_BERET_BLACK ? 98 : 100;
}

const char *CAllyGrunt::SpeechGroup( const char *name )
{
	static char group[64];
	Q_snprintf( group, sizeof( group ), "%s_%s", FStringNull( m_iszSpeakAs ) ? "FG" : STRING( m_iszSpeakAs ), name );
	return group;
}

void CAllyGrunt::TalkInit( void )
{
	CTalkMonster::TalkInit();
	g_fAllyQuestion = 0;
	if( !FStringNull( m_iszSpeakAs ))
		return;

	m_szGrp[TLK_ANSWER] = "FG_ANSWER";
	m_szGrp[TLK_QUESTION] = "FG_QUESTION";
	m_szGrp[TLK_IDLE] = "FG_IDLE";
	m_szGrp[TLK_STARE] = "FG_STARE";
	m_szGrp[TLK_USE] = FBitSet( pev->spawnflags, SF_MONSTER_PREDISASTER ) ? "FG_PFOLLOW" : "FG_OK";
	m_szGrp[TLK_UNUSE] = FBitSet( pev->spawnflags, SF_MONSTER_PREDISASTER ) ? "FG_PWAIT" : "FG_WAIT";
	m_szGrp[TLK_DECLINE] = "FG_POK";
	m_szGrp[TLK_STOP] = "FG_STOP";
	m_szGrp[TLK_NOSHOOT] = "FG_SCARED";
	m_szGrp[TLK_HELLO] = "FG_HELLO";
	m_szGrp[TLK_PLHURT1] = m_szGrp[TLK_PLHURT2] = m_szGrp[TLK_PLHURT3] = "FG_CURE";
	m_szGrp[TLK_PHELLO] = m_szGrp[TLK_PIDLE] = NULL;
	m_szGrp[TLK_PQUESTION] = "FG_PQUEST";
	m_szGrp[TLK_SMELL] = "FG_SMELL";
	m_szGrp[TLK_WOUND] = "FG_WOUND";
	m_szGrp[TLK_MORTAL] = "FG_MORTAL";
}

// in the order of HGRUNT_SENT_*
const char *CAllyGrunt::SentenceGroup( int sentence )
{
	static const char *const groups[] =
	{
		"GREN", "ALERT", "MONSTER", "COVER", "THROW", "CHARGE", "TAUNT", "CHECK", "QUEST", "IDLE", "CLEAR", "ANSWER",
	};
	return SpeechGroup( groups[sentence] );
}

void CAllyGrunt::DeclineFollowing( void )
{
	PlaySentence( m_szGrp[TLK_DECLINE], 2.0f, VOL_NORM, ATTN_NORM );
}

void CAllyGrunt::PlayCallForMedic( void )
{
	Talk( 1.5f );
	EmitSoundScript( VoiceSound( VOICE_MEDIC ), GetVoice( ));
}

const char *CAllyGrunt::FriendName( int arrayNumber )
{
	static const char *const names[] = { "monster_human_grunt_ally", "monster_human_medic_ally", "monster_human_torch_ally" };
	return arrayNumber < ARRAYSIZE( names ) ? names[arrayNumber] : NULL;
}

void CAllyGrunt::KeyValue( KeyValueData *pkvd )
{
	if( !ReadKey( pkvd, "head", m_iHead ))
		BaseClass::KeyValue( pkvd );
}

void CAllyGrunt::Spawn( void )
{
	BaseClass::Spawn();
	if( !m_flCustomFieldOfView )
		m_flFieldOfView = VIEW_FIELD_WIDE;	// notices the player
	SetBits( m_afCapability, bits_CAP_HEAR );
	pev->view_ofs = Vector( 0.0f, 0.0f, 50.0f );
	SetUse( &CTalkMonster::FollowerUse );
}

void CAllyGrunt::Equip( void )
{
	int gun = GUN_OF_NONE, torso = TORSO_PACK, usualHead = HEAD_POLICE;
	if( HasWeapon( FGRUNT_M249 ))
	{
		gun = GUN_OF_M249;
		torso = TORSO_M249;
		usualHead = RANDOM_LONG( HEAD_GUNNER, HEAD_GUNNER_BLACK );
		m_cClipSize = CLIP_M249;
	}
	else if( HasWeapon( HGRUNT_SHOTGUN ))
	{
		gun = GUN_OF_SHOTGUN;
		torso = TORSO_SHOTGUN;
		usualHead = HEAD_SHOTGUNNER;
		m_cClipSize = CLIP_SHOTGUN;
	}
	else if( HasWeapon( HGRUNT_9MMAR ))
	{
		gun = GUN_OF_9MMAR;
		usualHead = HEAD_MASK;
		m_cClipSize = CLIP_9MMAR;
	}
	else m_cClipSize = 0;
	m_cAmmoLoaded = m_cClipSize;

	if( m_iHead < -1 )
	{
		m_iHead = RANDOM_LONG( 0, 5 );	// without the officers
		if( m_iHead == 5 )
			m_iHead = HEAD_BERET_BLACK;
	}
	else if( m_iHead == -1 )
		m_iHead = FBitSet( pev->spawnflags, SF_SQUADMONSTER_LEADER ) ? ( RANDOM_LONG( 0, 1 ) ? HEAD_BERET : HEAD_BERET_BLACK ) : usualHead;
	else if( m_iHead >= HEAD_COUNT )
		m_iHead = HEAD_MASK;

	SetBodygroup( GROUP_GUN, gun );
	SetBodygroup( GROUP_TORSO, torso );
	SetBodygroup( GROUP_HEAD, m_iHead );
	m_voicePitch = VoicePitch();
}

bool CAllyGrunt::HasGun( void ) { return GetBodygroup( GROUP_GUN ) != GUN_OF_NONE; }
void CAllyGrunt::HideGun( void ) { SetBodygroup( GROUP_GUN, GUN_OF_NONE ); }
bool CAllyGrunt::CanShoot( void ) { return HasWeapon( HGRUNT_9MMAR ) || HasWeapon( HGRUNT_SHOTGUN ) || HasWeapon( FGRUNT_M249 ); }
bool CAllyGrunt::CanShootOnRope( void ) { return HasWeapon( FGRUNT_M249 ) || ( HasWeapon( HGRUNT_9MMAR ) && !HasWeapon( HGRUNT_SHOTGUN )); }

const char *CAllyGrunt::GunToDrop( void )
{
	return HasWeapon( FGRUNT_M249 ) ? "weapon_m249" : BaseClass::GunToDrop();
}

const char *CAllyGrunt::ShootSequence( void )
{
	if( HasWeapon( FGRUNT_M249 ))
		return m_fStanding ? "standing_saw" : "crouching_saw";
	if( HasWeapon( HGRUNT_SHOTGUN ))
		return m_fStanding ? "standing_shotgun" : "crouching_shotgun";
	return m_fStanding ? "standing_mp5" : "crouching_mp5";
}

int CAllyGrunt::SequenceForActivity( Activity activity )
{
	int sequence = ACTIVITY_NOT_AVAILABLE;
	switch( activity )
	{
	case ACT_RELOAD:	// the model has the same activity for two weapons and none for the third
		sequence = LookupSequence( HasWeapon( FGRUNT_M249 ) ? "reload_saw" : HasWeapon( HGRUNT_SHOTGUN ) ? "reload_shotgun" : "reload_mp5" );
		break;
	case ACT_SIGNAL3:	// a guard moves his hands with it while he talks, a soldier orders the retreat
		return LookupActivity( ACT_IDLE );
	default: break;
	}
	return sequence > ACTIVITY_NOT_AVAILABLE ? sequence : BaseClass::SequenceForActivity( activity );
}

int CAllyGrunt::Classify( void )
{
	return m_iClass ? m_iClass : CLASS_PLAYER_ALLY_MILITARY;
}

int CAllyGrunt::IRelationship( CBaseEntity *pTarget )
{
	if( !m_iClass && FClassnameIs( pTarget->pev, "monster_male_assassin" ))
		return R_NM;
	return CTalkMonster::IRelationship( pTarget );
}

int CAllyGrunt::ISoundMask( void )
{
	return BaseClass::ISoundMask() | bits_SOUND_CARCASS | bits_SOUND_MEAT | bits_SOUND_GARBAGE;
}

//=========================================================
// damage
//=========================================================
void CAllyGrunt::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	constexpr int HITGROUP_HELMET = 11;
	constexpr float HELMET_ABSORBS = 20.0f;

	if(( ptr->iHitgroup == HITGROUP_CHEST || ptr->iHitgroup == HITGROUP_STOMACH ) && FBitSet( bitsDamageType, DMG_BULLET | DMG_SLASH | DMG_BLAST ))
		flDamage *= 0.5f;	// vest
	else if( ptr->iHitgroup == HITGROUP_HELMET )
	{
		if( FBitSet( bitsDamageType, DMG_BULLET | DMG_SLASH | DMG_BLAST | DMG_CLUB ))
		{
			flDamage -= HELMET_ABSORBS;
			if( flDamage <= 0.0f )
			{
				UTIL_Ricochet( ptr->vecEndPos, 1.0f );
				flDamage = 0.01f;
			}
		}
		ptr->iHitgroup = HITGROUP_HEAD;
	}
	CTalkMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CAllyGrunt::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	Forget( bits_MEMORY_INCOVER );
	const int result = CTalkMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
	if( !IsAlive() || pev->deadflag == DEAD_DYING || m_iPlayerReact )
		return result;
	if( m_MonsterState == MONSTERSTATE_PRONE || !pevAttacker || !FBitSet( pevAttacker->flags, FL_CLIENT ))
		return result;

	// It can be crossfire if there is an enemy.
	if( m_hEnemy == NULL && PlayerHitProvokes( pevAttacker ))
	{
		PlaySentence( SpeechGroup( "MAD" ), 4.0f, VOL_NORM, ATTN_NORM );
		Remember( bits_MEMORY_PROVOKED );
		StopFollowing( TRUE );
	}
	else if( m_hEnemy == NULL || !m_hEnemy->IsPlayer( ))
	{
		PlaySentence( SpeechGroup( "SHOT" ), 4.0f, VOL_NORM, ATTN_NORM );
		if( m_hEnemy == NULL )
			Remember( bits_MEMORY_SUSPICIOUS );
	}
	return result;
}

void CAllyGrunt::PainSound( void )
{
	if( gpGlobals->time <= m_flNextPainTime )
		return;
	m_flNextPainTime = gpGlobals->time + 1.0f;
	EmitSoundScript( VoiceSound( VOICE_PAIN ), GetVoice( ));
}

void CAllyGrunt::DeathSound( void )
{
	EmitSoundScript( VoiceSound( VOICE_DIE ), GetVoice( ));
}

void CAllyGrunt::IdleSound( void )
{
	if( InSquad( ))
		BaseClass::IdleSound();	// otherwise it only talks as a guard does
}

//=========================================================
// attacks
//=========================================================
bool CAllyGrunt::FriendNear( const Vector &position, float radius )
{
	for( CBaseEntity *entity = NULL; ( entity = UTIL_FindEntityInSphere( entity, position, radius )) != NULL; )
	{
		if( entity != this && FBitSet( entity->pev->flags, FL_CLIENT|FL_MONSTER ) && entity->IsAlive() && IRelationship( entity ) == R_AL )
			return true;
	}
	return false;
}

BOOL CAllyGrunt::NoFriendlyFire( void )
{
	if( !BaseClass::NoFriendlyFire( ))
		return FALSE;
	if( m_hEnemy == NULL )
		return TRUE;

	// the player and other friends don't belong to the squad
	TraceResult tr;
	const Vector start = GetGunPosition();
	UTIL_TraceHull( start, m_hEnemy->BodyTarget( start ), dont_ignore_monsters, head_hull, edict(), &tr );
	CBaseEntity *inTheWay = tr.pHit ? CBaseEntity::Instance( tr.pHit ) : NULL;
	return !inTheWay || inTheWay == m_hEnemy || !FBitSet( inTheWay->pev->flags, FL_CLIENT|FL_MONSTER ) || IRelationship( inTheWay ) != R_AL;
}

BOOL CAllyGrunt::CheckRangeAttack1( float flDot, float flDist )
{
	return CanShoot() && BaseClass::CheckRangeAttack1( flDot, flDist );
}

BOOL CAllyGrunt::CheckRangeAttack2( float flDot, float flDist )
{
	constexpr float GRENADE_DANGER = 256.0f;
	if( !BaseClass::CheckRangeAttack2( flDot, flDist ))
		return FALSE;
	if( !FriendNear( m_vecEnemyLKP, GRENADE_DANGER ))
		return TRUE;
	m_fThrowGrenade = FALSE;
	m_flNextGrenadeCheck = gpGlobals->time + 1.0f;
	return FALSE;
}

void CAllyGrunt::GrenadeThrown( bool launched )
{
	m_fThrowGrenade = FALSE;
	m_flNextGrenadeCheck = gpGlobals->time + SkillValue( launched ? "hgrunt_ally_gren_launch_delay" : "hgrunt_ally_gren_throw_delay" );
}

void CAllyGrunt::CheckAmmo( void )
{
	if( m_cClipSize > 0 )
		BaseClass::CheckAmmo();
}

CBaseEntity *CAllyGrunt::Kick( void )
{
	CBaseEntity *target = BaseClass::Kick();
	return target && FBitSet( target->pev->flags, FL_CLIENT|FL_MONSTER ) && IRelationship( target ) == R_AL ? NULL : target;
}

void CAllyGrunt::Shoot( void )
{
	if( HasWeapon( FGRUNT_M249 ))
	{
		m_bLinkNext = !m_bLinkNext;
		FireShot( { 1, VECTOR_CONE_6DEGREES, 2048.0f, BULLET_PLAYER_556, 2, (int)GetSkillValue( "556_bullet" ),
			m_bLinkNext ? m_iBulletLink : m_iBulletShell, TE_BOUNCE_SHELL } );
	}
	else FireShot( { 1, VECTOR_CONE_4DEGREES, 2048.0f, BULLET_MONSTER_MP5, 4, 0, m_iBrassShell, TE_BOUNCE_SHELL } );
}

void CAllyGrunt::Shotgun( void )
{
	FireShot( { (int)GetSkillValue( "hgrunt_ally_pellets" ), VECTOR_CONE_9DEGREES, 2048.0f, BULLET_PLAYER_BUCKSHOT, 0, 0, m_iShotgunShell, TE_BOUNCE_SHOTSHELL } );
}

void CAllyGrunt::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	const bool shot = pEvent->event >= HGRUNT_AE_BURST1 && pEvent->event <= HGRUNT_AE_BURST3;
	if( shot && ( !CanShoot() || ( pev->movetype == MOVETYPE_FLY && !CanShootOnRope( ))))
		return;
	if( shot && HasWeapon( FGRUNT_M249 ))
	{
		Shoot();
		EmitSoundScript( "HGruntAlly.M249" );
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), 384, 0.3f );
		return;
	}
	if( pEvent->event == HGRUNT_AE_BURST1 && HasWeapon( HGRUNT_SHOTGUN ))
	{
		Shotgun();
		EmitSoundScript( SoundName( SOUND_OF_SHOT ));
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, GetAbsOrigin(), 384, 0.3f );
		return;
	}
	BaseClass::HandleAnimEvent( pEvent );
}

//=========================================================
// decisions
//=========================================================
void CAllyGrunt::PrescheduleThink( void )
{
	BaseClass::PrescheduleThink();
	CTalkMonster::PrescheduleThink();
}

void CAllyGrunt::StartTask( Task_t *pTask )
{
	const bool talks = pTask->iTask > LAST_COMMON_TASK && pTask->iTask < LAST_TALKMONSTER_TASK;
	if( talks || pTask->iTask == TASK_PLAY_SCRIPT )
		CTalkMonster::StartTask( pTask );
	else
		BaseClass::StartTask( pTask );
}

void CAllyGrunt::RunTask( Task_t *pTask )
{
	if( pTask->iTask == TASK_GRUNT_FACE_TOSS_DIR )
		BaseClass::RunTask( pTask );
	else
		CTalkMonster::RunTask( pTask );
}

Schedule_t *CAllyGrunt::GetSchedule( void )
{
	const bool onRope = pev->movetype == MOVETYPE_FLY && m_MonsterState != MONSTERSTATE_PRONE;
	if( onRope || HearsDanger( ))
		return BaseClass::GetSchedule();

	if( HasConditions( bits_COND_ENEMY_DEAD ) && FOkToSpeak( ))
		PlaySentence( SpeechGroup( "KILL" ), 4.0f, VOL_NORM, ATTN_NORM );

	switch( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
		// Members of a squad help at once, enemies would look for cover.
		if( HasConditions( bits_COND_NEW_ENEMY ) && !HasConditions( bits_COND_ENEMY_DEAD ) && InSquad() && !IsLeader( ))
			return GetScheduleOfType( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) ? SCHED_GRUNT_SUPPRESS : SCHED_GRUNT_ESTABLISH_LINE_OF_FIRE );
		break;

	case MONSTERSTATE_ALERT:
	case MONSTERSTATE_IDLE:
		if( HasConditions( bits_COND_LIGHT_DAMAGE|bits_COND_HEAVY_DAMAGE ))
			return GetScheduleOfType( SCHED_ALERT_SMALL_FLINCH );
		if( m_hEnemy == NULL )
		{
			if( m_cClipSize > 0 && m_cAmmoLoaded <= m_cClipSize / 2 )
				return GetScheduleOfType( SCHED_RELOAD );
			if( Schedule_t *schedule = PeacefulSchedule( ))
				return schedule;
			if( IsFollowing( ))
			{
				if( m_hTargetEnt->IsAlive( ))
					return GetScheduleOfType( HasConditions( bits_COND_CLIENT_PUSH ) ? SCHED_MOVE_AWAY_FOLLOW : SCHED_TARGET_FACE );
				StopFollowing( FALSE );
			}
		}
		if( HasConditions( bits_COND_CLIENT_PUSH ))
			return GetScheduleOfType( SCHED_MOVE_AWAY );
		TrySmellTalk();
		break;

	default: break;
	}
	return BaseClass::GetSchedule();
}

Schedule_t *CAllyGrunt::GetScheduleOfType( int type )
{
	Schedule_t *schedule;
	switch( type )
	{
	case SCHED_TARGET_CHASE:
		return slBaFollow;

	case SCHED_TARGET_FACE:
		schedule = CTalkMonster::GetScheduleOfType( type );
		return schedule == slIdleStand ? slBaFaceTarget : schedule;

	case SCHED_IDLE_STAND:
		schedule = CTalkMonster::GetScheduleOfType( type );
		return schedule == slIdleStand ? slIdleBaStand : schedule;

	case SCHED_CANT_FOLLOW:
	case SCHED_MOVE_AWAY:
	case SCHED_MOVE_AWAY_FOLLOW:
	case SCHED_MOVE_AWAY_FAIL:
		return CTalkMonster::GetScheduleOfType( type );

	case SCHED_TAKE_COVER_FROM_ENEMY:
		if( !InSquad( ))
		{
			// lets a grenade fall for the pursuer
			constexpr float PURSUER = 512.0f, GRENADE_DANGER = 256.0f;
			const bool drop = HasWeapon( HGRUNT_HANDGRENADE ) && m_hEnemy != NULL && RANDOM_LONG( 0, 1 )
				&& ( m_hEnemy->GetAbsOrigin() - GetAbsOrigin( )).Length() < PURSUER && !FriendNear( GetAbsOrigin(), GRENADE_DANGER );
			return drop ? slGruntGrenadeCover : slGruntTakeCover;
		}
		break;
	}
	return BaseClass::GetScheduleOfType( type );
}

//=========================================================
// repel
//=========================================================
LINK_ENTITY_TO_CLASS( monster_grunt_ally_repel, CAllyGruntRepel );

BEGIN_DATADESC( CAllyGruntRepel )
	DEFINE_KEYFIELD( m_iHead, FIELD_INTEGER, "head" ),
	DEFINE_KEYFIELD( m_iFollowPolicy, FIELD_INTEGER, "followage_policy" ),
	DEFINE_KEYFIELD( m_iszUse, FIELD_STRING, "UseSentence" ),
	DEFINE_KEYFIELD( m_iszUnUse, FIELD_STRING, "UnUseSentence" ),
	DEFINE_KEYFIELD( m_iszDecline, FIELD_STRING, "RefusalSentence" ),
	DEFINE_KEYFIELD( m_iszSpeakAs, FIELD_STRING, "SpeakAs" ),
END_DATADESC()

void CAllyGruntRepel::KeyValue( KeyValueData *pkvd )
{
	if( !ReadKey( pkvd, "head", m_iHead ) && !ReadKey( pkvd, "followage_policy", m_iFollowPolicy ) && !ReadStringKey( pkvd, "UseSentence", m_iszUse )
		&& !ReadStringKey( pkvd, "UnUseSentence", m_iszUnUse ) && !ReadStringKey( pkvd, "RefusalSentence", m_iszDecline )
		&& !ReadStringKey( pkvd, "SpeakAs", m_iszSpeakAs ))
		BaseClass::KeyValue( pkvd );
}

void CAllyGruntRepel::ConfigureTrooper( CBaseMonster *pTrooper )
{
	CAllyGrunt *ally = static_cast<CAllyGrunt *>( pTrooper );
	ally->m_iHead = m_iHead;
	ally->m_iFollowPolicy = m_iFollowPolicy;
	ally->m_iszUse = m_iszUse;
	ally->m_iszUnUse = m_iszUnUse;
	ally->m_iszDecline = m_iszDecline;
	ally->m_iszSpeakAs = m_iszSpeakAs;
}

class CAllyTorchRepel : public CAllyGruntRepel
{
	DECLARE_CLASS( CAllyTorchRepel, CAllyGruntRepel );
public:
	char *TrooperName( void ) override { return "monster_human_torch_ally"; }
};
LINK_ENTITY_TO_CLASS( monster_torch_ally_repel, CAllyTorchRepel );

class CAllyMedicRepel : public CAllyGruntRepel
{
	DECLARE_CLASS( CAllyMedicRepel, CAllyGruntRepel );
public:
	char *TrooperName( void ) override { return "monster_human_medic_ally"; }
};
LINK_ENTITY_TO_CLASS( monster_medic_ally_repel, CAllyMedicRepel );
