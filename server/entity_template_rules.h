/*
 * Rules of the entity templates: damage, skill values and children
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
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

	// what happens then
	Change	change = Change::None;
	float	amount = 0.0f;
	bool	useHealth = false;	// amount is the health of the victim
	float	minimum = 0.0f;		// a rule doesn't reduce the damage below this
	bool	skip = false;
};

struct template_skill_t
{
	std::string	other;		// name of another skill value, or
	float	factor = 0.0f;		// factor of the normal value, or
	std::optional<std::pair<float, float>>	ranges[3];	// for easy, medium and hard
};

struct template_child_t
{
	std::string	classname;	// empty: what the entity creates anyway
	std::vector<std::pair<std::string, std::string>>	keys;
	float	chance = 1.0f;
};

using template_skills_t = std::map<std::string, template_skill_t, config::NoCase>;	// without "sk_"

extern const char *DAMAGE_RULE_SCHEMA, *CHILD_SCHEMA, *SKILL_SCHEMA;

// messages: what is wrong, empty if the value was read
std::string ReadDamageRule( const rapidjson::Value &value, damage_rule_t &rule );
std::string ReadTemplateSkill( const rapidjson::Value &value, template_skill_t &skill );
void ReadTemplateChild( const rapidjson::Value &value, template_child_t &child );

// first rule that applies; false: no damage at all
bool ApplyDamageRules( const std::vector<damage_rule_t> &rules, CBaseEntity *self, entvars_t *pevInflictor, entvars_t *pevAttacker, float &damage, int bitsDamageType );
