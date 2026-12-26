/*
 * Rules of the entity templates: damage, skill values and children
 * Copyright (C) 2026 PrimeXT contributors
 * Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
 * Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
 * SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
 */
#pragma once

#include "config_file.h"
#include <map>
#include <optional>
#include <string>
#include <vector>

struct damage_filter_t
{
	std::vector<std::string>	classnames;	// "same": the class of the one with the template
	bool	negate = false;
	int	bodygroup = -1, submodel = 0;	// of the one with the template, only for "self"
};

// what a hit shows, only for trace_attack
struct hit_effects_t
{
	float	ricochetChance = -1.0f;	// negative: no ricochet
	float	ricochetScale[2] = { 1.0f, 1.0f };
	bool	ricochetCertain = true;	// always for the first hit of a frame
	float	tracerChance = -1.0f;
	float	tracerVariance = 0.3f;
	bool	tracerCertain = false;
};

struct damage_rule_t
{
	enum class Change { None, Set, Factor, Subtract, Add };

	// conditions, all of them must apply
	int	types = 0;		// DMG_*, 0: any
	bool	allTypes = false;
	std::string	compare;	// "<", "<=", ">" or ">="
	float	compareWith = 0.0f;
	std::optional<damage_filter_t>	inflictor, attacker, self;

	std::vector<int>	hitgroups;	// trace_attack, empty: any
	bool	invertHitgroups = false;

	// what happens then
	int	newHitgroup = -1;
	hit_effects_t	effects, thresholdEffects;	// the latter if "minimum" was reached
	Change	change = Change::None;
	float	amount = 0.0f;
	bool	useHealth = false;	// amount is the health of the victim
	float	minimum = 0.0f;		// a rule doesn't reduce the damage below this
	bool	skip = false;
	// "attack_affinity": only hits of these, 0: of everyone
	enum { AFFINITY_ENEMY = 1, AFFINITY_FRIENDLY = 2, AFFINITY_NEUTRAL = 4, AFFINITY_SELF = 8 };
	int	affinity = 0;
	bool	noBlood = false;	// only for trace_attack
	int	gib = 0;		// DMG_ALWAYSGIB or DMG_NEVERGIB for the death by this hit
};

struct template_skill_t
{
	std::string	other;		// name of another skill value, or
	float	factor = 0.0f;		// factor of the normal value, or
	std::optional<std::pair<float, float>>	ranges[3];	// for easy, medium and hard
};

// one kind of piece of "gib_disposition"
struct template_gib_t
{
	int	count = 1;
	int	minBody = -1, maxBody = -1;	// negative: the usual ones of the model
	std::string	visual;			// name in g_visuals, empty: the usual model
	bool	atHead = false;			// "position"
	bool	randomFlight = false;		// "fly_away", else away from the hit
	float	atPlayerChance = 0.0f;
	std::optional<int>	blood;
};

// when a monster may cry out, on top of what it does itself
struct template_pain_t
{
	float	delay[2] = { 0.0f, 0.0f };	// seconds until the next one
	float	chance = 1.0f;
	float	lowerBound = 0.0f;	// only for more damage than this
	bool	whenDying = false;
};

// one entry of "trace_hull_attacks", for the attack of one animation event; empty: as the monster does
struct template_melee_t
{
	std::optional<float>	distance, height;
	bool	heightIsFactor = false;	// of the height of the monster
	std::optional<Vector>	punch;	// view kick: pitch, yaw, roll
	std::optional<Vector>	knock;	// speed forward, right, up
	bool	knockPlayerOnly = false;
	std::optional<template_skill_t>	damage;
	int	types = 0;
	bool	replaceTypes = false;
};

// "passive_regeneration": health comes back by itself; "active_regeneration": the monster stops for it
struct template_regeneration_t
{
	float	interval = 0.5f;
	float	health = 0.0f;	// per interval
	float	limit = 1.0f;	// of the full health
	float	delayAfterHurt = 5.0f;	// passive only
	// "resource_type": what healing takes from, in this order; none: it costs nothing
	enum { RESOURCE_NONE, RESOURCE_STANDARD, RESOURCE_NATIVE };
	int	resources[2] = { RESOURCE_NONE, RESOURCE_NONE };	// "regeneration_resource" or the monster's own store
	bool	sprite = false;		// effects of one step
	int	particles = 0;
	float	particlesFade = 0.5f;	// seconds
	int	beams = 0;
	// active only
	float	combatTrigger = 0.6f;	// share of the health below which it starts
	float	nonCombatTrigger = 1.0f;
	float	cooldown = 5.0f;
	std::string	sequence;
	bool	earlyFinish = false;	// ends as soon as nothing is left to heal
};

