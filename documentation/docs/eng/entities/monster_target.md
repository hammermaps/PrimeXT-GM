# monster_target

Creates an invisible point monster that ordinary monsters' AI will react to.

## Properties

- **`Name`** - Entity name
- **`Global Entity Name`** - Global entity name
- **`Parent`** - Name of the entity to attach to
- **`Behave as`** - Monster classification

## Spawnflags

- **`Start Inactive`** - Initially inactive and dead

## Notes

- This monster cannot be destroyed normally because it is intangible and invisible. You can, however, turn it on and off, which appears to the AI as the monster dying. You can also attach it using the parent system.
- Its main purpose is to give an NPC an arbitrary target (even an inanimate one) without interfering with or interrupting the AI using [scripted_sequence](./scripted_sequence). For example, you can make friendly NPCs destroy inanimate strategic obstacles belonging to the enemy, such as [func_breakable](./func_breakable). Simply place this entity in front of the obstacle. The NPC will try to reach the [monster_target](./monster_target), but because it is intangible, will hit the object behind it.
- You can also place these in front of targets at a shooting range and turn them off after they are hit.
