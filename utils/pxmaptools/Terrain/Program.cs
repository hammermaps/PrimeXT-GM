// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Globalization;
using PxMapTools;

const string usage = """
	pxterrain - makes landscapes, skies and textures for PrimeXT maps

	pxterrain build <terrain.json> <base.map> <out.map>   put the landscape into a map (or replace the one of the last run)
	pxterrain heights <terrain.json> <out.csv>            height of the ground at every corner of the grid: x y z
	pxterrain image <terrain.json> <out.png>              landscape as a heightmap with 16 bits
	pxterrain sky <sky.json> <folder> <name>              six PNG pictures for a sky
	pxterrain textures <textures.json> <folder> <out.wad> [<out.mat>] detailed textures and a WAD with small ones
	""";

try
{
	switch (args)
	{
	case ["build", var json, var source, var target]:
	{
		Terrain terrain = Load(json);
		string map = MapWriter.Merge(File.ReadAllText(source), terrain, out int brushes);
		File.WriteAllText(target, map);
		Console.WriteLine($"{target}: {brushes} brushes for {terrain.CellsX} x {terrain.CellsY} cells");
		return 0;
	}
	case ["heights", var json, var target]:
	{
		Terrain terrain = Load(json);
		using var file = new StreamWriter(target);
		for (int x = 0; x <= terrain.CellsX; x++)
			for (int y = 0; y <= terrain.CellsY; y++)
			{
				var p = terrain.Position(x, y);
				file.WriteLine(string.Create(CultureInfo.InvariantCulture, $"{p.X} {p.Y} {terrain.HeightAt(p.X, p.Y)}"));
			}
		return 0;
	}
	case ["image", var json, var target]:
	{
		Load(json).ToImage(out float low, out float high).Write(target);
		Console.WriteLine(string.Create(CultureInfo.InvariantCulture, $"{target}: black is {low}, white is {high}"));
		return 0;
	}
	case ["sky", var json, var folder, var name]:
	{
		var spec = TerrainSpec.Read<SkySpec>(json);
		if (spec.Size is < 16 or > 4096)
			throw new InvalidDataException("size must be 16 to 4096");
		Directory.CreateDirectory(folder);
		for (int face = 0; face < 6; face++)
			Png.Write(Path.Combine(folder, name + SkyPainter.Faces[face] + ".png"), spec.Size, spec.Size, 3, 8, SkyPainter.Paint(spec, face));
		return 0;
	}
	case ["textures", var json, var detailed, var target, .. var materials] when materials.Length <= 1:
	{
		var set = TerrainSpec.Read<TextureSet>(json);
		Directory.CreateDirectory(detailed);
		var wad = new WadWriter();
		var entries = set.Textures.Select(texture => TexturePainter.Write(texture, detailed, wad)).ToList();
		wad.Save(target);
		if (materials.Length > 0)
			File.WriteAllText(materials[0], string.Join("\n", entries));
		Console.WriteLine($"{set.Textures.Count} textures");
		return 0;
	}
	default:
		Console.WriteLine(usage);
		return args.Length == 0 ? 0 : 2;
	}
}
catch (Exception e) when (e is IOException or InvalidDataException or System.Text.Json.JsonException or UnauthorizedAccessException)
{
	Console.Error.WriteLine($"error: {e.Message}");
	return 1;
}

static Terrain Load(string json) =>
	new(TerrainSpec.Read<TerrainSpec>(json), Path.GetDirectoryName(Path.GetFullPath(json))!);
