# env_rain

Creates rain or snow. Always use it together with [env_rainmodify](./env_rainmodify).

## Properties

- **`Rain Distance`** - Radius around the player in which rain or snow falls
- **`Weather Type`** - Precipitation type
- **`Wet surfaces at the start`** (`m_flWetness`) - 0 is dry, 1 is wet with puddles
- **`Snow on surfaces at the start`** (`m_flSnow`) - 0 is none, 1 is a closed cover
- **`Mist on the ground while it rains`** (`m_flMist`) - Factor for the density, 0 is off, default 1

:::info Note
The entity's height determines the global height from which the rain falls.
:::

## Wet and snowy surfaces

Rain makes the surfaces of the map darker and smoother, and puddles that reflect the sky appear on level ground. Snow covers everything that isn't too steep. No settings of the materials are needed.

- What is below a roof stays dry. The renderer measures from the height of the entity where drops land, so place it below the sky and above all roofs.
- Models placed with [env_static](./env_static) keep rain and snow off as well, solid or not. Their real shape counts, so a building may be a model. Fences and leaves (masked textures), [env_model](./env_model) and models that move let everything through.
- The strength depends on `Drips per second` of [env_rainmodify](./env_rainmodify), 1000 is the full effect. Surfaces get wet within 30 seconds and dry within 120 seconds. Weather that is already active when the map starts has its full effect at once.
- Snow stays when it stops snowing.
- `m_flWetness` and `m_flSnow` are for a map that is wet or snowy without rain. When rain or snow falls, the values follow the weather.
- Models, grass and plants get wet or white, too. Players, monsters and what they carry keep less snow than things that lie still. The weapon in the hands of the player is not changed.
- Puddles reflect only the sky, not buildings.

## Mist

While it rains, light mist lies on the low ground around the player, not on roofs and not inside of buildings. It has the brightness of the sky, comes up within 20 seconds and disappears within a minute after the rain. Snow has no mist.

## Rain, snow and drops on the camera

- The graphics card moves the drops and flakes, so their number costs hardly anything on the processor. They have the brightness of the sky, lamps of the map, dynamic lights and the flashlight brighten the ones around them. They are slanted by the wind of [env_rainmodify](./env_rainmodify) with gusts, and disappear in fog.
- Nothing falls below a roof. The renderer uses the same heights as for the wet surfaces.
- The eight strongest lamps around the player are used, and only lamps that rain can reach. A lamp may hang below a small cover, but not inside of a building.
- Rain splashes and leaves rings on level ground and on `func_water`.
- Drops of water collect on the camera when the player looks up in the rain. They blur the picture, run down and dry when the player looks down or goes below a roof. Snow leaves fewer drops.
- `Drips per second` 1000 is the full density. `Rain Distance` is only used by the classic drawing.

## Settings

`r_weather_particles` is the density from 0 to 1, 0 returns to the classic sprites. `r_weather_lens 0` switches the drops on the camera off. Both are saved.


Settings to try it out (not saved): `r_weather_wet` and `r_weather_snow` from 0 to 1 replace the value of the map, -1 ends it. `r_weather_wet_time` and `r_weather_dry_time` are the seconds until everything is wet or dry. `r_weather_surfaces 0` switches the wet and snowy surfaces off, `r_weather_mist 0` the mist.

The map `weather_test.map` in the example maps shows it.
