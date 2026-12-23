# func_portal

A brush entity for creating portals that players and all other game entities can pass through. Portals also provide visibility through them.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Reflection`** - Entity reflection type in mirrors
- **`Pitch Yaw Roll`** - Rotation angles
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Destination`** - Name of the **info_portal_destination** (the point where entities teleport)
- **`Fire on Pass Thru`** - Activates a target when something successfully passes through the portal

## Spawnflags

- **`Start Off`** - Off by default
- **`Only fire for players`** - Only fires **Fire on Pass Thru** when the object passing through the portal is a player; other entities still teleport

## Notes

- Every portal must have an origin brush; otherwise, the portal will be removed from the map.
- Portals use a special texture whose name starts with **portal**. The texture must be aligned exactly with the brush edges, or the image may be distorted.
- The portal must always face the direction corresponding to a player YAW angle of zero. In other words, apply the portal texture so that it faces **info_player_start** with angles 0 0 0. If this requirement is not met, the portal image will become uncontrollably distorted. You can rotate the portal in-game as needed using its **angles**.
- Portal thickness also affects image distortion. A thickness of 1–2 units produces the least distortion.
- When passing through a portal, the player or any other object retains its movement direction, acceleration, and view angle, adjusted for the angles of **info_portal_destination**.
- A portal can be attached using the parent system without much trouble, but avoid rotating it around ROLL.
- If something at the spawn point blocks passage through the portal (for example, crates obstruct the exit), teleportation will not occur until the blocking item is gone. This ensures that entities do not get stuck after teleportation.
- For two-way portals (as on the **qstyle** map, for example), a system tracks the player's direction of movement and the portal's orientation, preventing entry from the back.
- Passage through the portal looks fairly seamless, except for the side walls.
- A portal can be turned on and off. A disabled portal is invisible and non-solid.
