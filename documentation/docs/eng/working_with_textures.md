---
sidebar_position: 4
---

# Working with Textures
PrimeXT supports at least two texture formats, each with its own characteristics.
- **`.tga`** - A format that supports transparency. It does not support compression, so it can be useful during development when avoiding texture compression artifacts is critical.
Because it is uncompressed, however, textures take up a lot of disk space.
- **`.dds`** - A format that supports transparency and lossy compression. Incorrect settings can cause compression artifacts in the exported texture (usually visible as squares).
It requires some knowledge to use, but with practice it can provide good compression with almost no visible loss of quality.
When using this format, it is recommended to keep the texture source files in an uncompressed format or one that supports lossless compression (such as **`.png`** or **`.tga`**), because compression discards information and changes the texture's original appearance, which can cause problems when editing it later.

## Getting Started
The mod folder contains a folder named **`textures`**, where all textures for maps and models should be stored. Model textures go in a subfolder named after the model, inside this folder.
PrimeXT replaces textures from **`.wad`** files with textures from this folder. The same applies to models and their textures.

For example, suppose the **`ak47_v1.mdl`** model has textures **`a1.bmp`** and **`b2.bmp`**. To use high-resolution textures for this model, copy them to **`textures/ak47_v1/a1.dds`** and **`textures/ak47_v1/b2.dds`**.

The same applies to brush textures, except that they should be copied directly into the **`textures`** folder.

