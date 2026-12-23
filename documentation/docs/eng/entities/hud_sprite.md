# hud_sprite

Turns the display of icons on the left side of the screen on and off.

## Properties

- **`Name`** - Entity name
- **`Parent`**  - Name of the entity to attach to
- **`Global Entity Name`** - Global entity name
- **`Sprite Name`** - Name of the displayed icon, as defined in **hud.txt**
- **`Color`** - Icon color

## Spawnflags

- **`Start on`** - Starts enabled

## Notes

- Icons appear whether or not the player has the suit.
- Icons may follow the player to the next level, but for greater reliability, attach them using the parent system.
- Can be used to indicate that the player has custom items.
