# path_track

Use path_track entities to define the route of a func_tracktrain entity.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity to attach to
- **`Pitch Yaw Roll`** - Rotation angles
- **`Next stop target`** - Name of the next path_track on the route; the train travels to it after crossing this point
- **`Fire On Pass (Always)`** - Name of the entity activated after passing this point
- **`Fire On Pass (Forward)`** - Name of the entity activated after passing this point while moving forward
- **`Fire On Pass (Backward)`** - Name of the entity activated after passing this point while moving backward
- **`Branch Path`** - Name of another **path_track** entity for a branching route. When this path_track is activated, the train travels to this point instead of **"Next stop target"**
- **`Fire on dead end`** - Entity activated when the train reaches this path_track if no next point or branch path is specified
- **`New Train Speed`** - Changes train speed after crossing this point

## Spawnflags

- **`Disabled`** - The moving entity stops here and waits for another activation
- **`Fire once`** - Activate the entity specified in **`Fire On Pass`** only once
- **`Branch Reverse`** - If set, the train switches to the other route specified in **"Branch Path"**
- **`Disable train`** - If set, the train stops at this point
- **`Teleport`** - The train teleports to this point instead of moving along the track
