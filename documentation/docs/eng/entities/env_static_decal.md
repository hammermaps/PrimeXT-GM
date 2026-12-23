# env_static_decal
Point entity for placing HD decals from the `gfx\decals` folder (an alternative to the obsolete Half-Life 1 decals).

## Properties
- **`Decal group name`** - Decal name from `decalinfo.txt` in the `gfx\decals` folder
- **`Direction`** - Direction along one of the axes (automatic direction detection works well by default)

## Usage example
```
grafity1 
{
	grafity2	48	48	1
}
```

This script means that `grafity1` is the group name, and `grafity2` below it is the texture name from the `gfx\decals` folder.
The values 48 48 are the texture dimensions; higher values produce a larger decal.
The value 1 is the decal opacity from 0 to 1. Intermediate values such as 0.2 or 0.1234 are also supported.
