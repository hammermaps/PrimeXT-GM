# env_soundmark

Tells monsters about a sound or a smell when it is activated. The player hears nothing.

## Properties

- **`Name`** - Entity name
- **`Type`** - What the monsters notice. Most of them run away from `Danger`; soldiers and guards look for the source of the others.
- **`Radius`** - Range in units, 384 by default
- **`Duration`** - Time in seconds, 0.3 by default
- **`Position`** - Name of an entity (also `!activator`) or coordinates such as `100 -20 64`. If it is empty, the entity uses its own position.

## Spawnflags

- **`Remove on fire`** - Works only once
