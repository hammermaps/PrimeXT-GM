---
sidebar_position: 12
---
# Example maps
The sources of the example maps are in `sdk/example_maps/` next to the game directory (`game_dir/devkit/example_maps/` in the repository). Compile them inside `primext/maps/`, so that the compilers find the textures and WAD files.

## cold_start
A large outdoor area made with [pxterrain](./tools/pxterrain.md): a crater, two broken radar dishes, a watch tower, a camp, the portal of a bunker and rooms below the ground. It shows terrain, a painted sky, fog and `sky_sun`. Its textures, sky and `coldstart.wad` come with the game; people and some sprites are those of Half-Life.

```sh
cp sdk/example_maps/cold_start.map primext/maps/
cd primext/maps
pxcsg cold_start && pxbsp cold_start && pxvis cold_start
pxrad -fastsky -bounce 4 "$PWD/cold_start"
```

Call the compilers with their path in `sdk/`. The map sets `_format pxwm` itself. Start it with `+map cold_start`.

To change the landscape, edit `terrain.json` or `make_scene.py` in `example_maps/cold_start/` and run `build.sh` there; this needs the repository.

## map2mdl
`shed.map` is a small building. `map2mdl_test.map` places it twice: once made of brushes and as a [model](./tools/pxmap2mdl.md), also turned and at half size. Convert the building first, then compile the test map:

```sh
pxmap2mdl sdk/example_maps/map2mdl/shed.map --game primext --origin "0 0 0"
cp sdk/example_maps/map2mdl/map2mdl_test.map primext/maps/
cd primext/maps
pxcsg -format pxwm map2mdl_test && pxbsp map2mdl_test && pxvis map2mdl_test
pxrad "$PWD/map2mdl_test"
```