// "power_shield": a second health that takes the hits and charges again
struct template_shield_t
{
	template_skill_t	armor;
	std::optional<template_skill_t>	absorption;	// share of the damage that the shield takes, 1 without it
	std::optional<template_skill_t>	reserve;	// all that can be charged, none without it
	float	delayAfterHurt = 3.0f;
	float	interval = 0.5f;
	float	perUpdate = 5.0f;
	bool	render = true;	// glow when it is hit
	bool	debris = true;	// sprite at the place of the hit
	std::vector<damage_rule_t>	rules;	// what a hit costs the shield
};

// "cloaking": a monster fades out and in
enum
{
	CLOAK_UNCLOAK = 1<<0,	// the conditions say when it shows itself
	CLOAK_MOVING = 1<<1,
	CLOAK_STANDING = 1<<2,
	CLOAK_ATTACKING = 1<<3,
	CLOAK_RELOADING = 1<<4,
	CLOAK_NOT_ON_GROUND = 1<<5,
	CLOAK_ON_GROUND = 1<<6,
	CLOAK_NO_ENEMY = 1<<7,
	CLOAK_ENEMY = 1<<8,
	CLOAK_TAKING_DAMAGE = 1<<9,
	CLOAK_HOPPING = 1<<10,
};

struct template_cloak_t
{
	std::optional<template_skill_t>	ability;	// 0 or without it: no cloaking
	std::optional<template_skill_t>	opacity;	// render amount when cloaked, 20 without it
	int	conditions = CLOAK_UNCLOAK | CLOAK_MOVING | CLOAK_NO_ENEMY | CLOAK_HOPPING;
	int	speed = 50;		// render amount per think
	std::optional<int>	uncloakSpeed;
};

struct template_child_t
{
	std::string	classname;	// empty: what the entity creates anyway
	std::vector<std::pair<std::string, std::string>>	keys;
	float	chance = 1.0f;
};

// "loot_drop": what may fall out of a monster that dies
struct template_loot_t
{
	std::vector<std::pair<template_child_t, float>>	items;	// with its weight
	float	maxWeight = 0.0f;	// 0: every item by its chance
};

// "equipment_drop": falls instead of the weapon the monster would drop
struct template_equipment_t
{
	enum class Match { One, All, None, Exact };

	template_child_t	item;
	std::optional<int>	weapons;	// only for monsters with these bits in "weapons"
	Match	match = Match::One;
	bool	atBody = false;		// else at the place of the gun
};

using template_skills_t = std::map<std::string, template_skill_t, config::NoCase>;	// without "sk_"

extern const char *DAMAGE_RULE_SCHEMA, *TRACE_RULE_SCHEMA, *PAIN_SCHEMA, *REGENERATION_SCHEMA, *SHIELD_SCHEMA, *CLOAK_SCHEMA, *LOOT_SCHEMA, *EQUIPMENT_SCHEMA, *CHILD_SCHEMA, *SKILL_SCHEMA;

// messages: what is wrong, empty if the value was read
std::string ReadDamageRule( const rapidjson::Value &value, damage_rule_t &rule );
std::string ReadTemplateSkill( const rapidjson::Value &value, template_skill_t &skill );
void ReadTemplatePain( const rapidjson::Value &value, template_pain_t &pain );
void ReadTemplateRegeneration( const rapidjson::Value &value, template_regeneration_t &regeneration );
std::string ReadTemplateShield( const rapidjson::Value &value, template_shield_t &shield );
void ReadTemplateLoot( const rapidjson::Value &value, template_loot_t &loot );
void ReadTemplateEquipment( const rapidjson::Value &value, std::vector<template_equipment_t> &equipment );
std::string ReadTemplateCloak( const rapidjson::Value &value, template_cloak_t &cloak );
int ReadTemplateHitgroup( const rapidjson::Value &value );	// number or name, -1 if unknown
std::string ReadTemplateMelee( const rapidjson::Value &value, template_melee_t &melee );
void ReadTemplateChild( const rapidjson::Value &value, template_child_t &child );

// like ApplyDamageRules for one hit, changes the hit group and shows the effects
bool ApplyTraceRules( const std::vector<damage_rule_t> &rules, CBaseEntity *self, entvars_t *pevAttacker, float &damage, const Vector &direction, TraceResult *ptr, int &bitsDamageType, bool &noBlood );

// first rule that applies; false: no damage at all
bool ApplyDamageRules( const std::vector<damage_rule_t> &rules, CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float &damage, int &bitsDamageType );
