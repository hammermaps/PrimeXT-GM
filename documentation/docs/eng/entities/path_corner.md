# path_corner

Use path_corner entities to create a route for **func_train** trains and other moving entities.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity to attach to
- **`Pitch Yaw Roll`** - Rotation angles
- **`Next stop target`** - Name of the next path_corner on the route; the moving entity travels to it after crossing this point
- **`Fire On Pass`** - Name of the entity to activate when the moving entity passes this point
- **`Wait here (secs)`** - Time in seconds for the moving entity to stop at this point
- **`New Train Speed`** - Change movement speed after crossing this point
- **`New Train rot. Speed`** - Change rotation speed

## Spawnflags

- **`Wait for retrigger`** - The moving entity stops here and waits for another activation
- **`Teleport`** - Teleport the entity to this point
- **`Fire once`** - Activate the entity specified in **`Fire On Pass`** only once
