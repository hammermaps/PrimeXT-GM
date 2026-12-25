# conveyor_setspeed

Changes the speed of a [func_transporter](./func_transporter), at once or smoothly.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the func_transporter. Other entities are ignored
- **`New speed`** - From -10000 to 10000. Negative values move the belt backwards, 0 stops it
- **`Time to reach it`** - Duration of the change in seconds, 0 changes the speed at once

## Spawnflags

- **`Print debug messages`** - Writes every step to the console
