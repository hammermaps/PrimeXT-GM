---
sidebar_position: 17
---

# Round shapes

Columns, pipes and arches don't have to be put together from many brushes. There are two ways:

- draw a box and let the compiler make it round, in any editor
- use curves (`patchDef2`) from an editor for Quake 3, such as NetRadiant or TrenchBroom

Both work in PXWM and BSP30 maps. The example map `round_test.map` in the devkit shows all shapes.

## Boxes that become round

1. Draw a box with the size of the finished shape.
2. Turn it into the entity [func_detail_round](./entities/func_detail_round.md).
3. Choose the shape.

The editor still shows the box, `pxcsg` replaces it.

| Shape | Result |
| --- | --- |
| `cylinder` | Column. A box that isn't square gives an oval column, `_round_taper` a cone |
| `pipe` | Hollow pipe |
| `arch` | Upper half of a pipe, stands on the bottom of the box |
| `gate` | The box with a round opening, straight at the sides if it is higher than wide |
| `ball` | Ball or ellipsoid |
| `dome` | Upper half of a ball |

Every brush of the entity is converted on its own, so one entity can hold a whole row of columns. Boxes may be rotated. Other brushes stay as they are and the compiler prints a message.

### Doors, trains and other entities

The key `_round` works on every brush entity, for example on a `func_rotating` or a `func_door`. Origin brushes aren't changed.

### Texture

- The side of a column takes the texture of the box side that points towards +X. For a lying shape it is the side towards +Y, or +X if the shape lies along Y.
- The texture runs around the shape without a seam. For this it is stretched slightly to a whole number of repetitions.
- Both ends keep the texture of their box side.
- The inside of a pipe takes the texture of the opposite box side.
- The facets of cones, balls and domes become narrower towards the top, so patterns don't meet exactly there. Use textures without strong lines.

### Number of segments

Without `_round_segments` the compiler chooses as many segments as needed to stay within half a unit of the exact shape: 16 for a radius of 16 units, 24 for a radius of 48. The number is always a multiple of four, from 8 to 64. Balls and domes have at most 24.

## Curves

Curves are read from `patchDef2` in the map file, in any brush format. The compiler divides them until the distance to the curve is small enough. The worldspawn key `_patch_error` sets this distance in units. The default is 1 for PXWM and 8 for BSP30, because BSP30 has a limited number of faces.

In PXWM maps curves block the player and bullets, with `zhlt_noclip` and liquid textures they stay passable. In BSP30 maps they are never solid, add a clip brush there.

A curve is visible from one side only. If it can only be seen from the inside, invert it in the editor.

## Lighting

`pxrad` blends the light across edges of less than 50 degrees (option `-smooth`), so the facets aren't visible. PXWM maps store the blended normals as well, which makes dynamic lights and reflections round too. Maps compiled with older versions have to go through `pxrad` again for this.

Where the edge of a shadow crosses a small ball or dome, single facets can look uneven, because each of them has only a few lightmap samples.
