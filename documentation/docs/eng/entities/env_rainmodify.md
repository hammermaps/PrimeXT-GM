# env_rainmodify

Sets the initial rain parameters. With multiple env_rainmodify entities on a map, you can turn rain on and off and change its settings.

## Properties

- **`Name`** - Entity name
- **`Fading Time`** - Time over which the settings are applied (0 - immediately)
- **`Drips per second`** - Number of drops per second. Recommended values are 4000–8000 for rain and 500–800 for snow.
- **`Wind X`** - Wind strength on X
- **`Wind Y`** - Wind strength on Y
- **`Rand X`** - Randomization on X
- **`Rand Y`** - Randomization on Y

## Spawnflags

- **`Constant`** - Rain remains constant and cannot be changed by other env_rainmodify entities.

## Notes

- The entity's height determines the global height from which the rain falls.
- To make rain switchable, use two env_rainmodify entities: one with the rain settings and one with the drop count set to zero. Set a fade time for both to smoothly turn the rain on and off.
- You can use similar entities to change wind strength, rain density, and randomization.
- Activate the entity with [trigger_auto](./trigger_auto) or another method of your choice.
