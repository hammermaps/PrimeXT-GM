---
sidebar_position: 13
---

# Weapons of Opposing Force

PrimeXT has the code of these weapons, but not their models, sounds and HUD sprites. They come from an installed copy of Opposing Force: copy the files into the game folder. A weapon without its view model is left out, for example by `impulse 101`, and the game runs as before.

| Weapon | Ammo | Primary attack | Secondary attack | Skill values |
| --- | --- | --- | --- | --- |
| `weapon_eagle` | `357`, box `ammo_357` | Single shots | Turns the laser on and off. With the laser it is exact, but slower | `plr_eagle` |
| `weapon_m249` | `556`, box `ammo_556` | Continuous fire that pushes the player back. Exact while ducking, inexact while walking | - | `plr_556_bullet` |
| `weapon_sniperrifle` | `762`, box `ammo_762` | Single shots | Zoom | `plr_762_bullet` |
| `weapon_knife` | - | Stab | Hold for a stronger stab | `plr_knife`, `plr_knife_stab_base`, `_factor`, `_max` |
| `weapon_pipewrench` | - | Blow | Hold for a stronger blow | `plr_pipewrench`, `plr_pipewrench_wind_base`, `_factor`, `_max` |

The damage of a held attack is `base` and `factor` for each second, at most `max`.

## Notes

- The laser of the Desert Eagle does not attract the rockets of the RPG.
- Several weapons share a slot of the weapon bar. A slot has room for ten.
- `spawnobject` of [func_breakable](entities/func_breakable.md) has numbers for these weapons and their ammo.
- The world model can be changed with an [entity template](entity_templates.md), the sounds with [sound scripts](sound_scripts.md) (`Eagle`, `SniperRifle`, `Knife`, `PipeWrench`). The sounds of shots and swings are played by the client and can't be changed there.
