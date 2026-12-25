# trigger_change_class

Changes who is a friend and an enemy of a monster.

## Properties

- **`Name`** - Entity name
- **`Monsters`** (`target`)
- **`Class`** (`classify`) - `-1` None, `0` Default, `1` Machine, `2` Player, `3` Human passive, `4` Human military, `5` Alien military, `6` Alien passive, `7` Alien monster, `8` Alien prey, `9` Alien predator, `10` Insect, `11` Player ally, `12` Player bioweapon, `13` Alien bioweapon, `14` Faction A, `15` Faction B, `16` Faction C

## Notes

Monsters that are friends now stop their fight at once. The trigger type `Off` restores the normal class. Players keep their class.
