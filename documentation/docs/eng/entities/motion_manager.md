# motion_manager

Moves and turns the entities with the name in `target` in every frame, by values of the map logic (see [map values](../map_values.md)).

| Key | Meaning |
| --- | --- |
| `m_iszPosition`, `m_iPosMode` | 0 set the position, 1 offset it (units per second), 2 set the velocity, 3 accelerate, 4 follow a position |
| `m_iszFacing`, `m_iFaceMode` | 0 face a direction, 1 rotate by the angles of a direction, 2 rotate by angles per second, 3 set the angular velocity, 4 copy the angles of an entity |

Flags: 1 debug output, 16 obey the trigger mode (otherwise "on" adds a further set of movements and "toggle" starts anew), 32 start with the map. An entity without a name starts with the map as well.

Use it for single objects. Groups that move together are better attached to a parent or simulated by physics.
