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
| `weapon_grapple` | - | Shoots the tongue and pulls while the button is held. Light monsters come to the player, the player comes to heavy ones. Bites close up | - | `plr_grapple` |
| `weapon_shockrifle` | `Shocks`, recharges in the hand | Shock beams. Under water, the whole charge at once: it hurts the player too | - | `plr_shockroachs`, `plr_shockroachm` (multiplayer), `plr_shockroach_discharge_factor` |
| `weapon_sporelauncher` | `spores`, plant `ammo_spore` | A spore that explodes on contact | A spore that bounces | `plr_spore`, `plr_spore_direct` |
| `weapon_displacer` | `uranium`, 20 or 60 for a shot | A ball that removes monsters | Takes the player to Xen and back | `plr_displacer_other`, `plr_displacer_radius` |
| `weapon_penguin` | `Penguins` | Throws a penguin that explodes like a hand grenade | - | `penguin_health`, `penguin_dmg_bite`, `penguin_dmg_pop`, `penguin_add_dmg_pop`, `penguin_max_dmg_pop` |

The damage of a held attack is `base` and `factor` for each second, at most `max`.

## Displacer in a map

The secondary attack of the displacer takes the player to an `info_displacer_xen_target`, with less gravity there. A second one, or a touch of the brush `trigger_xen_return`, takes the player to the `info_displacer_earth_target` that is closest to the place where the player left. Triggers turn these targets on and off, the flag `Start disabled` turns them off at the start. If there is no target, the attack fails and costs no ammo. In deathmatch, the player comes to a random spawn point instead.

## Places for the grapple

The tongue holds on to monsters, players, `ammo_spore` and walls with a texture whose name starts with `xeno_grapple`.

## Notes

- The laser of the Desert Eagle does not attract the rockets of the RPG.
- Several weapons share a slot of the weapon bar. A slot has room for ten.
- `spawnobject` of [func_breakable](entities/func_breakable.md) has numbers for these weapons and their ammo.
- The world model can be changed with an [entity template](entity_templates.md), the sounds with [sound scripts](sound_scripts.md) (`Eagle`, `SniperRifle`, `Knife`, `PipeWrench`). The other weapons use `ShockRifle`, `SporeLauncher`, `Displacer` and `Grapple`. The shots of guns and the swings of the knife and the wrench are played by the client and can't be changed there.

## Minigun and medkit

Two further weapons of halflife-featureful. They need the models `v_minigun.mdl` or `v_medkit.mdl`; without them they stay out of the game.

- `weapon_minigun` uses the 556 ammunition. It takes one second to spin up; the secondary attack keeps the barrels turning without shots, and after release they need two seconds to stop. The player walks slower while carrying it (60 % of `sv_maxspeed`, 40 % while the barrels turn).
- `weapon_medkit` heals an ally in front of the player with the primary attack and the player with the secondary one, up to `sk_plr_medkitshot` points (10) for as much medicine. The player carries at most 100 medicine. The medkit does not refill on its own in multiplayer.

