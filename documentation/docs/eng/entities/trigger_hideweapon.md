# trigger_hideweapon

Hides the weapon and the crosshair of the player who activates it, and shows them again on the next activation.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate afterwards
- **`Delay before trigger`** - Time in seconds before the target is activated
- **`KillTarget`** - Name of the entity to be removed after activation

## Notes

- The use type "On" always hides the weapon and "Off" always shows it, "Toggle" changes the state.
- Without a player as activator it affects the first player.
