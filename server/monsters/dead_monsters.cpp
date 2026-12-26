/*
dead_monsters.cpp - corpses that the mapper places
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later

All corpses are the same class, the table below has their differences.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "skill.h"
#include "game_features.h"
#include "hgrunt.h"
#include "scientist.h"
#include "baseturret.h"
#include <vector>
#include "entity_templates.h"

#define SF_DEAD_DONT_DROP		2
#define SF_DEAD_NOT_SOLID		4

constexpr float CORPSE_HEALTH = 8.0f;

class CDeadMonster;

struct corpse_type_t
{
	const char	*classname;
	const char	*model;
	int			classify;
	int			blood;
	std::vector<const char *> poses;
	bool		at_end = false;		// poses are the last frame of an animation of dying
	float		skilldata_t::*health = NULL;	// half of this instead of CORPSE_HEALTH
	const char	*gibs = NULL;
	int			gib_count = 0;
	void		(*dress)( CDeadMonster *corpse ) = NULL;	// chooses head, weapon and skin
};

class CDeadMonster : public CBaseMonster
{
	DECLARE_CLASS( CDeadMonster, CBaseMonster );
public:
	void Precache( void );
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	int Classify( void );
	void GibMonster( void );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );

	int BodyGroups( void );
	int BodyVariants( int group );
	int Head( void ) const { return m_iHead; }
	bool HasWeapon( int weapon ) const { return FBitSet( pev->weapons, weapon ) != 0; }

	DECLARE_DATADESC();

private:
	const corpse_type_t *Type( void );
	int FindPose( const corpse_type_t &type, bool &at_end );

	string_t	m_iszPose;	// number in the list or name of an animation
	string_t	m_iszGibModel;
	int		m_iHead;
	int		m_iBlood;	// 0 is the usual one
	const corpse_type_t *m_pType;	// not saved
};

BEGIN_DATADESC( CDeadMonster )
	DEFINE_KEYFIELD( m_iszPose, FIELD_STRING, "pose" ),
	DEFINE_KEYFIELD( m_iszGibModel, FIELD_STRING, "gibmodel" ),
	DEFINE_KEYFIELD( m_iHead, FIELD_INTEGER, "head" ),
	DEFINE_KEYFIELD( m_iBlood, FIELD_INTEGER, "bloodcolor" ),
END_DATADESC()

static void DressHead( CDeadMonster *corpse )
{
	if( corpse->pev->body == -1 )
		corpse->pev->body = RANDOM_LONG( 0, g_features.scientist_random_heads - 1 );
}

static void DressGuard( CDeadMonster *corpse )
{
	enum { GROUP_HEAD = 2 };	// missing in the usual model of Barney
	const int heads = corpse->BodyVariants( GROUP_HEAD );
	if( heads > 1 && corpse->BodyVariants( 1 ) > 1 )
		corpse->SetBodygroup( GROUP_HEAD, corpse->Head() < 0 ? RANDOM_LONG( 0, heads - 1 ) : corpse->Head( ));
}

static void DressScientist( CDeadMonster *corpse )
{
	DressHead( corpse );
	corpse->pev->skin = ( corpse->pev->body == HEAD_LUTHER ) ? 1 : 0;	// black hands
}

static void DressGrunt( CDeadMonster *corpse )
{
	const int body = corpse->pev->body;
	if( body < 0 || body > 3 )
		return;
	corpse->pev->body = corpse->pev->skin = 0;
	corpse->SetBodygroup( HEAD_GROUP, ( body & 1 ) ? HEAD_COMMANDER : HEAD_GRUNT );
	corpse->SetBodygroup( GUN_GROUP, ( body & 2 ) ? GUN_NONE : GUN_MP5 );
}

static void DressSuit( CDeadMonster *corpse )
{
	corpse->pev->body = 1;
}

static void DressAllyGrunt( CDeadMonster *corpse )
{
	enum { GROUP_HEAD = 1, GROUP_TORSO, GROUP_GUN };
	enum { WEAPON_M4 = 1, WEAPON_SHOTGUN = 8, WEAPON_SAW = 16 };

	if( corpse->HasWeapon( WEAPON_SAW ))
	{
		corpse->SetBodygroup( GROUP_GUN, 2 );
		corpse->SetBodygroup( GROUP_TORSO, 1 );
	}
	else if( corpse->HasWeapon( WEAPON_SHOTGUN ))
	{
		corpse->SetBodygroup( GROUP_GUN, 1 );
		corpse->SetBodygroup( GROUP_TORSO, 3 );
	}
	else corpse->SetBodygroup( GROUP_GUN, corpse->HasWeapon( WEAPON_M4 ) ? 0 : 3 );

	// -1 is the usual head, -2 a random one except the officers 5 and 6
	int head = corpse->Head();
	if( head == -1 )
		head = 0;
	else if( head < 0 )
	{
		head = RANDOM_LONG( 0, 5 );
		if( head == 5 )
			head = 7;
	}
	corpse->SetBodygroup( GROUP_HEAD, head );
}

static void DressTorch( CDeadMonster *corpse )
{
	enum { WEAPON_EAGLE = 1, WEAPON_TORCH = 2 };
	const int group = Q_max( corpse->BodyGroups() - 1, 0 );
	corpse->SetBodygroup( group, corpse->HasWeapon( WEAPON_EAGLE ) ? 0 : corpse->HasWeapon( WEAPON_TORCH ) ? 1 : 2 );
}

static void DressMedic( CDeadMonster *corpse )
{
	enum { WEAPON_EAGLE = 1, WEAPON_PISTOL = 2, WEAPON_NEEDLE = 4 };
	const int gun = corpse->HasWeapon( WEAPON_EAGLE ) ? 0 : corpse->HasWeapon( WEAPON_PISTOL ) ? 1 : corpse->HasWeapon( WEAPON_NEEDLE ) ? 2 : 3;
	const int groups = corpse->BodyGroups();	// head and weapon are the last ones

	if( groups < 2 )
		return;
	corpse->SetBodygroup( groups - 1, gun );
	corpse->SetBodygroup( groups - 2, corpse->Head() < 0 ? RANDOM_LONG( 0, 1 ) : corpse->Head( ));
}

static void DressMaleAssassin( CDeadMonster *corpse )
{
	enum { GROUP_HEAD = 1, GROUP_GUN };
	enum { WEAPON_MP5 = 1, WEAPON_SNIPER = 8 };
	corpse->SetBodygroup( GROUP_GUN, corpse->HasWeapon( WEAPON_SNIPER ) ? 1 : corpse->HasWeapon( WEAPON_MP5 ) ? 0 : 2 );
	corpse->SetBodygroup( GROUP_HEAD, corpse->Head() < 0 ? RANDOM_LONG( 0, 1 ) : corpse->Head( ));
}

static const std::vector<const char *> POSES_GUARD = { "lying_on_back", "lying_on_side", "lying_on_stomach" };
static const std::vector<const char *> POSES_GRUNT = { "deadstomach", "deadside", "deadsitting" };
static const std::vector<const char *> POSES_ZOMBIE = { "dieheadshot", "dieforward", "slidewall" };

static const corpse_type_t g_corpses[] =
{
	{ "monster_barney_dead", "models/barney.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED, POSES_GUARD, false, NULL, NULL, 0, DressGuard },
	{ "monster_otis_dead", "models/otis.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED,
		{ "lying_on_back", "lying_on_side", "lying_on_stomach", "stuffed_in_vent", "dead_sitting" },
		false, NULL, NULL, 0, DressGuard },
	{ "monster_barniel_dead", "models/barniel.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED, POSES_GUARD, false, NULL, NULL, 0, DressGuard },
	{ "monster_kate_dead", "models/kate.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED, POSES_GUARD, false, NULL, NULL, 0, DressGuard },
	{ "monster_drillsergeant_dead", "models/drill.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED, { "dead_on_side", "dead_on_stomach" }},
	{ "monster_scientist_dead", "models/scientist.mdl", CLASS_HUMAN_PASSIVE, BLOOD_COLOR_RED,
		{ "lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3" },
		false, NULL, NULL, 0, DressScientist },
	{ "monster_cleansuit_scientist_dead", "models/cleansuit_scientist.mdl", CLASS_HUMAN_PASSIVE, BLOOD_COLOR_RED,
		{ "lying_on_back", "lying_on_stomach", "dead_sitting", "dead_hang", "dead_table1", "dead_table2", "dead_table3", "scientist_deadpose1", "dead_against_wall" },
		false, NULL, NULL, 0, DressHead },
	{ "monster_hevsuit_dead", "models/player.mdl", CLASS_HUMAN_MILITARY, BLOOD_COLOR_RED,
		{ "deadback", "deadsitting", "deadstomach", "deadtable" }, false, NULL, NULL, 0, DressSuit },
	{ "monster_hgrunt_dead", "models/hgrunt.mdl", CLASS_HUMAN_MILITARY, BLOOD_COLOR_RED, POSES_GRUNT, false, NULL, NULL, 0, DressGrunt },
	{ "monster_human_assassin_dead", "models/hassassin.mdl", CLASS_HUMAN_MILITARY, BLOOD_COLOR_RED,
		{ "death_during_run", "die_backwards", "die_simple" }, true },
	{ "monster_male_assassin_dead", "models/massn.mdl", CLASS_HUMAN_MILITARY, BLOOD_COLOR_RED, POSES_GRUNT, false, NULL, NULL, 0, DressMaleAssassin },
	{ "monster_massassin_dead", "models/massn.mdl", CLASS_HUMAN_MILITARY, BLOOD_COLOR_RED, POSES_GRUNT, false, NULL, NULL, 0, DressMaleAssassin },
	{ "monster_human_grunt_ally_dead", "models/hgrunt_opfor.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED,
		{ "deadstomach", "deadside", "deadsitting", "dead_on_back", "hgrunt_dead_stomach", "dead_headcrabed", "dead_canyon" },
		false, NULL, NULL, 0, DressAllyGrunt },
	{ "monster_human_torch_ally_dead", "models/hgrunt_torch.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED, POSES_GRUNT, false, NULL, NULL, 0, DressTorch },
	{ "monster_human_medic_ally_dead", "models/hgrunt_medic.mdl", CLASS_PLAYER_ALLY, BLOOD_COLOR_RED, POSES_GRUNT, false, NULL, NULL, 0, DressMedic },
	{ "monster_generic_dead", "", CLASS_HUMAN_PASSIVE, BLOOD_COLOR_RED, {}, true },
	{ "monster_skeleton_dead", "models/skeleton.mdl", CLASS_NONE, DONT_BLEED, { "s_onback", "s_sitting", "dead_against_wall", "dead_stomach" }},
	{ "monster_alien_grunt_dead", "models/agrunt.mdl", CLASS_ALIEN_MILITARY, BLOOD_COLOR_YELLOW, { "diesimple", "diebackward" }, true, &skilldata_t::agruntHealth },
	{ "monster_alien_slave_dead", "models/islave.mdl", CLASS_ALIEN_MILITARY, BLOOD_COLOR_YELLOW,
		{ "dead_on_stomach", "dieheadshot", "diesimple", "diebackward", "dieforward" }, true },
	{ "monster_alien_controller_dead", "models/controller.mdl", CLASS_ALIEN_MILITARY, BLOOD_COLOR_YELLOW, { "die1" }, true, &skilldata_t::controllerHealth },
	{ "monster_bullchicken_dead", "models/bullsquid.mdl", CLASS_ALIEN_MONSTER, BLOOD_COLOR_YELLOW, { "die1" }, true, &skilldata_t::bullsquidHealth },
	{ "monster_headcrab_dead", "models/headcrab.mdl", CLASS_ALIEN_PREY, BLOOD_COLOR_YELLOW, { "dieback" }, true },
	{ "monster_shockroach_dead", "models/w_shock_rifle.mdl", CLASS_ALIEN_PREY, BLOOD_COLOR_YELLOW, { "dieback" }, true },
	{ "monster_houndeye_dead", "models/houndeye.mdl", CLASS_ALIEN_MONSTER, BLOOD_COLOR_YELLOW,
		{ "dead", "die", "die1", "die2", "die3", "die_crumple" }, true },
	{ "monster_pitdrone_dead", "models/pit_drone.mdl", CLASS_RACEX_PREDATOR, BLOOD_COLOR_YELLOW, { "die2" }, true, NULL, "models/pit_drone_gibs.mdl", 5 },
	{ "monster_shocktrooper_dead", "models/strooper.mdl", CLASS_RACEX_SHOCK, BLOOD_COLOR_YELLOW, { "diesimple", "diebackwards" }, true, NULL,
		"models/strooper_gibs.mdl", 6 },
	{ "monster_gonome_dead", "models/gonome.mdl", CLASS_ALIEN_MONSTER, BLOOD_COLOR_YELLOW, { "dead_on_stomach1", "dead_on_back", "dead_on_side" }},
	{ "monster_zombie_dead", "models/zombie.mdl", CLASS_ALIEN_MONSTER, BLOOD_COLOR_YELLOW, POSES_ZOMBIE, true },
	{ "monster_zombie_barney_dead", "models/zombie_barney.mdl", CLASS_ALIEN_MONSTER, BLOOD_COLOR_YELLOW, POSES_ZOMBIE, true },
	{ "monster_zombie_soldier_dead", "models/zombie_soldier.mdl", CLASS_ALIEN_MONSTER, BLOOD_COLOR_YELLOW, { "dead_on_back", "dead_on_stomach" }},
};

LINK_ENTITY_TO_CLASS( monster_barney_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_otis_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_barniel_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_kate_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_drillsergeant_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_scientist_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_cleansuit_scientist_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_hevsuit_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_hgrunt_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_human_assassin_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_male_assassin_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_massassin_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_human_grunt_ally_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_human_torch_ally_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_human_medic_ally_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_generic_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_skeleton_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_alien_grunt_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_alien_slave_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_alien_controller_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_bullchicken_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_headcrab_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_shockroach_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_houndeye_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_pitdrone_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_shocktrooper_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_gonome_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_zombie_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_zombie_barney_dead, CDeadMonster );
LINK_ENTITY_TO_CLASS( monster_zombie_soldier_dead, CDeadMonster );

const corpse_type_t *CDeadMonster::Type( void )
{
	if( m_pType )
		return m_pType;

	for( const corpse_type_t &type : g_corpses )
	{
		if( FClassnameIs( pev, type.classname ))
			return m_pType = &type;
	}
	return m_pType = &g_corpses[0];
}

int CDeadMonster::Classify( void )
{
	if( m_iClass )
		return m_iClass;
	if( g_features.blackops_classify && Type()->dress == DressMaleAssassin )
		return CLASS_HUMAN_BLACKOPS;
	return Type()->classify;
}

void CDeadMonster::KeyValue( KeyValueData *pkvd )
{
	pkvd->fHandled = TRUE;
	if( FStrEq( pkvd->szKeyName, "pose" ))
		m_iszPose = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "gibmodel" ))
		m_iszGibModel = ALLOC_STRING( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "head" ))
		m_iHead = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "bloodcolor" ))
		m_iBlood = Q_atoi( pkvd->szValue );
	else if( FStrEq( pkvd->szKeyName, "weapons" ))
		pev->weapons = Q_atoi( pkvd->szValue );	// only for the look, a corpse has nothing to drop
	else
	{
		pkvd->fHandled = FALSE;
		BaseClass::KeyValue( pkvd );
	}
}

void CDeadMonster::Precache( void )
{
	const corpse_type_t &type = *Type();

	if( FStringNull( pev->model ))
	{
		// Opposing Force has an own model for the first pose
		const char *dead = "models/houndeye_dead.mdl";
		const bool special = FClassnameIs( pev, "monster_houndeye_dead" ) && Q_atoi( STRING( m_iszPose )) == 0;
		pev->model = MAKE_STRING(( special && g_engfuncs.pfnGetFileSize( dead ) > 0) ? dead : type.model );
	}
	if( *STRING( pev->model ))
		PRECACHE_MODEL( STRING( pev->model ));

	if( FStringNull( m_iszGibModel ) && type.gibs )
		m_iszGibModel = MAKE_STRING( type.gibs );
	if( !FStringNull( m_iszGibModel ))
		PRECACHE_MODEL( STRING( m_iszGibModel ));
}

int CDeadMonster::FindPose( const corpse_type_t &type, bool &at_end )
{
	const char *text = FStringNull( m_iszPose ) ? "" : STRING( m_iszPose );
	int number = Q_atoi( text );
	at_end = type.at_end;

	if( type.poses.empty( ))
	{
		// monster_generic_dead: name of an animation or an activity
		if( *text )
			return LookupSequence( text );
		return LookupActivity( pev->frags > 0.0f ? (int)pev->frags : ACT_DIESIMPLE );
	}

	const char *name = type.poses[( number < 0 ? 0 : number ) % type.poses.size( )];
	int sequence = LookupSequence( name );
	if( sequence >= 0 )
		return sequence;

	// "dead_on_stomach" of the slave is missing in some models
	at_end = true;
	if( FStrEq( name, "dead_on_stomach" ) && ( sequence = LookupSequence( "dieheadshot" )) >= 0 )
		return sequence;
	ALERT( at_warning, "%s has no animation %s in %s\n", GetClassname(), name, GetModel( ));
	return LookupActivity( ACT_DIESIMPLE );
}

void CDeadMonster::Spawn( void )
{
	const corpse_type_t &type = *Type();

	Precache();
	if( !*STRING( pev->model ))
	{
		ALERT( at_error, "%s %s has no model\n", GetClassname(), GetTargetname( ));
		UTIL_Remove( this );
		return;
	}
	SET_MODEL( edict(), GetModel( ));

	pev->effects &= EF_INVLIGHT;
	pev->yaw_speed = 8;
	m_bloodColor = m_iBlood ? m_iBlood : type.blood;
	if( m_iBlood == 1 )
		m_bloodColor = BLOOD_COLOR_RED;	// like in Sven Co-op
	else if( m_iBlood == 2 )
		m_bloodColor = BLOOD_COLOR_YELLOW;

	if( type.dress )
		type.dress( this );

	bool at_end;
	pev->sequence = Q_max( FindPose( type, at_end ), 0 );
	if( pev->health <= 0.0f )
		pev->health = type.health ? gSkillData.*type.health * 0.5f : CORPSE_HEALTH;

	MonsterInitDead();
	if( at_end )
		pev->frame = 255.0f;

	if( FBitSet( pev->spawnflags, SF_DEAD_DONT_DROP ))
	{
		pev->movetype = MOVETYPE_FLY;
		SetThink( NULL );
		SetSequenceBox();
		RelinkEntity( TRUE );
	}
	if( FBitSet( pev->spawnflags, SF_DEAD_NOT_SOLID ))
	{
		pev->solid = SOLID_NOT;
		pev->takedamage = DAMAGE_NO;
	}
}

int CDeadMonster::BodyGroups( void )
{
	const studiohdr_t *header = (const studiohdr_t *)GET_MODEL_PTR( edict( ));
	return header ? header->numbodyparts : 0;
}

int CDeadMonster::BodyVariants( int group )
{
	const studiohdr_t *header = (const studiohdr_t *)GET_MODEL_PTR( edict( ));
	if( !header || group < 0 || group >= header->numbodyparts )
		return 0;
	return ((const mstudiobodyparts_t *)((const byte *)header + header->bodypartindex ))[group].nummodels;
}

void CDeadMonster::GibMonster( void )
{
	if( FStringNull( m_iszGibModel ))
	{
		BaseClass::GibMonster();
		return;
	}

	const char *model = STRING( m_iszGibModel );
	const int count = Type()->gibs && FStrEq( model, Type()->gibs ) ? Type()->gib_count : 4;
	for( int i = 0; i < count; i++ )
	{
		CGib *pGib = GetClassPtr(( CGib * )NULL );
		pGib->Spawn( model );
		pGib->pev->body = RANDOM_LONG( 0, Q_max( MODEL_FRAMES( pGib->pev->modelindex ) - 1, 0 ));
		pGib->m_bloodColor = m_bloodColor;
		pGib->SetAbsOrigin( Center() + Vector( RANDOM_FLOAT( -16, 16 ), RANDOM_FLOAT( -16, 16 ), RANDOM_FLOAT( 4, 16 )));
		pGib->SetLocalVelocity( Vector( RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( 200, 300 )));
		pGib->SetLocalAvelocity( Vector( RANDOM_FLOAT( 100, 200 ), RANDOM_FLOAT( 100, 300 ), 0 ));
		pGib->LimitVelocity();
		pGib->BecomeBody();
	}
	EmitSoundScript( "NPC.Gibbed" );
	SetThink( &CBaseEntity::SUB_Remove );
	SetNextThink( 0.0f );
}

void CDeadMonster::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	// rules of a template replace what the monster does on its own
	if( EntityTemplates_ReplacesTraceAttack( this ))
	{
		CBaseMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
		return;
	}

	if( ptr->iHitgroup == 10 && FClassnameIs( pev, "monster_alien_grunt_dead" ) && FBitSet( bitsDamageType, DMG_BULLET | DMG_SLASH | DMG_CLUB ))
	{
		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1, 2 ));	// armor
		flDamage = 0.1f;
	}
	BaseClass::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CDeadMonster::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if( FClassnameIs( pev, "monster_skeleton_dead" ))
		return 0;	// only bones
	return BaseClass::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

// destroyed turrets have no health and can't be broken
class CDeadTurret : public CBaseAnimating
{
	DECLARE_CLASS( CDeadTurret, CBaseAnimating );
public:
	void Precache( void );
	void Spawn( void );
	void KeyValue( KeyValueData *pkvd );
	void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );

private:
	int		m_iOrientation;	// 1 hangs from the ceiling, no need to save
};

LINK_ENTITY_TO_CLASS( monster_turret_dead, CDeadTurret );
LINK_ENTITY_TO_CLASS( monster_miniturret_dead, CDeadTurret );
LINK_ENTITY_TO_CLASS( monster_sentry_dead, CDeadTurret );

void CDeadTurret::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "orientation" ))
	{
		m_iOrientation = Q_atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else BaseClass::KeyValue( pkvd );
}

void CDeadTurret::Precache( void )
{
	if( FStringNull( pev->model ))
	{
		if( FClassnameIs( pev, "monster_sentry_dead" ))
			pev->model = MAKE_STRING( "models/sentry.mdl" );
		else if( FClassnameIs( pev, "monster_miniturret_dead" ))
			pev->model = MAKE_STRING( "models/miniturret.mdl" );
		else pev->model = MAKE_STRING( "models/turret.mdl" );
	}
	PRECACHE_MODEL( GetModel( ));
}

void CDeadTurret::Spawn( void )
{
	const bool sentry = FClassnameIs( pev, "monster_sentry_dead" );

	Precache();
	SET_MODEL( edict(), GetModel( ));
	pev->movetype = MOVETYPE_FLY;
	pev->solid = sentry ? SOLID_NOT : SOLID_SLIDEBOX;
	pev->takedamage = DAMAGE_NO;
	pev->sequence = TURRET_ANIM_DIE;
	ResetSequenceInfo();
	pev->frame = 255.0f;
	pev->framerate = 0.0f;

	SetBoneController( 0, 0 );
	SetBoneController( 1, ( m_iOrientation == 0 || sentry ) ? 0 : -90 );
	if( m_iOrientation == 1 )
	{
		pev->idealpitch = 180;
		pev->effects |= EF_INVLIGHT;
		Vector angles = GetLocalAngles();
		SetLocalAngles( Vector( 180, UTIL_AngleMod( angles.y + 180 ), angles.z ));
	}

	const float side = FClassnameIs( pev, "monster_turret_dead" ) ? 32.0f : 16.0f;
	const float height = sentry ? 64.0f : 16.0f;
	UTIL_SetSize( pev, Vector( -side, -side, -height ), Vector( side, side, height ));
	RelinkEntity( TRUE );
}

void CDeadTurret::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	if( ptr->iHitgroup == 10 && ( pev->dmgtime != gpGlobals->time || RANDOM_LONG( 0, 10 ) < 1 ))
	{
		UTIL_Ricochet( ptr->vecEndPos, RANDOM_FLOAT( 1, 2 ));
		pev->dmgtime = gpGlobals->time;
	}
}
