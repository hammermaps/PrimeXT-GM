<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# info_compile_parameters

Compile Options (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `texdata` | string | Texture Data Memory (in KB) | 4096 |
| `estimate` | choices | Estimate Compile Times?: 0 = Yes, 1 = No | 0 |
| `bounce` | integer | Number of radiosity bounces | 1 |
| `ambient` | string | Ambient world light (0.0 to 1.0, R G B) | 0 0 0 |
| `smooth` | integer | Smoothing threshold (in degrees) | 0 |
| `dscale` | integer | Direct Lighting Scale | 2 |
| `chop` | integer | Chop Size | 64 |
| `texchop` | integer | Texture Light Chop Size | 32 |
| `hullfile` | string | Custom Hullfile |  |
| `priority` | choices | Priority Level: 0 = Normal, 1 = High, -1 = Low | 0 |
| `wadautodetect` | choices | Wad Auto Detect: 0 = Off, 1 = On | 0 |
| `wadconfig` | string | Custom Wad Configuration |  |
| `verbose` | choices | Verbose compile messages: 0 = Off, 1 = On | 0 |
| `noclipeconomy` | choices | Strip Uneeded Clipnodes?: 1 = Yes, 0 = No | 1 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Run CSG |
| 2 | No Clip |
| 4 | Only Ents |
| 8 | No Sky Clip |
| 32 | Run BSP |
| 64 | Leak Only |
| 128 | No Clip |
| 256 | Run VIS |
| 512 | Fast |
| 2048 | Run RAD |
| 4096 | Sparse |
| 8192 | Circus Mode |
| 16384 | Extra Mode |
