---
sidebar_position: 31
---

# Colours of Liquids

Water, slime and lava have a colour. It tints the ground seen through the surface, covers it the more the denser the liquid is, and is the colour of the fog under water.

The colour comes from the first of these:

1. The key `rendercolor` of the `func_water` entity, if it is not `0 0 0`. `renderamt` is the density of the fog under water then.
2. A line in `scripts/liquid_colors.txt`.
3. The WAD texture, as in Half-Life: the fourth colour of its palette, and the fifth gives the density. Textures without a palette have no colour.

## The list

```text
// <texture>  <red> <green> <blue>  <density>  [map]
!water1       20  60  80   60
!c2a54        70 135 35   160  of4a4
```

The density goes from 0 (clear) to 255 (thick). A line with a map name is only for this map and is stronger than a line for all maps. The list is read when a map is loaded.
