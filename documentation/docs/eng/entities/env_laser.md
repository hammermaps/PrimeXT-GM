# env_laser

This entity creates laser beams. The beam starts at env_laser and points toward a target object (for example, [info_target](./info_target)), whose name must be specified in "Target of Laser".

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object is attached to
- **`Render FX`** - Visual effect type
- **`Pitch Yaw Roll`** - Rotation angle
- **`Activate When Crossed`** - Name of the object activated when crossed
- **`Only by entity`** - Restricts crossing activation to the named entity
- **`Target of Laser`** - Name of the laser target, such as an info_target object
- **`Projection Type`** - Laser projection type
- **`Stopped by`** - Filter for objects that can block the laser
- **`Brightness`** - Laser brightness (opacity)
- **`Beam color`** - Laser color
- **`Width of beam`** - Beam width (0-255). In game, width is calculated as n*0.1; for example, 100 corresponds to a width of 10 game units
- **`Amount of noise (0-255)`** - How much the laser bends; 0 produces a completely straight beam
- **`Sprite name`** - Sprite used as the laser texture
- **`End Sprite`** - Sprite displayed at the end of the laser
- **`Texture scroll rate`** - Sprite texture scroll speed
- **`Starting frame`** - Animation starting frame
- **`Damage / second`** - Damage caused by crossing the beam; a negative value restores health

## Spawnflags

- **`Start On`** - If the laser has a name, it starts disabled; check this flag to start it enabled
- **`StartSparks`** - Sparks appear where the laser starts
- **`EndSparks`** - Sparks appear where the laser ends
- **`Decal End`** - The laser leaves dark marks where it hits (*bug*)
- **`Fade Start`** - The start of the laser is slightly transparent
- **`Fade End`** - The end of the beam is shaded
- **`Draw Solid`** - The laser has collision

## Notes

- The laser code has a limitation that prevents beam-crossing detection and subsequent **target** activation for projection type **2**.
- `End Sprite` can specify either a sprite path or the name of an existing [env_sprite](./env_sprite) on the map, allowing its properties to be configured more freely.
- If the target is a brush entity such as **func_wall**, create an ORIGIN brush for it. The laser will then point from env_laser toward the ORIGIN brush.
- If multiple objects share the laser target's name, the laser randomly selects one.
