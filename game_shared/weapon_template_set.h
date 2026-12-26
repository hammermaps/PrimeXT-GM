/*
weapon_template_set.h - weapons described by JSON: templates/weapons.json and templates/weapons/<name>.json
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK

The names and the format of the files are those of halflife-featureful. Read by client and server,
both need the same values for the prediction.
*/

#pragma once
#include <functional>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include "config_file.h"

struct weapon_range_t
{
	float min = 0.0f, max = 0.0f;
};

struct weapon_sound_t
{
	int				channel = 0;		// CHAN_*
	std::vector<std::string> waves;		// empty: no sound
	weapon_range_t	volume = { 1.0f, 1.0f };
	float			attenuation = 0.8f;	// ATTN_NORM
	weapon_range_t	pitch = { 100.0f, 100.0f };
	bool			looped = false;		// until the attack ends
};

struct weapon_damage_t
{
	std::string		skill;		// name of a skill value, otherwise the range
	weapon_range_t	value;
	int				type = 0;	// DMG_*, 0: the usual one of the attack

	bool IsSet() const { return !skill.empty() || value.max > 0.0f; }
};

// what the player does, -1: doesn't matter
struct weapon_condition_t
{
	int		inAir = -1;
	int		ducking = -1;
	float	moving = -1.0f;		// faster than this
};

struct weapon_spread_rule_t
{
	weapon_condition_t condition;
	float	x = 0.0f, y = 0.0f;	// base and factor of the inaccuracy if it isn't STATIC
};

struct weapon_spread_t
{
	enum type_t { STATIC, QUBIC, QUADRATIC, RECOVERING };

	type_t	type = STATIC;
	float	inaccuracy = 0.0f, shift = 0.0f, recovery = 0.0f, factor = 1.0f, max = 1.0f;
	std::vector<weapon_spread_rule_t> rules;	// the first one that fits, else the last

	float NextInaccuracy( float current, int shots, float sinceLastShot ) const;	// sinceLastShot < 0: it is the first one
};

// kick of the view that grows with every shot, without the player getting it back at once
struct weapon_kick_t
{
	weapon_condition_t condition;
	float	vertical = 0.0f, lateral = 0.0f;
	float	verticalModifier = 0.0f, lateralModifier = 0.0f;	// for every shot
	float	verticalMax = 0.0f, lateralMax = 0.0f;
	int		lateralPersistence = 0;		// the side changes in one of so many shots
};

struct weapon_shake_t
{
	float	amplitude = 0.0f, frequency = 0.0f, duration = 0.0f;
};

struct weapon_offset_t
{
	float	up = 0.0f, side = 0.0f, forward = 0.0f;
};

struct weapon_idle_t
{
	int				anim = 0;
	float			chance = 1.0f;
	weapon_range_t	time;
	weapon_sound_t	sound;
};

using weapon_anims_t = std::vector<int>;

// one attack, main or alternative
struct weapon_fire_t
{
	enum type_t { NONE, BULLETS, MELEE, PROJECTILE };
	enum grenade_t { GRENADE_NO, GRENADE_CLASSIC, GRENADE_ANNIVERSARY };
	enum add_velocity_t { ADD_NOTHING, ADD_ABSOLUTE, ADD_PROJECTION };

	type_t			type = NONE;
	weapon_damage_t	damage, damageChargedFactor, damageChargedMax;
	float			nextSwingFactor = 1.0f;		// damage of the swings that follow at once

	weapon_anims_t	anims, animsLast, hitAnims;	// animsLast: shot that empties the clip
	bool			hasAnimsLast = false;
	weapon_anims_t	chargeAnims, cooldownAnims, farThrowAnims, farthestThrowAnims;
	float			chargeTime = 0.0f, cooldownTime = 0.5f;
	bool			chargeAmmoCheck = true, chargeUnderwaterCheck = true, chargeHolster = true;
	bool			chargeEachFire = false;		// fires when the button is released
	bool			chargeDamage = false;
	weapon_sound_t	sound, soundAdditional, hitBodySound, hitWallSound, emptySound, chargeSound, cooldownSound, pumpSound;
	bool			standardEmptySound = true;

