# item_generic

A generic item. When picked up, it plays a custom sound and activates a target.
It can be used to create items through mapping.

## Properties

- **`Name`** - Entity name
- **`Pitch Yaw Roll`** - Angles
- **`Parent`** - Name of the entity to attach to
- **`Target`** - Name of the entity activated on pickup
- **`Delay before trigger`** - Time before the entity is activated
- **`KillTarget`** - Name of the entity to remove after activation
- **`Reflection`** - Entity reflection type in mirrors
- **`Master`** - Name of the master that enables this entity
- **`Model`** - Path to the model file (`.mdl`)
- **`Body`** - Submodel number
- **`Skin`** - Model skin number
- **`Pick Up Sound`** - Sound or sentence played on pickup
- **`Sprite Name`** - Name of the icon that appears on pickup, as for a regular item (see the description in hud.txt).

## Spawnflags

- **`Only if in Suit`** - Allow pickup only if the player has the suit
- **`Not in Deathmatch`** - Do not spawn this item in deathmatch

## Notes

- The item does not modify the player's item list by itself. You can use it to activate a map target and tie picking up the item to a particular event. This lets you give players keys, access cards, and so on.
- The player can also carry the item in their hands, like other items.
