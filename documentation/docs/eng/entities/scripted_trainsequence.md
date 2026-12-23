# scripted_trainsequence

An entity for flexible control of **func_train** movement.

## Properties

- **`Name`**  - Entity name
- **`Parent`** - Name of the entity to attach to
- **`Pitch Yaw Roll`** - Rotation angles
- **`Func_train to Affect`**  - Name of the train to control
- **`Destination to Head for`**  - Name of the entity the train moves to when scripted_trainsequence is activated
- **`Train Direction`** - Train movement direction:
  - 0 — no movement
  - 1 — forward
  - 2 — backward
  - 3 — stop the train
  - 4 — specified in the **Destination to Head for** field
- **`Fire on Arrival`**  - Target to fire when the entity starts running
- **`Fire on Complition`**  - Target to fire when the entity finishes running

## Spawnflags

- **`Kill After Passing`** - Remove after the sequence completes
- **`Move to Destination`** - Move to the object specified in the **Destination to Head for** field
- **`Debug Mssgs`** - Debug mode with console messages
