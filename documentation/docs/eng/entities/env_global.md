# env_global

This entity is used to store information across levels.

## Properties

- **`Name`** - Entity name
- **`Global State to Set`** - Name of the global variable whose state to change. This is also used by objects that query global state, such as multisource.
- **`Trigger Mode`** - State passed to the global variable when env_global is activated (off / on / dead / toggle). With toggle, each activation turns the object on or off according to the initial state specified in "Initial State". The "Dead" state is used for monsters in Half-Life.
- **`Initial State`** - Sets the initial state of the global variable (off / on / dead). To apply this state without activating the entity, check the "Set Initial State" flag.

## Spawnflags

- **`Set initial state`** - When checked, the state is automatically applied to the global variable after the level loads; env_global does not need to be activated by a trigger.

## Notes

- Global variables are mainly read by [trigger_auto](./trigger_auto) and **multisource**.
- Global variables are disabled by default. An unset toggle variable will therefore be set to "On".
- When configuring and testing env_global, it is useful to know which global variables are active and their states. You can check this with the `impulse 104` console command.
