# env_modeltrain

Model that moves along `path_corner` entities like `func_train`.

## Properties

- **`Model`** (`model`), **`Scale`**, **`Skin`**, **`Body`**
- **`First stop target`**, **`Speed`**, **`Damage on crush`**, sounds and **`Volume`** - Like `func_train`
- **`Sequence while it waits`**, **`Sequence while it moves`** (`idle_sequence`, `move_sequence`) - Names of animations, each with a framerate where `1` is the normal speed
- **`Turn to the next stop`** (`turn_policy`) - The model looks at the next corner, only turns sideways or keeps its angles

## Spawnflags

- **`Not solid`**
- **`Initially on`** - Moves from the start, even with a name
