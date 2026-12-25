---
sidebar_position: 29
---

# Weapon Templates

The optional file `templates/weapons.json` in the game folder changes weapons without new code: models, sounds, animations, damage, ammo, reload, zoom, laser and more. It also describes new weapons. The format is that of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful), its ready-made files work here.

```json
{
    "weapon_9mmhandgun": {
        "alt_fire": { "cycle_time": 0.5, "burst": 3, "burst_interval": 0.1, "spread": 0.03 }
    },
    "weapon_shotgun": { "max_clip": 6, "view_model": "models/v_my_shotgun.mdl" },
    "weapon_pistol": "my_pistol"
}
```

A text in place of the description is the name of a file, here `templates/weapons/my_pistol.json`. What the file doesn't set stays as it is. `"from_scratch": true` starts with an empty weapon: only models, idle and deploy animations of the usual weapon remain. The part `"multiplayer"` of a description only counts in multiplayer.

The file is read for every map. The console reports mistakes with the place in the file. `dump_weapon_templates` shows all templates and the keys without effect (needs `developer 1`).

## Which weapons

| Weapons | What can be changed |
| --- | --- |
| `weapon_9mmhandgun`, `weapon_357`, `weapon_9mmAR`, `weapon_shotgun`, `weapon_crossbow`, `weapon_rpg`, `weapon_hornetgun`, `weapon_handgrenade`, `weapon_crowbar`, `weapon_eagle`, `weapon_m249`, `weapon_sniperrifle`, `weapon_knife`, `weapon_pipewrench`, `weapon_shockrifle`, `weapon_sporelauncher`, `weapon_uzi` | Everything |
| `weapon_melee`, `weapon_pistol`, `weapon_pistol2`, `weapon_smg`, `weapon_smg2`, `weapon_rifle`, `weapon_rifle2`, `weapon_shotgun2`, `weapon_sniperrifle2`, `weapon_throwable` | New weapons. They only exist in the game if the file describes them, with all models. The name doesn't restrict what the weapon does |
| `weapon_gauss`, `weapon_egon`, `weapon_satchel`, `weapon_tripmine`, `weapon_snark`, `weapon_grapple`, `weapon_displacer`, `weapon_penguin` | Models, `player_anim_ext`, `priority`, ammo, `empty_sound`, and `"secondary_attack": "disabled"`. Everything with `from_scratch` |

A new weapon also needs `sprites/weapon_<name>.txt` for the display.

## Common keys

| Key | Meaning |
| --- | --- |
| `view_model`, `world_model`, `player_model` | Models in the hand, on the ground and on the player |
| `player_anim_ext` | Animations of the player, for example `onehanded`, `mp5`, `shotgun` |
| `world_model_sequence`, `world_model_animated` | Animation on the ground |
| `priority` | A higher one is selected first |
| `max_clip` | Size of the clip, 0 for none |
| `ammo_name`, `secondary_ammo_name` | Types of ammo, also new ones. With `null` for the first and a clip, the reserve is endless |
| `ammo_amount` | Ammo of a weapon that lies on the ground, a number or a range |
| `exhaustible` | The weapon is gone together with its ammo |
| `model_sounds` | Sounds that the animations of the view model play |
| `empty_sound`, `use_standard_empty_sound` | Sound without ammo |
| `viewmodel_body`, `viewmodel_body_alt`, `ammo_to_viewmodel_body` | Body of the view model, also by the number of rounds |
| `mirror_viewmodel` | For models for the left hand |
| `prevent_jump` | No jumps while the weapon is held |
| `idle` | List of `anim`, `chance`, `duration`, `sound` |
| `deploy` | `anim`, `duration`, `idle_delay`, `sound` |
| `holster` | `anim`, `anim_empty`, `attack_delay` |
| `recharge` | `interval`, `delay_after_fire`, `only_when_deployed`, `sound`: the ammo comes back by itself |
| `secondary_attack` | `disabled`, `alt_fire` (own attack) or `switch_mode` (changes how the first attack works) |

`idle`, `deploy`, `reload`, `start_reload` and `end_reload` also exist with `_empty` for an empty clip and with `alt_` for the second mode, for example `alt_reload_empty`.

A sound is a file, a list of files or an object with `waves`, `volume`, `pitch`, `attenuation`, `channel` and `looped`. Volume and pitch can be ranges like `[94, 109]`.

## Attacks

`fire` is the first attack. `alt_fire` is the second attack or the first one in the second mode. It takes over everything from `fire` that it doesn't set itself, except `semiauto`.

