# trigger_sound

A trigger that replaces [env_sound](./env_sound) and lets you define a DSP effect change area that exactly matches the trigger volume.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Delay before trigger`** - Time in seconds before the entity is activated
- **`KillTarget`** - Name of the entity to be removed after activation
- **`Parent`** - Name of the entity this object will be attached to
- **`Master`** - Master name required for activation
- **`Room Type`** - Room type (sound simulation)

## Notes

- Like **env_sound**, one **trigger_sound** can change DSP settings for only one effect.
- You need another entity to reset the DSP effect to zero.
- The trigger cannot be activated through targetname; the player must touch it.
