# env_sky
Creates the illusion of vast, detailed spaces by projecting real game objects onto the SKY texture with adjustable scaling (3D skybox).

## Properties
- **`Name`** - Entity name
- **`Pitch Yaw Roll`** - Rotation of the skybox on three axes
- **`Field of View`** - Field of view. Changing this value distorts the projection, so use it with care
- **`Scale`** - Scale relative to the game level

## Spawnflags
- **`Start Off`** - Disabled by default when the map starts

## Notes
The default scale is 1 to 16, so everything in the 3D skybox appears 16 times larger than it really is.
You can adjust the scale manually for your model; any scale value greater than zero is supported.
The 3D skybox is created in an enclosed space, whose contents are projected onto brushes covered with the `sky` texture in the main level.
If multiple skyboxes are enabled, only one is rendered: the one that appears first in the entity list.
Avoid using fog, mirrors, and portals inside the 3D skybox, as they reduce performance.
