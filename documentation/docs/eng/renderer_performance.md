---
sidebar_position: 14
description: Quality levels, render resolution, GPU times per pass and the settings that cost the most in the PrimeXT-GM renderer.
---

# Renderer Performance

The cost of a frame is mostly decided by the number of shaded pixels. On slow GPUs a smaller render resolution and fewer per-pixel effects help much more than less geometry.

## Quality levels

The console command `r_quality <low|medium|high>` sets the most expensive options at once:

| Setting | low | medium | high |
| --- | --- | --- | --- |
| `r_render_scale` | 0.67 | 0.85 | 1 |
| `r_shadows` | 1 | 4 | 4 |
| `gl_shadowmap_size` | 512 | 512 | 1024 |
| `gl_parallax` | 0 | 2 | 2 |
| `r_lighting_brdf` | 0 | 1 | 1 |
| `r_bloom` | 0 | 1 | 1 |
| `r_dof` | 0 | 0 | 1 |
| `gl_sunshafts` | 0 | 1 | 1 |
| `gl_realtime_puddles` | 0 | 0 | 1 |
| `r_grass_shadows` | 0 | 1 | 1 |
| `r_grass_fade_start` | 512 | 1024 | 1024 |
| `r_grass_fade_dist` | 1024 | 2048 | 2048 |

The command only sets these values, it isn't stored itself. Single settings can be changed afterwards and are saved as usual.

## Render resolution

`r_render_scale` (0.1 to 1, default 1) draws the scene smaller than the window. The last post effect enlarges the picture; the HUD and menus keep the full resolution. The scene is never lower than 256 lines. The setting needs `gl_hdr 1` and has no effect without it.

## Settings worth knowing

- `r_shadows`: 0 is off, 1 has hard edges. The soft filter 4 is faster and smoother than 2 and 3.
- `gl_parallax`: 2 stops at the first hit and is faster than 1, which always takes all steps.
- `gl_light_batch` (default 1): draws up to four point lights in one pass. 0 draws each light separately and exists for comparison.
- `r_grass`: 0 is off, 1 uses the plain light map, 2 also uses the light direction of maps compiled with directional light.
- `sv_far_movers` (default 0.1, server): seconds between two steps of trains, doors and other brush movers that the player can't see and that are more than 1024 units away. No time is lost, they arrive on schedule. Fast movers take shorter steps. 0 moves them in each frame. It works on PXWM maps with visibility data in single player.

## Measuring

`r_speeds 8` shows the GPU time of each pass, averaged over several frames. The command `r_gputimes` prints the same numbers to the console. Time spent in an inner pass isn't counted for the outer one: `lights` is not part of `world`. The driver has to support `GL_ARB_timer_query`.

`scripts/benchmark_render.py` measures whole frames with [MangoHud](https://github.com/flightlessmango/MangoHud) on Linux and can compare two runs. Large maps need a longer `--load` time. Always measure an optimized build (`scripts/build_all.sh --release`); debug builds are several times slower.
