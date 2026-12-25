// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Text.Json;
using System.Text.Json.Serialization;

namespace PxMapTools;

/// <summary>The description of a landscape, read from JSON. All lengths are game units.</summary>
public sealed class TerrainSpec
{
	/// <summary>Lower left corner and size of the area. Both must be multiples of the cell size.</summary>
	public float[] Min { get; set; } = [-2048, -2048];
	public float[] Size { get; set; } = [4096, 4096];
	public int Cell { get; set; } = 128;
	public int Seed { get; set; } = 1;
	public float Base { get; set; }
	/// <summary>Depth of the ground below its lowest point of a cell.</summary>
	public float Thickness { get; set; } = 64;
	/// <summary>Brush entity that holds the ground, empty for the world.</summary>
	public string Entity { get; set; } = "func_detail";
	public List<Feature> Features { get; set; } = [];
	public List<Material> Materials { get; set; } = [];
	/// <summary>Texture of the vertical steps that a feature with "cells" leaves behind.</summary>
	public string? CliffTexture { get; set; }
	public float CliffScale { get; set; } = 1;
	/// <summary>Boxes that stay free below the ground, for tunnels and rooms: x y z, x y z.</summary>
	public List<float[]> Clear { get; set; } = [];
	public List<Scatter> Rocks { get; set; } = [];
	public SkyBox? Sky { get; set; }

	private static readonly JsonSerializerOptions Options = new()
	{
		PropertyNamingPolicy = JsonNamingPolicy.CamelCase,
		ReadCommentHandling = JsonCommentHandling.Skip,
		AllowTrailingCommas = true,
		UnmappedMemberHandling = JsonUnmappedMemberHandling.Disallow,
	};

	public static T Read<T>(string path) =>
		JsonSerializer.Deserialize<T>(File.ReadAllText(path), Options) ?? throw new InvalidDataException($"{path} is empty");

	public void Validate()
	{
		if (Cell < 8)
			throw new InvalidDataException("cell must be at least 8");
		if (Min.Length != 2 || Size.Length != 2)
			throw new InvalidDataException("min and size need two numbers");
		foreach (float v in Min.Concat(Size))
			if (v % Cell != 0)
				throw new InvalidDataException($"min and size must be multiples of cell ({Cell}), {v} is not");
		if (Size[0] <= 0 || Size[1] <= 0 || (long)(Size[0] / Cell) * (long)(Size[1] / Cell) > 1 << 20)
			throw new InvalidDataException("size must be positive and give at most 1048576 cells");
		if (Thickness < 1)
			throw new InvalidDataException("thickness must be at least 1");
		if (Materials.Count == 0)
			throw new InvalidDataException("at least one material is needed");
		foreach (float[] box in Clear)
			if (box.Length != 6)
				throw new InvalidDataException("clear needs six numbers per box");
	}
}

public sealed class Feature
{
	/// <summary>noise, ridges, mountain, mesa, range, crater, border, flatten, path, terrace, smooth, erosion, heightmap</summary>
	public string Type { get; set; } = "";
	public float[] At { get; set; } = [0, 0];
	/// <summary>One number, or two for an ellipse.</summary>
	public float[] Radius { get; set; } = [512];
	public float Height { get; set; }
	public float Depth { get; set; }
	/// <summary>Size of the bumps.</summary>
	public float Scale { get; set; } = 1024;
	public int Octaves { get; set; } = 4;
	/// <summary>Strength of the irregularities, 0 to 1.</summary>
	public float Rough { get; set; } = 0.3f;
	/// <summary>Distance over which the feature runs out.</summary>
	public float Falloff { get; set; } = 256;
	public float Width { get; set; } = 256;
	/// <summary>Points x y or x y z. Without z the ground keeps its height there.</summary>
	public List<float[]> Points { get; set; } = [];
	/// <summary>Rectangle x y x y, for flatten.</summary>
	public float[]? Rect { get; set; }
	/// <summary>Only cells within x y x y change. The edge of this area becomes a vertical step.</summary>
	public float[]? Cells { get; set; }
	public float Step { get; set; } = 64;
	public int Iterations { get; set; } = 1;
	public float Amount { get; set; } = 0.5f;
	public string? File { get; set; }
	public int Seed { get; set; }
}

public sealed class Material
{
	public string Texture { get; set; } = "";
	public float Scale { get; set; } = 1;
	/// <summary>Range of slopes in degrees, 0 is flat.</summary>
	public float[] Slope { get; set; } = [0, 90];
	public float[] Height { get; set; } = [-1e9f, 1e9f];
	/// <summary>Only within this circle: x y radius.</summary>
	public float[]? Near { get; set; }
}

public sealed class Scatter
{
	public string Texture { get; set; } = "";
	public float Scale { get; set; } = 0.5f;
	public int Count { get; set; }
	/// <summary>Smallest and largest radius.</summary>
	public float[] Radius { get; set; } = [16, 64];
	public float[] Rect { get; set; } = [0, 0, 0, 0];
	/// <summary>Circles without rocks: x y radius.</summary>
	public List<float[]> Avoid { get; set; } = [];
	/// <summary>Lines without rocks, x y x y distance.</summary>
	public List<float[]> AvoidLines { get; set; } = [];
	public int Seed { get; set; }
}

public sealed class SkyBox
{
	public string Texture { get; set; } = "SKY";
	public float Bottom { get; set; } = -1024;
	public float Top { get; set; } = 2048;
	public float Wall { get; set; } = 32;
}
