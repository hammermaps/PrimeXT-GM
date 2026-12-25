# env_funnel

An entity that plays a visual effect: many small particles appear in a cloud and gather at the point where this entity is located.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object is attached to
- **`Sprite Name`** - Path to a custom sprite
- **`Position`** (`message`) - [map value](../map_values.md), the entity itself if it is empty

## Spawnflags

- **`Reverse`** - The particles spread out instead of gathering, creating an explosion effect
- **`Repeatable`** - Without it the entity can only be activated once

## Notes

- This entity has limited options. You cannot set the effect duration, color or sprite size, cone size, or the direction in which the effect appears.
