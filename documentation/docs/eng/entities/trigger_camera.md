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
- **`Turning speed`** (`turnspeed`) - How fast the camera turns to its target
- **`Player can end it`** (`stop_by_player_input`) - `1` the use key ends it
- **`Next time`** (`movement_continuation`) - `0` flies to the start of the path from the last place, `1` starts again from the first place, `2` goes on where it stopped
- **`Target when it starts`** (`m_iszTargetWhenPlayerStartsUsing`), **`Target when it ends`** (`m_iszTargetWhenPlayerStopsUsing`) - The player is the activator
- **`Target when turned off`** (`m_iszTurnedOffTarget`) - The camera is the activator

## Spawnflags

- **`Start at player`** - The camera starts moving from the player's eyes
- **`Follow player`** - The camera follows the player
- **`Freeze player`** - The player cannot move while viewing through the camera
- **`Hide HUD`** - Hides the player's HUD while viewing through the camera
- **`No acceleration`** - Flies with full speed from corner to corner
- **`Player can't be hurt`** - Protects the player as long as the camera is active
- **`Ignore hold time`** - Only another trigger ends it. A hold time of -1 does the same
- **`Only living player`** - Does nothing for a dead player
- **`Don't fire look target`** - By default, the entity it looks at is activated at the end
- **`Don't slow down if player isn't frozen`** - Without this flag, a camera moves slowly if the player is not frozen
- **`Move to first path corner`** - Without this flag, the first corner is skipped
- **`Look at target from the start`**, **`Always look exactly at target`** - Without turning

## Notes

Without a target, the camera keeps its own angles. If a second camera starts, the first one ends.