	weapon_spread_t	spread;
	float			cycle = 0.2f, cycleLast = 0.0f, hitCycle = 0.0f;
	weapon_range_t	idleDelay = { 10.0f, 15.0f }, idleDelayEmpty;
	bool			hasIdleDelayEmpty = false;
	int				ammoPerFire = 1;
	bool			allowUnderwater = true;
	int				bullets = 1, tracerFreq = 0;
	int				burst = 0;
	float			burstInterval = 0.1f;
	bool			semiauto = false;			// not inherited by the alternative attack
	bool			secondaryAmmo = false;
	float			autoaim = 0.0f;
	bool			muzzleflash = false;
	int				volume = 0, flash = 0;
	float			delayAfterEmpty = 0.15f, delayUnderwater = 0.15f, pumpDelay = 0.0f;
	float			bulletDistance = 8192.0f;
	float			rangeModifier = 1.0f;		// share of the damage that is left after 500 units
	float			meleeDistance = 32.0f;

	weapon_range_t	punchPitch, punchYaw;
	std::vector<weapon_kick_t> kicks;
	bool			kickOnHitOnly = false;
	float			pushback = 0.0f;
	bool			pushbackVertical = false;
	weapon_shake_t	shake, hitShake;
	float			smackDelay = 0.2f;
	bool			hitDecal = true;
	bool			preventMovement = false;
	float			laserSuspend = 0.0f;
	float			switchModeDelay = 0.0f;
	int				aiSound = 0;				// bits_SOUND_*
	float			aiSoundTime = 0.2f;

	int				shells = 1;
	std::string		shellModel, shellModelAlternating;
	int				shellSound = 1;				// TE_BOUNCE_*
	bool			shellLeftSide = false;
	weapon_offset_t	shellOffset;
	int				shellAttachment = 0;		// 1-4: of the view model, instead of the offset
	weapon_range_t	shellUp = { 100.0f, 150.0f }, shellSide = { 50.0f, 70.0f }, shellForward = { 25.0f, 25.0f };
	float			shellDelay = 0.0f;

	std::string		projectile, projectileTemplate;
	std::string		projectileTemplateText;		// JSON of a template that is written in place, for the reader of templates/entities.json
	weapon_offset_t	projectileOffset;
	bool			projectilePunch = true, projectileToCross = true;
	float			projectileSpeed = 0.0f;		// 0: the usual one
	add_velocity_t	projectileAdd = ADD_NOTHING;
	float			projectileTime = -1.0f, projectileTimeMin = 0.0f;
	bool			projectileCooked = false;	// the time runs while the attack is charged
	grenade_t		grenadePhysics = GRENADE_NO;
	std::vector<weapon_offset_t> firePhases;

	std::string		spraySprite;
	weapon_offset_t	sprayOffset = { -24.0f, 0.0f, 0.0f };
	int				sprayCount = 8, spraySpeed = 210;
	float			spraySpread = 0.25f;

	const weapon_anims_t &Anims( bool last ) const { return last && hasAnimsLast ? animsLast : anims; }
	const weapon_range_t &IdleDelay( bool last ) const { return last && hasIdleDelayEmpty ? idleDelayEmpty : idleDelay; }
};

struct weapon_deploy_t
{
	int				anim = -1;
	float			duration = 0.5f, idleDelay = 1.0f;
	weapon_sound_t	sound;
};

struct weapon_reload_t
{
	struct anim_t { int anim; float chance; };

	std::vector<anim_t> anims;
	float			duration = 1.5f, attackDelay = 0.0f;
	weapon_range_t	idleDelay = { 3.0f, 3.0f };
	weapon_sound_t	sound;
	bool			waitForRecoil = false;
	float			laserSuspend = 0.0f;
	int				ammoCount = 1, ammoCountMin = 1;	// manual reload: rounds of one step
};

struct weapon_holster_t
{
	int				anim = -1, animEmpty = -1;
	float			attackDelay = 0.5f;
};

// before and after a reload
struct weapon_reload_part_t
{
	int				anim = -1;
	float			duration = 0.0f, attackDelay = 0.0f, idleDelay = 1.5f;
	weapon_sound_t	sound;
};

struct weapon_mode_switch_t
{
	int				anim = -1, endAnim = -1;
	float			attackDelay = 0.0f, bodyDelay = 0.0f, modeDelay = 0.0f, endAnimDuration = 0.0f;
};

