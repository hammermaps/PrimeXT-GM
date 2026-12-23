# trigger_auto

Activates the object specified by the "Target" parameter immediately after the map loads.

## Properties

- **`Target`** - Name of the object to activate when the map loads
- **`Delay before trigger`**  - Time in seconds before the object is activated
- **`KillTarget`** - Name of the object to destroy after activation
- **`Global State to Read`** - Name of the global variable
- **`Trigger state`** - Toggle state that determines how the trigger activates objects

## Spawnflags

- **`Remove on fire`** - The trigger is removed after activation
- **`Only on Xash`** - Activate only under the Xash3D engine

## Notes

- Setting **`Delay before trigger`** to 0.2 works better than setting it to 0, because trigger_auto may fire before its target object has been created.
- The trigger is usually enabled.
- **Trigger_auto** activates again after a save is loaded. To prevent this, set the **`Remove on fire`** flag.
