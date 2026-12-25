/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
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

// What a weapon does where its template says nothing else: the values of the usual weapon in the format of the templates.
// Only used for weapons whose template changes more than models and ammo, and for those that exist only with a template.
// Beyond the format of the files: "holster".

#include <cstring>
#include "weapon_template_base.h"

#define CASE_9MM	R"(, "shell": { "model": "models/shell.mdl", "sound_type": "shell", "offset": { "forward": 20, "up": -12, "side": 4 } })"

static const char PISTOL[] = R"({
	"view_model": "models/v_9mmhandgun.mdl", "world_model": "models/w_9mmhandgun.mdl", "player_model": "models/p_9mmhandgun.mdl", "player_anim_ext": "onehanded",
	"priority": 10, "ammo_name": "9mm", "max_clip": 15, "ammo_amount": 15,
	"deploy": { "anim": 7 },
	"idle": [ { "anim": 2, "chance": 0.3, "duration": 3.0625 }, { "anim": 0, "chance": 0.3, "duration": 3.75 }, { "anim": 1, "chance": 0.4, "duration": 2.5 } ],
	"fire": {
		"type": "bullets", "damage": 8, "anims": [3], "sound": { "waves": ["weapons/pl_gun3.wav"], "volume": [0.92, 1.0], "pitch": [98, 101] },
		"spread": 0.01, "cycle_time": 0.3, "allow_underwater": false, "muzzleflash": true, "weapon_volume": "normal", "weapon_flash": "normal", "client_punch_pitch": -2)" CASE_9MM R"(
	},
	"reload": { "anim": 6, "duration": 1.5, "idle_delay": [10, 15] }, "reload_empty": { "anim": 5 }
})";

static const char SMG[] = R"({
	"view_model": "models/v_9mmAR.mdl", "world_model": "models/w_9mmAR.mdl", "player_model": "models/p_9mmAR.mdl", "player_anim_ext": "mp5",
	"priority": 15, "ammo_name": "9mm", "max_clip": 30, "ammo_amount": 30,
	"deploy": { "anim": 4 },
	"idle": [ { "anim": 0, "chance": 0.5, "duration": 5.125 }, { "anim": 1, "chance": 0.5, "duration": 3.171 } ],
	"fire": {
		"type": "bullets", "damage": 8, "anims": [5, 6, 7], "sound": { "waves": ["weapons/hks1.wav", "weapons/hks2.wav"], "volume": [0.92, 1.0], "pitch": [94, 109] },
		"spread": "3degrees", "cycle_time": 0.1, "allow_underwater": false, "muzzleflash": true, "weapon_volume": "normal", "weapon_flash": "normal", "client_punch_pitch": [-2, 2])" CASE_9MM R"(
	},
	"reload": { "anim": 3, "duration": 1.5 }
})";