| Key | Meaning |
| --- | --- |
| `type` | `bullet`, `melee` or `projectile` |
| `damage` | Number, range, name of a skill value such as `plr_9mm_bullet`, or an object with `damage` and `type` |
| `anims`, `anims_last_shot` | Animations, one is picked at random. The second list is for the shot that empties the clip |
| `sound`, `sound_additional` | Sounds of the shot |
| `cycle_time`, `cycle_time_last_shot`, `idle_delay`, `idle_delay_empty` | Time until the next shot and until the idle animation |
| `ammo_per_fire`, `use_secondary_ammo`, `allow_underwater`, `delay_after_empty`, `delay_underwater` | Ammo and water |
| `semiauto` | One shot for each press of the button |
| `burst`, `burst_interval` | Several shots for one press |
| `muzzleflash`, `weapon_volume` (`quiet`, `normal`, `loud`), `weapon_flash` (`dim`, `normal`, `bright`), `extra_ai_sound` | Light, and what monsters notice |
| `client_punch_pitch`, `client_punch_yaw`, `kickback`, `kickback_on_hit_only`, `pushback_force`, `pushback_vertical`, `shake` | Recoil |
| `shell` | `model`, `model_alternating`, `count`, `offset` (`forward`, `side`, `up` or `attachment`), `velocity`, `sound_type` (`shell`, `shotgun_shell`, `null`), `left_side`, `eject_delay` |
| `spray` | Sprites at the muzzle: `visual`, `offset`, `count`, `speed`, `spread` |
| `pump_sound`, `pump_delay` | Sound some time after the shot |
| `autoaim` | For example `"10degrees"` |

### Bullets

`bullet_count`, `bullet_distance`, `tracer_freq` (every how many bullets), and `range_modifier`: the share of the damage that is left after 500 units.

`spread` is a number, for example `"3degrees"`, an object with `lateral` and `vertical`, or a list with `conditions` (`in_air`, `ducking`, `moving`) of which the first that fits counts. A spread that grows with every shot has `inaccuracy`, `max_inaccuracy`, `factor`, `type` (`cubic`, `quadratic`, `recovering`), `inaccuracy_shift`, `recovery_time` and a list `spread` with `base` and `factor`.

`kickback` works the same way: `vertical`, `lateral`, `vertical_modifier`, `lateral_modifier` (for every shot in a row), `vertical_max`, `lateral_max`.

### Blows

`melee_distance`, `hit_anims`, `hit_body_sound`, `hit_wall_sound`, `hit_cycle_time`, `subsequent_swing_dmg_factor`, `hit_shake`, `hit_decal`, `smack_delay`.

### Projectiles

`projectile` has these keys:

| Key | Meaning |
| --- | --- |
| `name` | As for [`env_blowercannon`](./entities/env_blowercannon.md) |
| `speed`, `offset`, `respect_punchangle`, `adjust_to_cross` | Start. `adjust_to_cross` aims at what is under the crosshair |
| `add_player_velocity` | `true`, or `projection` for only the share in the direction of the shot |
| `time`, `time_min`, `cooked` | Time until the explosion. `cooked`: it runs while the attack is charged |
| `grenade_physics` | `anniversary` or `classic`: throws go further when looking up |
| `far_throw_anims`, `farthest_throw_anims` | Animations for wide throws |
| `fire_phase_offsets` | Several muzzles in turn |
| `ent_template` | [Template](./entity_templates.md) of the projectile, by name or as an object |

### Charged attacks

`charge_time`, `charge_anims` and `charge_sound` come before the attack, `cooldown_time`, `cooldown_anims` and `cooldown_sound` after it. The attack then lasts while the button is held, like a minigun. With `charge_each_fire` it comes when the button is released, like a grenade. With `charged_attack` the damage also grows: by `damage_charged_factor` for every second up to `damage_charged_max`. `charge_allow_holster`, `charge_ammo_check` and `charge_underwater_check` are the conditions, `prevent_movement` holds the player in place.

## Reload

`reload` has `anim` (also a list with `chance`), `duration`, `attack_delay`, `idle_delay`, `sound`, `wait_for_recoil` and `laser_suspend_time`. With `reload_autostart` an attack with an empty clip reloads.

`manual_reload` loads single rounds, like a shotgun: `start_reload`, then `reload` for every `ammo_count` rounds (only if at least `ammo_count_min` are left), then `end_reload`. As an object it has `continue_on_deploy` and `restart_on_deploy`. `reload_substitute` is an animation for the button when the clip is full.

## Modes, zoom and laser

`switch_mode` and `switch_mode_back` have `anim`, `attack_delay`, `body_switch_delay`, `mode_switch_delay`, `end_anim` and `end_anim_duration`. One press of the button switches once. `start_in_alt_mode` starts with the second mode.

`zoom` has `fov`, `fov2` (second step), `reset_on_fire`, `resume_after_reset`, `hide_viewmodel`, `sound`, `sound2`, `unzoom_sound` and `fade`.

`switch_mode_common` with `toggle_laser_spot` turns a laser on and off. `laser_spot` has `start_on`, `scale`, `activation_sound`, `deactivation_sound`, `attract_rockets` (rockets of the RPG follow it) and `check_active_rockets` (the weapon stays in the hand until they have hit).

## Differences to Half-Life Featureful

- No effect: `gunsmoke`, `dropammo`, `tool`, `iron_sight`, `player_maxspeed`, `viewmodel_beams`, `print_message`.
- `weapon_tool`, `weapon_medkit` and `weapon_minigun` don't exist yet.
- Weapons with own code have no animations and times in their templates.
- The position in the weapon list is fixed.
