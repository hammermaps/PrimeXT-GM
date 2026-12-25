# env_cubemap
A point entity that marks locations where a cubemap will be baked. A cubemap is a cube-shaped 3D texture with an image of the surrounding area projected onto each face. Cubemaps are used to calculate reflections and refractions on textures and water, as well as lighting.

## Properties
- **`Resolution`** - Cubemap texture resolution (higher resolution gives sharper reflections and uses more video memory)

## Creating cubemaps
When a map loads, the game automatically starts creating cubemaps (caching generated cubemaps to disk may be added in the future). You can also use the `buildcubemaps` console command to start creating cubemaps manually.

## Placement guidelines
Place `env_cubemap` in the map space. After the map starts, brush surfaces are automatically associated with the nearest cubemap and use it. Entities associate with their nearest cubemap. Moving objects dynamically change which cubemap they use. Choose cubemap positions carefully for both visual quality and performance; avoid placing too many cubemaps in an area when possible.
Cubemaps can serve different purposes, so place them accordingly. For the best placement of `env_cubemap`, follow these guidelines:
- If a cubemap is intended for NPCs or the player, place `env_cubemap` at eye level (usually 64 units) above the floor. This makes the cubemap represent the world from the player's point of view as accurately as possible.
- If a cubemap is intended for static world geometry, place `env_cubemap` a reasonable distance (usually 16 units) from all brush surfaces.
- Use separate cubemaps in areas with strong visual contrast. A corridor with bright yellow lighting needs its own `env_cubemap`, especially if it is next to a room with dim blue lighting. Without two `env_cubemap` entities, reflections on entities and world geometry will look wrong in one of the areas.
- Transitions between areas, such as room-to-room or room-to-outdoors transitions with large visual changes, need `env_cubemap` entities at equal distances from the transition point on both sides. For example, when connecting two rooms, place cubemaps 16 units from the doorway in each room. This makes the transition between cubemaps smooth and prevents the exterior from appearing in the room's cubemap, or vice versa.

## Maps without cubemaps
Without any `env_cubemap` on the map, models reflect the sky where it is in sight. Below a roof they reflect the ambient light of their surroundings instead. Reflective world textures need at least one `env_cubemap`.