static const struct
{
	const char *weapon;
	const char *text;
} BASES[] =
{
{ "weapon_9mmhandgun", R"({
	"view_model": "models/v_9mmhandgun.mdl", "world_model": "models/w_9mmhandgun.mdl", "player_model": "models/p_9mmhandgun.mdl", "player_anim_ext": "onehanded",
	"priority": 10, "ammo_name": "9mm", "max_clip": 17,
	"deploy": { "anim": 7 }, "holster": { "anim": 8 },
	"idle": [ { "anim": 2, "chance": 0.3, "duration": 3.0625 }, { "anim": 0, "chance": 0.3, "duration": 3.75 }, { "anim": 1, "chance": 0.4, "duration": 2.5 } ],
	"idle_empty": [],
	"fire": {
		"type": "bullets", "damage": "plr_9mm_bullet", "anims": [3], "anims_last_shot": [4],
		"sound": { "waves": ["weapons/pl_gun3.wav"], "volume": [0.92, 1.0], "pitch": [98, 101] },
		"spread": 0.01, "cycle_time": 0.3, "autoaim": "10degrees", "muzzleflash": true, "weapon_volume": "normal", "weapon_flash": "normal",
		"delay_after_empty": 0.2, "client_punch_pitch": -2)" CASE_9MM R"(
	},
	"alt_fire": { "spread": 0.1, "cycle_time": 0.2, "autoaim": 0 }, "secondary_attack": "alt_fire",
	"reload": { "anim": 6, "duration": 1.5, "idle_delay": [10, 15] }, "reload_empty": { "anim": 5 }
})" },
{ "weapon_357", R"({
	"view_model": "models/v_357.mdl", "world_model": "models/w_357.mdl", "player_model": "models/p_357.mdl", "player_anim_ext": "python",
	"priority": 15, "ammo_name": "357", "max_clip": 6,
	"deploy": { "anim": 5 }, "holster": { "anim": 4, "attack_delay": 1.0 },
	"idle": [ { "anim": 0, "chance": 0.5, "duration": 2.333 }, { "anim": 6, "chance": 0.2, "duration": 2 }, { "anim": 7, "chance": 0.2, "duration": 2.933 }, { "anim": 1, "chance": 0.1, "duration": 5.667 } ],
	"fire": {
		"type": "bullets", "damage": "plr_357_bullet", "anims": [2], "sound": { "waves": ["weapons/357_shot1.wav", "weapons/357_shot2.wav"], "volume": [0.8, 0.9] },
		"spread": "1degree", "cycle_time": 0.75, "allow_underwater": false, "autoaim": "10degrees", "muzzleflash": true,
		"weapon_volume": "loud", "weapon_flash": "bright", "client_punch_pitch": -10
	},
	"switch_mode": { "attack_delay": 0.5 },
	"reload": { "anim": 3, "duration": 2 },
	"multiplayer": { "viewmodel_body": 1, "secondary_attack": "switch_mode", "zoom": { "fov": 40 } }
})" },
{ "weapon_9mmAR", R"({
	"view_model": "models/v_9mmAR.mdl", "world_model": "models/w_9mmAR.mdl", "player_model": "models/p_9mmAR.mdl", "player_anim_ext": "mp5",
	"priority": 15, "ammo_name": "9mm", "secondary_ammo_name": "ARgrenades", "max_clip": 50,
	"deploy": { "anim": 4 },
	"idle": [ { "anim": 0, "chance": 0.5, "duration": 5.125 }, { "anim": 1, "chance": 0.5, "duration": 3.171 } ],
	"fire": {
		"type": "bullets", "damage": "plr_9mmAR_bullet", "anims": [5, 6, 7], "sound": { "waves": ["weapons/hks1.wav", "weapons/hks2.wav"], "volume": [0.92, 1.0], "pitch": [94, 109] },
		"spread": "3degrees", "cycle_time": 0.1, "allow_underwater": false, "tracer_freq": 2, "autoaim": "5degrees", "muzzleflash": true,
		"weapon_volume": "normal", "weapon_flash": "normal", "client_punch_pitch": [-2, 2])" CASE_9MM R"(
	},
	"alt_fire": {
		"type": "projectile", "anims": [2], "projectile": { "name": "grenade", "offset": { "forward": 16 }, "adjust_to_cross": false },
		"sound": { "waves": ["weapons/glauncher.wav", "weapons/glauncher2.wav"], "volume": 1, "pitch": [94, 109] },
		"spread": 0, "cycle_time": 1, "idle_delay": 5, "use_secondary_ammo": true, "autoaim": 0, "muzzleflash": false,
		"weapon_flash": "bright", "delay_after_empty": 0, "client_punch_pitch": -10, "shell": { "model": null }
	},
	"secondary_attack": "alt_fire",
	"reload": { "anim": 3, "duration": 1.5 },
	"multiplayer": { "fire": { "spread": "6degrees" } }
})" },
{ "weapon_shotgun", R"({
	"view_model": "models/v_shotgun.mdl", "world_model": "models/w_shotgun.mdl", "player_model": "models/p_shotgun.mdl", "player_anim_ext": "shotgun",
	"priority": 15, "ammo_name": "buckshot", "max_clip": 8,
	"deploy": { "anim": 6 },
	"idle": [ { "anim": 9, "chance": 0.8, "duration": 5 }, { "anim": 0, "chance": 0.15, "duration": 2.222 }, { "anim": 8, "chance": 0.05, "duration": 2.222 } ],
	"fire": {
		"type": "bullets", "damage": "plr_buckshot", "anims": [1], "sound": { "waves": ["weapons/sbarrel1.wav"], "volume": [0.95, 1.0], "pitch": [93, 124] },
		"spread": "10degrees", "cycle_time": 0.75, "idle_delay": 5, "idle_delay_empty": 0.75, "allow_underwater": false, "bullet_count": 6, "autoaim": "5degrees",
		"muzzleflash": true, "weapon_volume": "loud", "weapon_flash": "normal", "pump_delay": 0.5, "pump_sound": { "waves": ["weapons/scock1.wav"], "pitch": [95, 126] },
		"bullet_distance": 2048, "client_punch_pitch": -5,
		"shell": { "model": "models/shotgunshell.mdl", "sound_type": "shotgun_shell", "offset": { "forward": 32, "up": -12, "side": 6 } }
	},
	"alt_fire": {
		"anims": [2], "sound": { "waves": ["weapons/dbarrel1.wav"], "volume": [0.98, 1.0], "pitch": [85, 116] }, "cycle_time": 1.5, "idle_delay": 6, "idle_delay_empty": 1.5,
		"ammo_per_fire": 2, "bullet_count": 12, "pump_delay": 0.95, "shell": { "count": 2 }
	},
	"secondary_attack": "alt_fire", "manual_reload": true, "reload_autostart": true,
	"start_reload": { "anim": 5, "duration": 0.7 },
	"reload": { "anim": 3, "idle_delay": 0.5, "duration": 0, "wait_for_recoil": true, "sound": { "waves": ["weapons/reload1.wav", "weapons/reload3.wav"], "pitch": [85, 114] } },
	"end_reload": { "anim": 4, "idle_delay": 1.5, "sound": { "waves": ["weapons/scock1.wav"], "pitch": [95, 124] } },
	"multiplayer": {
		"fire": { "bullet_count": 4, "spread": { "lateral": 0.08716, "vertical": 0.04362 } },
		"alt_fire": { "bullet_count": 8, "spread": { "lateral": 0.17365, "vertical": 0.04362 } }
	}
})" },
{ "weapon_crossbow", R"({
	"view_model": "models/v_crossbow.mdl", "world_model": "models/w_crossbow.mdl", "player_model": "models/p_crossbow.mdl", "player_anim_ext": "bow",
	"priority": 10, "ammo_name": "bolts", "max_clip": 5,
	"deploy": { "anim": 8 }, "deploy_empty": { "anim": 9 }, "holster": { "anim": 10, "anim_empty": 11 },
	"idle": [ { "anim": 0, "chance": 0.75, "duration": 3.033 }, { "anim": 2, "chance": 0.25, "duration": 2.7 } ],
	"idle_empty": [ { "anim": 1, "chance": 0.75, "duration": 3.033 }, { "anim": 3, "chance": 0.25, "duration": 2.7 } ],
	"fire": {
		"type": "projectile", "anims": [4], "anims_last_shot": [6], "sound": { "waves": ["weapons/xbow_fire1.wav"], "pitch": [93, 108] },
		"sound_additional": { "waves": ["weapons/xbow_reload1.wav"], "volume": [0.9, 1.0], "pitch": [93, 108] },
		"cycle_time": 0.75, "idle_delay": 5, "idle_delay_empty": 0.75, "autoaim": "2degrees", "weapon_volume": "quiet", "client_punch_pitch": -2,
		"projectile": { "name": "crossbow_bolt", "offset": { "up": -2 }, "adjust_to_cross": false }
	},
	"secondary_attack": "switch_mode", "zoom": { "fov": 20 }, "switch_mode": { "attack_delay": 1 },
	"reload": { "anim": 7, "duration": 4.5, "sound": { "waves": ["weapons/xbow_reload1.wav"], "volume": [0.95, 1.0], "pitch": [93, 108] } },
	"multiplayer": { "fire": { "projectile": { "name": "crossbow_bolt explosive" } }, "alt_fire": { "client_punch_pitch": 0 } }
})" },
{ "weapon_hornetgun", R"({
	"view_model": "models/v_hgun.mdl", "world_model": "models/w_hgun.mdl", "player_model": "models/p_hgun.mdl", "player_anim_ext": "hive",
	"priority": 15, "ammo_name": "Hornets", "max_clip": 0,
	"deploy": { "anim": 4 }, "holster": { "anim": 3 },
	"idle": [ { "anim": 0, "chance": 0.75, "duration": 3.75 }, { "anim": 1, "chance": 0.125, "duration": 2.5 }, { "anim": 2, "chance": 0.125, "duration": 2.1875 } ],
	"fire": {
		"type": "projectile", "anims": [5], "sound": ["agrunt/ag_fire1.wav", "agrunt/ag_fire2.wav", "agrunt/ag_fire3.wav"], "use_standard_empty_sound": false,
		"cycle_time": 0.25, "weapon_volume": "quiet", "weapon_flash": "dim", "client_punch_pitch": [0, 2],
		"projectile": { "name": "hornet", "offset": { "forward": 16, "side": 8, "up": -12 }, "respect_punchangle": false, "adjust_to_cross": false }
	},
	"alt_fire": {
		"cycle_time": 0.1, "weapon_volume": "normal",
		"projectile": { "name": "hornet dart", "adjust_to_cross": true, "fire_phase_offsets": { "type": "square", "start_angle": 90, "count": 8, "distance": 8 } }
	},
	"secondary_attack": "alt_fire", "recharge": { "interval": 0.5 },
	"multiplayer": { "recharge": { "interval": 0.3 } }
})" },
{ "weapon_handgrenade", R"({
	"view_model": "models/v_grenade.mdl", "world_model": "models/w_grenade.mdl", "player_model": "models/p_grenade.mdl", "player_anim_ext": "crowbar",
	"priority": 5, "ammo_name": "Hand Grenade", "max_clip": 0, "exhaustible": true,
	"deploy": { "anim": 7 }, "holster": { "anim": 6 },
	"idle": [ { "anim": 0, "chance": 0.75, "duration": [10, 15] }, { "anim": 1, "chance": 0.25, "duration": 2.5 } ],
	"fire": {
		"type": "projectile", "anims": [3], "cycle_time": 0.5, "idle_delay": 0.5, "charge_anims": [2], "charge_time": 0.5, "charge_allow_holster": false, "charge_each_fire": true,
		"cooldown_anims": [7], "cooldown_time": 0.5,
		"projectile": { "name": "hand grenade", "offset": { "forward": 16 }, "add_player_velocity": "absolute", "time": 3, "cooked": true, "grenade_physics": "auto",
			"far_throw_anims": [4], "farthest_throw_anims": [5] }
	}
})" },
{ "weapon_rpg", R"({
	"view_model": "models/v_rpg.mdl", "world_model": "models/w_rpg.mdl", "player_model": "models/p_rpg.mdl", "player_anim_ext": "rpg",
	"priority": 20, "ammo_name": "rockets", "max_clip": 1,
	"deploy": { "anim": 5 }, "deploy_empty": { "anim": 7 }, "holster": { "anim": 4 },
	"idle": [ { "anim": 0, "duration": 6 } ], "idle_empty": [ { "anim": 8, "duration": 6 } ],
	"alt_idle": [ { "anim": 0, "chance": 0.75, "duration": 6 }, { "anim": 1, "chance": 0.25, "duration": 6.1 } ],
	"alt_idle_empty": [ { "anim": 8, "chance": 0.75, "duration": 6 }, { "anim": 9, "chance": 0.25, "duration": 6.1 } ],
	"fire": {
		"type": "projectile", "anims": [3], "weapon_volume": "loud", "weapon_flash": "bright", "delay_after_empty": 0.2, "cycle_time": 1.5, "idle_delay": 1.5, "client_punch_pitch": -5,
		"sound": { "waves": ["weapons/rocketfire1.wav"], "volume": 0.9 }, "sound_additional": { "waves": ["weapons/glauncher.wav"], "volume": 0.7 },
		"projectile": { "name": "rpg_rocket", "offset": { "forward": 16, "side": 8, "up": -8 }, "respect_punchangle": false, "adjust_to_cross": false, "add_player_velocity": "projection" }
	},
	"reload": { "anim": 2, "duration": 2, "idle_delay": [10, 15], "laser_suspend_time": 2.1 },
	"secondary_attack": "switch_mode", "switch_mode": { "attack_delay": 0.2 }, "switch_mode_common": { "toggle_laser_spot": true },
	"laser_spot": { "start_on": true, "attract_rockets": true, "check_active_rockets": true }
})" },
{ "weapon_crowbar", R"({
	"view_model": "models/v_crowbar.mdl", "world_model": "models/w_crowbar.mdl", "player_model": "models/p_crowbar.mdl", "player_anim_ext": "crowbar",
	"priority": 0, "deploy": { "anim": 1 }, "holster": { "anim": 2 },
	"idle": [ { "anim": 0, "chance": 1, "duration": 2.8 } ],
	"fire": {
		"type": "melee", "damage": "plr_crowbar", "subsequent_swing_dmg_factor": 0.5, "anims": [4, 5, 7], "hit_anims": [6, 8], "sound": "weapons/cbar_miss1.wav",
		"cycle_time": 0.5, "hit_cycle_time": 0.25, "idle_delay": [6, 10], "hit_body_sound": ["weapons/cbar_hitbod1.wav", "weapons/cbar_hitbod2.wav", "weapons/cbar_hitbod3.wav"],
		"hit_wall_sound": { "waves": ["weapons/cbar_hit1.wav", "weapons/cbar_hit2.wav"], "pitch": [98, 101] }
	}
})" },
{ "weapon_eagle", R"({
	"view_model": "models/v_desert_eagle.mdl", "world_model": "models/w_desert_eagle.mdl", "player_model": "models/p_desert_eagle.mdl", "player_anim_ext": "onehanded",
	"priority": 15, "ammo_name": "357", "max_clip": 7,
	"deploy": { "anim": 9 }, "holster": { "anim": 10 },
	"idle": [ { "anim": 0, "chance": 0.3, "duration": 2.5 }, { "anim": 1, "chance": 0.3, "duration": 2.5 }, { "anim": 2, "chance": 0.4, "duration": 1.63 } ], "idle_empty": [],
	"alt_idle": [ { "anim": 4, "chance": 0.5, "duration": 2 }, { "anim": 3, "chance": 0.5, "duration": 2.5 } ], "alt_idle_empty": [],
	"fire": {
		"type": "bullets", "damage": "plr_eagle", "anims": [5], "anims_last_shot": [6], "sound": { "waves": ["weapons/desert_eagle_fire.wav"], "volume": [0.92, 1.0], "pitch": [98, 101] },
		"spread": 0.1, "cycle_time": 0.22, "allow_underwater": false, "autoaim": "10degrees", "muzzleflash": true, "weapon_volume": "normal", "weapon_flash": "normal",
		"delay_after_empty": 0.2, "client_punch_pitch": -4, "laser_suspend_time": 0.6,
		"shell": { "model": "models/shell.mdl", "sound_type": "shell", "offset": { "forward": 18, "up": -9, "side": 9 } }
	},
	"alt_fire": { "spread": 0.001, "cycle_time": 0.5 },
	"secondary_attack": "switch_mode", "switch_mode": { "attack_delay": 0.5 }, "switch_mode_common": { "toggle_laser_spot": true },
	"reload": { "anim": 8, "duration": 1.5, "idle_delay": [10, 15], "laser_suspend_time": 1.6 }, "reload_empty": { "anim": 7 },
	"laser_spot": { "scale": 0.5, "activation_sound": "weapons/desert_eagle_sight.wav", "deactivation_sound": "weapons/desert_eagle_sight2.wav" }
})" },
{ "weapon_m249", R"({
	"view_model": "models/v_saw.mdl", "world_model": "models/w_saw.mdl", "player_model": "models/p_saw.mdl", "player_anim_ext": "mp5",
	"priority": 15, "ammo_name": "556", "max_clip": 50,
	"deploy": { "anim": 5 }, "holster": { "anim": 4 },
	"idle": [ { "anim": 0, "chance": 0.8, "duration": 5 }, { "anim": 1, "chance": 0.2, "duration": 6.2 } ],
	"fire": {
		"type": "bullets", "damage": "plr_556_bullet", "anims": [6, 7, 8], "sound": { "waves": ["weapons/saw_fire1.wav"], "pitch": [94, 109] },
		"spread": [ { "conditions": { "ducking": true }, "spread": "2degrees" }, { "conditions": { "moving": true }, "spread": "10degrees" }, { "spread": "4degrees" } ],
		"cycle_time": 0.067, "idle_delay": 0.2, "allow_underwater": false, "autoaim": "5degrees", "muzzleflash": true, "weapon_volume": "normal", "weapon_flash": "normal",
		"client_punch_pitch": [-2, 2], "client_punch_yaw": [-1, 1], "pushback_force": 35,
		"shell": { "model": "models/saw_shell.mdl", "model_alternating": "models/saw_link.mdl", "sound_type": "shell", "offset": { "forward": 28, "up": -24, "side": 4 } }
	},
	"reload": { "anim": 2, "duration": 1.33, "idle_delay": 3.78 }, "end_reload": { "anim": 3, "attack_delay": 2.4, "idle_delay": 2.4 },
	"ammo_to_viewmodel_body": { "0": 8, "1": 8, "2": 7, "3": 6, "4": 5, "5": 4, "6": 3, "7": 2, "8": 1 },
	"multiplayer": { "fire": { "pushback_vertical": true,
		"spread": [ { "conditions": { "ducking": true }, "spread": "3degrees" }, { "conditions": { "moving": true }, "spread": "15degrees" }, { "spread": "6degrees" } ] } }
})" },
{ "weapon_sniperrifle", R"({
	"view_model": "models/v_m40a1.mdl", "world_model": "models/w_m40a1.mdl", "player_model": "models/p_m40a1.mdl", "player_anim_ext": "bow",
	"priority": 10, "ammo_name": "762", "max_clip": 5,
	"deploy": { "anim": 0 }, "holster": { "anim": 8, "attack_delay": 0.25 },
	"idle": [ { "anim": 1, "duration": 4.22 } ], "idle_empty": [ { "anim": 7, "duration": 5 } ],
	"fire": {
		"type": "bullets", "damage": "plr_762_bullet", "anims": [2], "anims_last_shot": [3], "sound": { "waves": ["weapons/sniper_fire.wav"], "volume": [0.9, 1.0], "pitch": [98, 101] },
		"spread": 0.001, "cycle_time": 1.75, "idle_delay": 1.79, "allow_underwater": false, "autoaim": "2degrees", "muzzleflash": true,
		"weapon_volume": "loud", "weapon_flash": "bright", "delay_after_empty": 0.2, "client_punch_pitch": -5
	},
	"secondary_attack": "switch_mode", "switch_mode": { "attack_delay": 0.5 }, "zoom": { "fov": 18, "sound": "weapons/sniper_zoom.wav" },
	"reload": { "anim": 6, "duration": 2.353 }, "reload_empty": { "anim": 4, "idle_delay": 2.353 }, "end_reload_empty": { "anim": 5, "attack_delay": 1.815, "idle_delay": 1.815 }
})" },
{ "weapon_pipewrench", R"({
	"view_model": "models/v_pipe_wrench.mdl", "world_model": "models/w_pipe_wrench.mdl", "player_model": "models/p_pipe_wrench.mdl", "player_anim_ext": "crowbar",
	"priority": 0, "deploy": { "anim": 3 }, "holster": { "anim": 4 },
	"idle": [ { "anim": 0, "chance": 0.3, "duration": 2 }, { "anim": 1, "chance": 0.6, "duration": 3 }, { "anim": 2, "chance": 0.1, "duration": 3 } ],
	"fire": {
		"type": "melee", "damage": "plr_pipewrench", "subsequent_swing_dmg_factor": 0.5, "anims": [6, 8, 10], "hit_anims": [5, 7, 9],
		"sound": ["weapons/pwrench_miss1.wav", "weapons/pwrench_miss2.wav"], "cycle_time": 0.75, "hit_cycle_time": 0.5, "idle_delay": 5,
		"hit_body_sound": ["weapons/pwrench_hitbod1.wav", "weapons/pwrench_hitbod2.wav", "weapons/pwrench_hitbod3.wav"],
		"hit_wall_sound": { "waves": ["weapons/pwrench_hit1.wav", "weapons/pwrench_hit2.wav"], "pitch": [98, 101] }
	},
	"alt_fire": {
		"damage": "plr_pipewrench_wind_base", "damage_charged_factor": "plr_pipewrench_wind_factor", "damage_charged_max": "plr_pipewrench_wind_max", "charged_attack": true,
		"anims": [13], "hit_anims": [12], "charge_anims": [11], "charge_time": 1, "cycle_time": 1.1, "sound": "weapons/pwrench_big_miss.wav",
		"hit_body_sound": ["weapons/pwrench_big_hitbod1.wav", "weapons/pwrench_big_hitbod2.wav"],
		"kickback": { "vertical": 2, "vertical_max": 4 }, "kickback_on_hit_only": true, "smack_delay": 0.13
	},
	"secondary_attack": "alt_fire"
})" },
{ "weapon_knife", R"({
	"view_model": "models/v_knife.mdl", "world_model": "models/w_knife.mdl", "player_model": "models/p_knife.mdl", "player_anim_ext": "crowbar",
	"priority": 0, "deploy": { "anim": 1 }, "holster": { "anim": 2 },
	"idle": [ { "anim": 0, "chance": 0.1, "duration": 2.8 }, { "anim": 9, "chance": 0.4, "duration": 5.333 }, { "anim": 10, "chance": 0.5, "duration": 5.333 } ],
	"fire": {
		"type": "melee", "damage": "plr_knife", "anims": [4, 5, 7], "hit_anims": [6, 8], "sound": ["weapons/knife1.wav", "weapons/knife2.wav", "weapons/knife3.wav"],
		"cycle_time": 0.5, "hit_cycle_time": 0.25, "idle_delay": 5, "hit_body_sound": ["weapons/knife_hit_flesh1.wav", "weapons/knife_hit_flesh2.wav"],
		"hit_wall_sound": { "waves": ["weapons/knife_hit_wall1.wav", "weapons/knife_hit_wall2.wav"], "pitch": [98, 101] }
	},
	"alt_fire": {
		"damage": "plr_knife_stab_base", "damage_charged_factor": "plr_knife_stab_factor", "damage_charged_max": "plr_knife_stab_max", "charged_attack": true,
		"anims": [12], "hit_anims": [], "charge_anims": [11], "charge_time": 0.8, "cycle_time": 0.9, "smack_delay": 0.13, "hit_decal": false
	},
	"secondary_attack": "alt_fire"
})" },
{ "weapon_shockrifle", R"({
	"view_model": "models/v_shock.mdl", "world_model": "models/w_shock_rifle.mdl", "player_model": "models/p_shock.mdl", "player_anim_ext": "bow",
	"priority": 15, "ammo_name": "Shocks", "max_clip": 0, "world_model_animated": true,
	"deploy": { "anim": 2 }, "holster": { "anim": 3 },
	"idle": [ { "anim": 4, "chance": 0.8, "duration": 3.3 }, { "anim": 0, "chance": 0.2, "duration": 3.3 } ],
	"fire": {
		"type": "projectile", "anims": [1], "sound": "weapons/shock_fire.wav", "use_standard_empty_sound": false, "cycle_time": 0.2, "idle_delay": 0.33, "autoaim": "10degrees",
		"weapon_volume": "quiet", "weapon_flash": "dim", "projectile": { "name": "shock_beam", "offset": { "forward": 8, "side": 9, "up": -7 } }
	},
	"recharge": { "interval": 0.5, "delay_after_fire": 1, "only_when_deployed": true, "sound": "weapons/shock_recharge.wav" },
	"multiplayer": { "fire": { "cycle_time": 0.1 }, "recharge": { "interval": 0.25 } }
})" },
{ "weapon_sporelauncher", R"({
	"view_model": "models/v_spore_launcher.mdl", "world_model": "models/w_spore_launcher.mdl", "player_model": "models/p_spore_launcher.mdl", "player_anim_ext": "rpg",
	"priority": 20, "ammo_name": "spores", "max_clip": 5, "world_model_animated": true,
	"deploy": { "anim": 7 }, "holster": { "anim": 6 },
	"idle": [ { "anim": 0, "chance": 0.75, "duration": 2 }, { "anim": 8, "chance": 0.2, "duration": 4 },
		{ "anim": 1, "chance": 0.05, "duration": 4, "sound": { "waves": ["weapons/splauncher_pet.wav"], "volume": 0.7, "channel": "item" } } ],
	"fire": {
		"type": "projectile", "anims": [5], "sound": { "waves": ["weapons/splauncher_fire.wav"], "volume": 0.9 }, "use_standard_empty_sound": false,
		"cycle_time": 0.5, "idle_delay": 0.5, "autoaim": "10degrees", "weapon_volume": "loud", "weapon_flash": "bright", "client_punch_pitch": -3,
		"projectile": { "name": "spore rocket", "offset": { "forward": 16, "side": 8, "up": -8 }, "respect_punchangle": false },
		"spray": { "visual": { "sprite": "sprites/tinyspit.spr" }, "offset": { "up": -20, "side": 8, "forward": 16 }, "count": 8, "speed": 210, "spread": 0.25 }
	},
	"alt_fire": { "projectile": { "name": "spore bouncy" }, "sound": { "waves": ["weapons/splauncher_altfire.wav"], "volume": 0.9 } },
	"secondary_attack": "alt_fire", "manual_reload": true, "reload_autostart": true,
	"start_reload": { "anim": 2, "duration": 0.7 },
	"reload": { "anim": 3, "idle_delay": 1, "duration": 0, "wait_for_recoil": true, "sound": { "waves": ["weapons/splauncher_reload.wav"], "volume": 0.7 } },
	"end_reload": { "anim": 4, "idle_delay": 0.8 }
})" },
{ "weapon_uzi", R"({
	"view_model": "models/v_uzi.mdl", "world_model": "models/w_uzi.mdl", "player_model": "models/p_uzi.mdl", "player_anim_ext": "mp5",
	"priority": 15, "ammo_name": "9mm", "max_clip": 32, "ammo_amount": 32,
	"deploy": { "anim": 4, "duration": 1.28 },
	"idle": [ { "anim": 0, "chance": 0.6, "duration": 2.8 }, { "anim": 1, "chance": 0.1, "duration": 6.73 }, { "anim": 2, "chance": 0.3, "duration": 5 } ],
	"fire": {
		"type": "bullets", "damage": "plr_uzi", "anims": [5], "sound": { "waves": ["weapons/uzi/shoot1.wav", "weapons/uzi/shoot2.wav", "weapons/uzi/shoot3.wav"], "pitch": [94, 109] },
		"spread": "3degrees", "cycle_time": 0.1, "allow_underwater": false, "tracer_freq": 2, "autoaim": "5degrees", "muzzleflash": true,
		"weapon_volume": "normal", "weapon_flash": "normal", "client_punch_pitch": [-2, 2])" CASE_9MM R"(
	},
	"reload": { "anim": 3, "duration": 2.5 }
})" },
// the classes that only exist with a template
{ "weapon_melee", R"({
	"view_model": "models/v_crowbar.mdl", "world_model": "models/w_crowbar.mdl", "player_model": "models/p_crowbar.mdl", "player_anim_ext": "crowbar",
	"priority": 0, "deploy": { "anim": 1 },
	"fire": {
		"type": "melee", "damage": 10, "anims": [4, 5, 7], "hit_anims": [6, 8], "sound": "weapons/cbar_miss1.wav", "cycle_time": 0.5,
		"hit_body_sound": ["weapons/cbar_hitbod1.wav", "weapons/cbar_hitbod2.wav", "weapons/cbar_hitbod3.wav"],
		"hit_wall_sound": { "waves": ["weapons/cbar_hit1.wav", "weapons/cbar_hit2.wav"], "pitch": [98, 101] }
	}
})" },
{ "weapon_pistol", PISTOL },
{ "weapon_pistol2", PISTOL },
{ "weapon_smg", SMG },
{ "weapon_smg2", SMG },
{ "weapon_rifle", SMG },
{ "weapon_rifle2", SMG },
{ "weapon_shotgun2", R"({
	"view_model": "models/v_shotgun.mdl", "world_model": "models/w_shotgun.mdl", "player_model": "models/p_shotgun.mdl", "player_anim_ext": "shotgun",
	"priority": 15, "ammo_name": "buckshot", "max_clip": 8, "ammo_amount": 8,
	"deploy": { "anim": 6 },
	"idle": [ { "anim": 9, "chance": 0.8, "duration": 5 }, { "anim": 0, "chance": 0.15, "duration": 2.222 }, { "anim": 8, "chance": 0.05, "duration": 2.222 } ],
	"fire": {
		"type": "bullets", "damage": 5, "anims": [1], "sound": { "waves": ["weapons/sbarrel1.wav"], "volume": [0.95, 1.0], "pitch": [93, 124] },
		"spread": "10degrees", "cycle_time": 0.75, "idle_delay": 5, "allow_underwater": false, "bullet_count": 6, "muzzleflash": true,
		"weapon_volume": "loud", "weapon_flash": "normal", "bullet_distance": 2048, "client_punch_pitch": -5,
		"shell": { "model": "models/shotgunshell.mdl", "sound_type": "shotgun_shell", "offset": { "forward": 32, "up": -12, "side": 6 } }
	},
	"manual_reload": true, "reload_autostart": true,
	"start_reload": { "anim": 5, "duration": 0.7 },
	"reload": { "anim": 3, "idle_delay": 0.5, "duration": 0, "wait_for_recoil": true, "sound": { "waves": ["weapons/reload1.wav", "weapons/reload3.wav"], "pitch": [85, 114] } },
	"end_reload": { "anim": 4, "idle_delay": 1.5 }
})" },
{ "weapon_sniperrifle2", R"({
	"view_model": "models/v_m40a1.mdl", "world_model": "models/w_m40a1.mdl", "player_model": "models/p_m40a1.mdl", "player_anim_ext": "bow",
	"priority": 10, "ammo_name": "762", "max_clip": 5, "ammo_amount": 5,
	"deploy": { "anim": 0 }, "idle": [ { "anim": 1, "duration": 4.22 } ],
	"fire": {
		"type": "bullets", "damage": 40, "anims": [2], "sound": { "waves": ["weapons/sniper_fire.wav"], "volume": [0.9, 1.0], "pitch": [98, 101] },
		"spread": 0.001, "cycle_time": 1.75, "idle_delay": 1.79, "allow_underwater": false, "muzzleflash": true, "weapon_volume": "loud", "weapon_flash": "bright", "client_punch_pitch": -5
	},
	"secondary_attack": "switch_mode", "switch_mode": { "attack_delay": 0.5 }, "zoom": { "fov": 18, "sound": "weapons/sniper_zoom.wav" },
	"reload": { "anim": 6, "duration": 2.353 }
})" },
{ "weapon_throwable", R"({
	"view_model": "models/v_grenade.mdl", "world_model": "models/w_grenade.mdl", "player_model": "models/p_grenade.mdl", "player_anim_ext": "crowbar",
	"priority": 5, "ammo_name": "Hand Grenade", "max_clip": 0, "ammo_amount": 1, "exhaustible": true,
	"deploy": { "anim": 7 }, "idle": [ { "anim": 0, "chance": 0.75, "duration": [10, 15] }, { "anim": 1, "chance": 0.25, "duration": 2.5 } ],
	"fire": {
		"type": "projectile", "anims": [3], "cycle_time": 0.5, "idle_delay": 0.5, "charge_anims": [2], "charge_time": 0.5, "charge_each_fire": true, "cooldown_anims": [7], "cooldown_time": 0.5,
		"projectile": { "name": "hand grenade", "offset": { "forward": 16 }, "add_player_velocity": "absolute", "time": 3, "cooked": true, "grenade_physics": "auto" }
	}
})" },
};

const char *WeaponTemplate_Base( const std::string &weapon )
{
	for( const auto &base : BASES )
	{
		if( weapon == base.weapon )
			return base.text;
	}
	return nullptr;
}
