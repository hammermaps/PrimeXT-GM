# trigger_camera

Places a camera on the map that lets the player who activates it view predefined areas of the map.

## Properties

- **`Target`** - Name of the object the camera points at (the target). Any named object can serve as a target. **info_target** is commonly used for this purpose
- **`Delay before trigger`** - Time in seconds before the **KillTarget** object is removed
- **`KillTarget`** - Name of the object to remove after the camera is first activated
- **`Name`** - Entity name
- **`Entity To View From`** - Name of the entity whose position the camera uses
- **`Hold time`** - Time in seconds the player views the camera feed
- **`Path Corner`** - Name of the first path_corner object (for a moving camera)
- **`Initial speed`** - Initial camera movement speed (for a moving camera)
- **`Acceleration units/sec^2`** - Camera acceleration, units per second
- **`Stop deceleration units/sec^2`** - Camera deceleration before movement ends, units per second

## Spawnflags

- **`Start at player`** - The camera starts moving from the player's eyes
- **`Follow player`** - The camera follows the player
- **`Freeze player`** - The player cannot move while viewing through the camera
- **`Hide HUD`** - Hides the player's HUD while viewing through the camera