:::tip Tip
- A high-resolution texture's name must exactly match the name of the corresponding texture in the WAD file or model
- High-resolution textures are not currently supported for sprites
- Textures in WAD files should preferably be no larger than 256x256, otherwise brush UV mapping may shift when the texture is replaced
- The maximum size of external textures is 8192x8192 pixels (the engine image loader cap; the GPU's `GL_MAX_TEXTURE_SIZE` still applies)
- PrimeXT uses high-resolution decals and implements them differently from GoldSrc
- Textures must use the sRGB color space. You do not need to apply inverse gamma correction to convert textures to linear space; the renderer handles this automatically in the shader. If you are unsure what this means, you can simply save textures as usual in your image editor; they are almost always converted to sRGB when saved.
:::

## Using the DDS Format
Working with this format has some important details to keep in mind to get good results. This file format supports many different compression algorithms, and the final texture size and visual quality depend entirely on the compression format used.
You can use [Paint.NET](https://paintnet.ru/download/), [NVIDIA Texture Tools Exporter](https://developer.nvidia.com/nvidia-texture-tools-exporter), or a [Photoshop plugin](/binary/dds.8bi) to work with DDS. The bundled helper script `scripts/asset_tools/convert_textures.py` can batch-convert source images to DXT1/DXT3/DXT5/BC5 DDS with mipmaps; see [Asset Tools](./asset_tools.md) for usage and BC7/BC6H recommendations.

:::danger Important
1. Always enable **mip maps** generation to avoid noisy texture artifacts that are visible only in-game.
2. When using the Photoshop plugin, use the **box filter** to generate mip maps.
3. Texture dimensions should be powers of two (512x512, 2048x2048, etc.) to avoid potential problems.
4. **BC7** compression is recommended for most cases, although other formats may be more suitable in some situations. Available compression formats are described in the table below.
:::

| Format                | Compression level | Quality | Description                                         |
|-----------------------|-------------------|---------|-----------------------------------------------------|
| BC1 (S3TC, DXT1)      | 4 bpp              | Low     | RGB + 1-bit alpha                                   |
| BC2 (DXT2, DXT3)      | 8 bpp              | Low     | RGB + 4-bit alpha                                   |
| BC3 (DXT4, DXT5)      | 8 bpp              | Low     | RGBA                                                |
| BC5 (ATI2, 3Dc)       | 8 bpp              | Medium  | RG (suitable for normal maps)                       |
| BC6H                  | 8 bpp              | High    | RGB (in FP16 format, suitable for HDR textures)     |
| BC7                   | 8 bpp              | High    | RGBA, a high-quality replacement for BC1-BC5 formats |

## Normal Mapping
This technique simulates surface irregularities or adds detail to an object without modifying its geometry. In PrimeXT, it can be used for models, brushes, and decals.

To use a normal map, create an additional texture for the base texture and add the **`_norm`** suffix to its name.

**Example:** For a base texture named **`wall1.dds`**, the additional normal map is named **`wall1_norm.dds`**.

:::tip Tip
PrimeXT expects normal maps in DirectX style, which is also used in 3DS Max, CryEngine, Substance Painter, and UE4.
If needed, you can convert a normal map from OpenGL style to DirectX style by inverting its green channel.
:::

## Parallax Mapping
This technique simulates raised surface detail without changing the geometry. In PrimeXT, it can be used for brushes, models, and decals.

To use a height map, create one for the base texture and add the **`_hmap`** suffix to its name. You also need to create a file with any name and the **`.mat`** extension in the **`scripts`** folder, and describe the texture material in it. This is needed to adjust the amount of relief.

**Example:** For a base texture **`wall1.dds`**, the additional height map is named **`wall1_hmap.dds`**. The material description file could be named **`wall_tex.mat`**. Put this in the file:
```
"wall1"
{
	"reliefScale"	"0.01"
}
```

:::tip Tip
**`reliefScale`** controls the amount of relief; larger values make the relief more pronounced.
Before testing, make sure parallax mapping is enabled: enter **gl_parallax 1** (*simplified parallax algorithm*) or **gl_parallax 2** (*parallax occlusion mapping*) in the console.
:::

## Gloss/PBR Texture
This texture stores various parameters that affect the final appearance of the object using it. The suffix **`_gloss`** or **`_pbr`** can be used for this texture type. These parameters are described in more detail below.

PrimeXT has two fundamentally different, incompatible lighting algorithms: classic (*r_lighting_brdf 0*) and physically based (*r_lighting_brdf 1*). How this texture type is used depends on which lighting algorithm you plan to use.

**Example:** For a base texture **`wall1.dds`**, the additional gloss texture is named **`wall1_gloss.dds`**.

### Classic Lighting Algorithm
With the classic lighting algorithm, the texture defines surface smoothness and therefore affects the intensity of specular highlights. The red texture channel sets specular intensity: maximum brightness means the strongest highlight, while zero means no highlights. The other texture channels are unused.

### Physically Based Lighting Algorithm

:::tip Tip
The PBR pipeline is not yet complete, so future changes may significantly affect the appearance of content created for it. If stability matters and you want to avoid reworking all your content later, it is best not to use PBR for now.
:::

A complete converted test texture set and a step-by-step test map are
documented in [PBR Test Textures and Test Map](./pbr_test_map.md).

With the physically based lighting algorithm, the texture stores several parameters that directly affect its final appearance in-game.
- **`Smoothness`** - Surface smoothness (0 = very rough and uneven, 1 = perfectly smooth). It is the inverse of *roughness* and can be created by inverting a *roughness* texture in an image editor.
- **`Metalness`** - How metallic the surface is (0 = dielectric, 1 = pure metal). Intermediate values are also possible, but may produce artifacts such as a bright outline at metal-dielectric transitions (*due to the metalness workflow*).
- **`Ambient occlusion`** - Ambient occlusion level (0 = fully occluded, 1 = no ambient occlusion). It describes how an object occludes itself when no direct light is aimed at it. It is usually used to visually emphasize small crevices in a texture.
- **`Specular intensity`** - Brightness of specular reflections (0 = no specular reflections, 1 = specular reflections retain 100% of their original brightness). Although this parameter is not physically accurate, it provides more artistic control over the final scene. If you do not use it, it is strongly recommended to leave it at 1.

The texture parameters map to channels as shown below.

| Texture channel | Purpose            |
|-----------------|--------------------|
| R               | Smoothness         |
| G               | Metalness          |
| B               | Ambient occlusion  |
| A               | Specular intensity |

## Emissive Textures (luma/emissive)
This texture illuminates selected parts of the base texture. For example, it can be used to create illuminated instrument panels, buttons, and small glowing elements.

Use the **`_luma`** suffix for this texture type. To create one, fill it entirely with black (*#000000*), then paint the desired areas with any other color.

DDS textures with BC6H compression are also recommended for this texture type because they allow color values in a high dynamic range (HDR), greatly expanding the possibilities for luma textures. For example, details can be much brighter than with a standard dynamic range texture.

:::tip Tip
This texture type does not work without an external base texture; one is required.
:::

## Transparency
Even when you use an external texture with an alpha channel, transparency is disabled by default. You need to take additional steps to enable it:

### Studio Models
In the required MDL file, use PrimeXT Model Viewer (or the QC file during model compilation) to set the appropriate flags for the desired texture:

- `Transparent`, no external texture: alpha testing is used (each texel is either fully opaque or fully transparent)
- `Transparent`, external texture with an alpha channel: alpha blending is used (transparency has smooth transitions)
- `Transparent` + `Alpha To Coverage`, external texture with an alpha channel: alpha testing with additional edge smoothing is used (alpha to coverage)

:::tip Tip
The appropriate transparency mode depends on the object's geometry and the desired result. Alpha blending works correctly only on flat (windows, platforms) or convex objects (spheres, cylinders, cubes, and other simple geometric objects). For other geometry with concavities or self-intersections (such as leaves, grass, or trees), alpha to coverage is recommended.
:::

### Brushes
To use transparency, set **`Render Mode`** to **`Texture`** or **`Additive`** in the brush entity settings. Also set the transparency level in **`FX Amount`**. Alternatively, the texture in the WAD must have a blue channel for transparency.

## Decals
Textures for custom HD decals should be placed in the **`gfx/decals`** folder.
All the additional texture types described above (normal maps, height maps, etc.) can also be used.

If no HD decal group matches a classic Half-Life name such as `{lambda06`, the decal is loaded from `decals.wad`. `infodecal` entities of converted maps and player sprays (`impulse 201`) therefore work without additional files.

## Skyboxes
A skybox consists of 6 textures, one for each face. Each face uses a specific suffix to identify which skybox face the texture belongs to.

Suffixes: `bk`, `dn`, `ft`, `lf`, `rt`, `up`. Place these textures in the **`gfx\env`** folder. They can use DDS, KTX2, TGA, PNG or BMP format; if a face exists in several, the first in this order is used. [pxterrain](./tools/pxterrain.md) can paint such skies.

The game draws a sun disc and light shafts where the sun of `light_environment` stands. If the picture already shows a sun, set `sky_sun` of [worldspawn](./entities/worldspawn.md) to 0.

HDR skyboxes are also supported. To use one, package the HDR skybox textures in DDS format with BC6H compression.

## Additional Sources
- T. Paltashev, I. Perminov. "[Modern Texture Compression Formats](https://web.archive.org/web/20220327064424/https://sv-journal.org/2014-1/06/ru/index.php?lang=ru)". ITMO University, Advanced Micro Devices. 2014.
