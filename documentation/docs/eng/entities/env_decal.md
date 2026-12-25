# env_decal

Sprays a decal on the first surface in a direction, each time it is triggered. For decals that belong to the map use [env_static_decal](env_static_decal.md) or `infodecal`.

## Properties

- **`Position`** (`target`) - [map value](../map_values.md), the entity itself if it is empty
- **`Direction`** (`netname`) - [map value](../map_values.md), the angles of the entity if it is empty. The surface may be 4000 units away
- **`Decal`** (`impulse`) - Group from which one decal is chosen
- **`Own decal`** (`texture`, also `noise`) - Name of a decal if no group is chosen
