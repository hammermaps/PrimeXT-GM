# trigger_teleport

Teleports what touches it to the entity named by `target`. The point is usually an `info_teleport_destination`.

## Keys

| Key | Meaning |
| --- | --- |
| `target` | Destination |
| `master` | Multisource that has to be on |
| `message` | Target to fire, or a landmark (see below) |

## Landmark

If `message` names an `info_teleport_destination` or `info_landmark`, the toucher keeps its position, view direction and velocity
relative to that landmark and arrives the same way at the destination, turned by the difference of the two angles. With equal
surroundings at both places the player does not notice the teleport.

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Monsters may use it |
| 2 | Players may not use it |
| 4 | Pushables may use it |
| 64 | Random destination if several entities have the name |
| 128 | Keep the position relative to the origin brush |
| 256 | Keep the angles |
| 512 | Keep the velocity |
