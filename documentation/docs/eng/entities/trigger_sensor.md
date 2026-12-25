# trigger_sensor

Looks for entities in a sphere when it is activated. The target is activated for each of them, with the found entity as the activator.

## Properties

- **`Name`** - Entity name
- **`Target`** (`target`)
- **`Radius`** (`radius`)
- **`Center`** (`position`) - Position, this place if empty. See [Values in map logic](../map_values.md)
- **`View is blocked by`** (`line_blocked`) - `0` Nothing, `1` Walls, `2` Walls and glass, `3` Walls and monsters, `4` Walls, glass and monsters
- **`View to`** (`trace_to`) - Point of the entity that must be visible. `0` Origin, `1` Center, `2` Eyes, `3` Body
- **`Activate for`** (`fire_trigger_policy`) - `0` All, `1` The nearest, `2` The farthest
- **`Alive`** (`alive_filter`) - `-1` Only dead, `0` All, `1` Only living
- **`Can be damaged`** (`takedamage_filter`) - `-1` No, `0` All, `1` Yes, `2` Yes, and monsters aim at it
- **`Class name`** (`sensed_classname`) - Only entities of this class
- **`Master`** (`sensed_master`) - Asked with the found entity as the activator
- **`Relationship`** (`relationship_filter`) - `0` All, `1` Neutral, `2` Enemy, `3` Enemy or neutral, `4` Ally, `5` Ally or neutral
- **`Seen as`** (`classify`) - Class for the relationship. `0` None, `1` Machine, `2` Player, `3` Human passive, `4` Human military, `5` Alien military, `6` Alien passive, `7` Alien monster, `8` Alien prey, `9` Alien predator, `10` Insect, `11` Player ally, `12` Player bioweapon, `13` Alien bioweapon, `14` Faction A, `15` Faction B, `16` Faction C

## Notes

Relationships follow the usual table for monster classes. An entity is an enemy if one of both sides attacks the other. Without a key, `View is blocked by` is `Nothing` and `View to` is `Origin`.
