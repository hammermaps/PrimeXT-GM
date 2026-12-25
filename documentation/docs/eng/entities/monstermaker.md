# monstermaker

Creates monsters, either in intervals or each time it is triggered (`Cyclic`). `squadmaker` is the same entity under another name.

## Place

- **`Place`** (`spawnorigin`) - Empty is the place of the entity. Otherwise a position, an entity or anything with a position from [Map Values](../map_values.md). `@name` chooses one of the free entities with that name at random and also uses its angles
- **`Look at`** (`face_position`) - Position or entity the monster looks at, `*player` is the nearest player
- **`Random turn`** (`yawdeviation`) - Turns the monster by up to this many degrees to both sides
- **`Delay after blocked`** (`delay_after_blocked`) - No monster appears while a player or a monster is at the place. This is the time until the next attempt
- **`Monster at the place`** (`make_blocker_move_away`) - Lets the monster that is in the way walk or run away

## Monsters

- **`Monster Type`**, **`Childrens' Name`**, **`Number of Monsters`**, **`Frequency`**, **`Max live children`**
- **`new_model`**, `health`, `body`, `skin`, `weapons`, `classify`, `gag`, `respawn_as_playerally`, `prisonerto`, `ignoredby`, `bloodcolor`, `gibmodel`, `gib_policy`, `field_of_view`, `soundmask`, `minhullsize`, `maxhullsize`, `UseSentence`, `UnUseSentence`, `RefusalSentence`, `followage_policy` - As in the [monster](../monster_keys.md)
- **`head`**, **`bodystate`** - Head and gun of `monster_otis`, see [Opposing Force monsters](../opposing_force_monsters.md)
- **`trigger_target`**, `trigger_condition`, `trigger_alt_condition`, `trigger_on_death` - Trigger target and conditions of the monster
- **`#key`** - Any other key of the monster: `#pose` with the value `2` sets `pose` of each monster. Keys the monster doesn't know are printed with `-dev 2`. At most 32 keys can be passed on
- **`change_rendermode`** - 1 gives the render mode of the monstermaker to the monsters

## Teleport effect

- **`Teleport effect`** (`warpball`) - Template of [warpball.json](../warpballs.md) or the name of an `env_warpball`
- **`Place of the effect`** (`impulse`) - -1 origin of the monster, 0 as in the template, 1 center of the monster
- **`Delay between effect and monster`** (`spawndelay`) - Empty is the value of the template, -1 is no delay. The place stays reserved in the meantime

## Targets

- **`Target On Release`** (`target`) - Fired for each monster. `target_activator` sets the activator: -1 none, 0 this entity, 2 the monster, 3 the activator of this entity
- **`trigger_on_death_notice`** - Fired by the monstermaker when one of its monsters has died

## Spawnflags

- **`Start ON`**, **`Cyclic`**, **`MonsterClip`**
- **`Check the size of the monster`** (32) - The free place must fit the monster. Without it the place is 68 units wide and has no height of its own
- **`Cyclic: remember blocked ones`** (64) - A monster that had no place appears as soon as the place is free
- **`Don't check below`** (16384) - Otherwise things on the ground below the entity also block
- **`Face player`** (4096) - As `*player` in `face_position`
- **`Prisoner`**, **`Pre-Disaster`**, **`Don't drop weapon`**, **`Wait until provoked`**, **`Special flag`**, **`Nonsolid corpse`**, **`Ignore player push`**, **`Act out of PVS`** - Passed on to the monsters
