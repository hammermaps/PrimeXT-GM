# trigger_hurt_remote

Hurts or heals entities by name or class, no matter where they are.

## Properties

- **`Name`** - Entity name
- **`Name`** (`target`) - `*locus` for the activator
- **`Class name`** (`targetclass`) - Independent of the name, an entity that fits to both is hurt twice
- **`Damage`** (`dmg`) - A negative number heals
- **`Damage type`** (`damagetype`) - `0` General, `1` Crush, `2` Bullet, `4` Slash, `8` Burn, `16` Freeze, `32` Fall, `64` Blast, `128` Club, `256` Shock, `512` Sonic, `1024` Energy beam, `16384` Drown, `32768` Paralyse, `65536` Nerve gas, `131072` Poison, `262144` Radiation, `1048576` Acid, `2097152` Slow burn, `4194304` Slow freeze
- **`Remaining health`** (`min_health`) - The health does not get lower than this
- **`Armor damage`** (`armordmg`) - Only with `Damage armor`, a negative number gives armor
- **`Gib`** (`gib_policy`) - `0` Normal, `1` Always, `2` Never
- **`Interval`** (`delay`) - Seconds, only with `Repeat`

## Spawnflags

- **`Kill`** - Takes or gives the whole health
- **`Repeat`** - Hurts again and again while it is on
- **`Start on`** - Only with `Repeat`
- **`Damage armor`** - Uses the armor damage
- **`Also corpses`** - Hurts dead monsters as well
- **`Ignore armor`** - The armor of the player does not help
- **`No shaking`** - The view of the player stays calm
