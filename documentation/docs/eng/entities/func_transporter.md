# func_transporter

A conveyor belt. In contrast to [func_conveyor](./func_conveyor) its speed can be changed during the game, see [conveyor_setspeed](./conveyor_setspeed).

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity to attach to
- **`Pitch Yaw Roll`** - Direction of movement
- **`Speed`** - Speed in units per second
- **`Master`** - Master name required for activation

## Spawnflags

- **`Start On`** - Moves from the beginning
- **`Solid`** - Carries players and objects. Without it only the texture moves

## Notes

- Activation switches the belt on and off. The use type "Set" sets the speed to the value that is sent.
