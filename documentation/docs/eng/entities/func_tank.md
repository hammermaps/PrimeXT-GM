# func_tank, func_tanklaser, func_tankrocket, func_tankmortar

Guns made of brushes. They aim by themselves while they are active, a player uses them with `func_tankcontrols`, or a `scripted_tanksequence` controls them. This page describes the less common keys.

- **`(Team) Master`** (`master`) - The player can only take the gun if this master allows it
- **`Fire Master`** (`firemaster`) - The gun only fires if this master allows it
- **`Extra barrels`** (`extra_barrels`) - Name of other guns that turn and fire with this one. They use their own ammunition, rate of fire, barrel position and `Fire Master`, and need no flags
- **`Trigger when firing`** (`m_iszLocusFire`) - Triggered with each shot. For the target, `*locus` is the end of the barrel and its direction, see [map values](../map_values.md)
- **`Bullet count`** (`bulletCount`) - The gun is empty after this number of shots, 0 is unlimited
- **`Loudness for monsters`** (`player_weapon_volume`) - When a player fires. 0 is the usual loudness, -1 is silent
- **`Render mode of the smoke`** (`smokerendermode`)

Flags:

- **`Laser Spot`** (64) - Shows a red dot where the gun points. Rockets that aren't straight follow it
- **`Smoke when empty`** (256), **`Smoke at origin`** (512) - Smoke after the last shot, at the barrel or at the origin

## func_tankrocket

- **`Projectile`** (`projectile_name`) - What the gun fires, see [env_blowercannon](env_blowercannon.md)
- **`Speed`** (`projectile_speed`) - 0 is the usual speed of the projectile
- **`Time until a grenade explodes`** (`detonation_delay`)