struct weapon_recharge_t
{
	float			interval = 0.0f, delayAfterFire = 0.0f;
	bool			onlyDeployed = false;
	weapon_sound_t	sound;
};

struct weapon_template_t
{
	enum secondary_t { SECONDARY_DISABLED, SECONDARY_FIRE, SECONDARY_MODE };
	enum field_t
	{
		FIELD_VIEW_MODEL = 1<<0, FIELD_WORLD_MODEL = 1<<1, FIELD_PLAYER_MODEL = 1<<2, FIELD_ANIM_EXT = 1<<3,
		FIELD_PRIORITY = 1<<4, FIELD_MAX_CLIP = 1<<5, FIELD_AMMO = 1<<6, FIELD_AMMO2 = 1<<7, FIELD_AMOUNT = 1<<8,
		FIELD_EMPTY_SOUND = 1<<9, FIELD_WORLD_SEQUENCE = 1<<10, FIELD_SECONDARY = 1<<11
	};

	std::string		weapon;			// class
	int				fields = 0;		// set by the file
	bool			complete = false;	// all attacks are described
	bool			behavior = false;	// more than models and ammo: the attacks below replace those of the code

	std::string		viewModel, worldModel, playerModel, animExt = "onehanded";
	int				priority = 0, worldSequence = 0;
	bool			worldAnimated = false;
	int				maxClip = -1;	// -1: none
	std::string		ammo, ammo2;
	weapon_range_t	ammoAmount;
	std::vector<std::string> modelSounds;
	std::set<std::string> ignored;		// keys without effect

	// [alternative]
	weapon_fire_t	fire[2];
	weapon_recharge_t recharge[2];
	weapon_holster_t holster;
	weapon_mode_switch_t modeSwitch[2];		// [1]: back
	int				viewBody[2] = { 0, 0 };
	// [alternative][clip is empty]
	std::vector<weapon_idle_t> idle[2][2];
	weapon_deploy_t	deploy[2][2];
	weapon_reload_t	reload[2][2];
	weapon_reload_part_t startReload[2][2], endReload[2][2];
	weapon_reload_part_t reloadSubstitute[2];	// "reload" with a full clip

	secondary_t		secondary = SECONDARY_DISABLED;
	bool			autoReload = false;		// before anything else once the clip is empty
	bool			manualReload = false, manualReloadContinue = true, manualReloadRestart = false;
	bool			startInAltMode = false, exhaustible = false, preventJump = false;
	std::map<int, int> ammoToBody;

	bool			toggleLaser = false, laserStartOn = false, laserAttractsRockets = false, laserChecksRockets = false;
	float			laserScale = 1.0f;
	weapon_sound_t	laserOnSound, laserOffSound;

	int				zoomFov = 0, zoomFov2 = 0;
	bool			zoomResetOnFire = false, zoomResume = false, zoomHidesViewModel = false;
	weapon_sound_t	zoomSound, zoomSound2, unzoomSound;
	float			zoomFade = 0.0f, zoomFadeHold = 0.0f;
	int				zoomFadeColor[3] = { 0, 0, 0 }, zoomFadeAlpha = 255;
	bool			mirrorViewModel = false;

	// all sounds that the weapon plays itself
	void ForEachSound( const std::function<void( const weapon_sound_t & )> &visitor ) const;
};

class CWeaponTemplates
{
public:
	// returns false if there is no such file
	using FileReader = std::function<bool( const std::string &name, std::string &text )>;

	// base: description of the weapon as it is without a file, nullptr if there is none
	using BaseFinder = std::function<const char *( const std::string &weapon )>;

	void Clear() { m_templates.clear(); }
	// The errors of single values don't make the file unusable, they are left out.
	bool Read( std::string_view text, std::string_view fileName, bool multiplayer, const FileReader &reader, const BaseFinder &base, config::ErrorList &errors );
	// a weapon without a file, only from its base
	void AddBase( const std::string &weapon, bool multiplayer, const BaseFinder &base, config::ErrorList &errors );
	const weapon_template_t *Find( std::string_view weapon ) const;
	const std::map<std::string, weapon_template_t, config::NoCase> &Templates() const { return m_templates; }

private:
	std::map<std::string, weapon_template_t, config::NoCase> m_templates;
};
