# env_blowercannon

Fires projectiles from its place or another one.

- **`Position`** (`position`), **`Direction`** (`direction`) - Values or names of entities, see [map values](../map_values.md). Without a direction it fires at `Target`, without a target along its angles
- **`Z offset`** (`zoffset`) - Added to the direction
- **`Owner`** (`projectile_owner`) - The projectile doesn't collide with this entity, and it gets the kills
- **`Projectile`** (`projectile_name`) - `rpg_rocket`, `rpg_rocket straight`, `grenade`, `hand grenade`, `grenaderound`, `crossbow_bolt`, `crossbow_bolt explosive`, `hornet`, `hornet dart`, `squidspit`, `squidtoxicspit`, `nail`, `flyball`, `gonomeguts`, `pitdronespike`, `charged_bolt`, `env_genewormcloud`, `bmortar`, `controller_energy_ball`, `hvr_rocket`, `spore`, `spore bouncy`, `spore rocket`, `shock_beam`, `displacer_ball` or `mortar_shell`. The console names an unknown projectile when the map loads
- **`Speed`** (`speed`) - 0 is the usual speed of the projectile
- **`Time until a grenade explodes`** (`detonation_delay`)
- **`Fire type`** (`firetype`) - *On and off* fires every `Delay between shots` seconds, *One shot* fires once each time

Flag **`No delay before the first shot`** (32).
