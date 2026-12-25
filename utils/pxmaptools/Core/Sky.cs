// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Numerics;

namespace PxMapTools;

/// <summary>Description of a painted sky. Angles in degrees, colors 0 to 255, yaw like in the game (0 = east, 90 = north).</summary>
public sealed class SkySpec
{
	public int Size { get; set; } = 1024;
	public int Seed { get; set; } = 1;
	/// <summary>Colors from the ground up: elevation, r, g, b.</summary>
	public List<float[]> Gradient { get; set; } = [];
	/// <summary>Colors away from the sun, the same as gradient if empty.</summary>
	public List<float[]> GradientAway { get; set; } = [];
	public Glow Sun { get; set; } = new();
	public Clouds Clouds { get; set; } = new();
	/// <summary>Mountains on the horizon, from far to near.</summary>
	public List<Horizon> Horizon { get; set; } = [];
}

public sealed class Glow
{
	public float Yaw { get; set; }
	public float Elevation { get; set; }
	public float[] Color { get; set; } = [0, 0, 0];
	/// <summary>Width of the glow around the sun.</summary>
	public float Width { get; set; } = 40;
}

public sealed class Clouds
{
	public float Amount { get; set; } = 0.5f;
	public float Scale { get; set; } = 1;
	/// <summary>Above 1 the clouds are drawn out into bands.</summary>
	public float Stretch { get; set; } = 1;
	public float Yaw { get; set; }
	public float[] Lit { get; set; } = [255, 255, 255];
	public float[] Dark { get; set; } = [90, 90, 100];
	/// <summary>How far up the light of the sun reaches the clouds.</summary>
	public float LitHeight { get; set; } = 30;
}

public sealed class Horizon
{
	/// <summary>peaks or mesas</summary>
	public string Type { get; set; } = "mesas";
	public float Bottom { get; set; }
	public float Height { get; set; } = 8;
	/// <summary>Number of mountains around the horizon, roughly.</summary>
	public float Count { get; set; } = 20;
	public float[] Color { get; set; } = [80, 40, 40];
	public float[] Haze { get; set; } = [120, 60, 60];
	/// <summary>Share of haze at the foot, 0 to 1.</summary>
	public float HazeAmount { get; set; } = 0.5f;
	public float Contrast { get; set; } = 0.4f;
	/// <summary>Single needles of rock: yaw, width, height.</summary>
	public List<float[]> Spires { get; set; } = [];
	public int Seed { get; set; }
}

public static class SkyPainter
{
	/// <summary>Names of the files in the order of the faces.</summary>
	public static readonly string[] Faces = ["rt", "lf", "bk", "ft", "up", "dn"];

	/// <summary>Direction of a place on a face, s to the right and t down, both 0 to 1. Matches st_to_vec in the renderer.</summary>
	public static Vector3 Direction(int face, float s, float t)
	{
		(s, t) = (s * 2 - 1, 1 - t * 2);
		return Vector3.Normalize(face switch
		{
			0 => new(1, -s, t),
			1 => new(-1, s, t),
			2 => new(s, 1, t),
			3 => new(-s, -1, t),
			4 => new(-t, -s, 1),
			_ => new Vector3(t, -s, -1),
		});
	}

	public static byte[] Paint(SkySpec spec, int face)
	{
		var pixels = new byte[spec.Size * spec.Size * 3];
		Parallel.For(0, spec.Size, y =>
		{
			for (int x = 0; x < spec.Size; x++)
			{
				Vector3 sum = Vector3.Zero;
				for (int k = 0; k < 4; k++)
					sum += Color(spec, Direction(face, (x + 0.25f + (k & 1) * 0.5f) / spec.Size, (y + 0.25f + (k >> 1) * 0.5f) / spec.Size));
				// a little grain hides the steps of dark gradients
				sum = sum / 4 + new Vector3(Noise.Value(x, y, 77 + face) - 0.5f);
				for (int c = 0; c < 3; c++)
					pixels[(y * spec.Size + x) * 3 + c] = (byte)Math.Clamp(sum[c] + 0.5f, 0, 255);
			}
		});
		return pixels;
	}

	private static Vector3 V(float[] c, int at = 0) => new(c[at], c[at + 1], c[at + 2]);

	private static Vector3 Ramp(List<float[]> stops, float x)
	{
		if (stops.Count == 0)
			return Vector3.Zero;
		if (x <= stops[0][0])
			return V(stops[0], 1);
		for (int i = 0; i + 1 < stops.Count; i++)
			if (x < stops[i + 1][0])
				return Vector3.Lerp(V(stops[i], 1), V(stops[i + 1], 1), (x - stops[i][0]) / (stops[i + 1][0] - stops[i][0]));
		return V(stops[^1], 1);
	}

	private static Vector3 Color(SkySpec spec, Vector3 dir)
	{
		const float rad = MathF.PI / 180;
		float elevation = MathF.Asin(Math.Clamp(dir.Z, -1, 1)) / rad;
		float yaw = MathF.Atan2(dir.Y, dir.X);
		Vector2 flat = new(MathF.Cos(yaw), MathF.Sin(yaw));
		float sunYaw = spec.Sun.Yaw * rad;
		float toSun = Vector2.Dot(flat, new(MathF.Cos(sunYaw), MathF.Sin(sunYaw))) * 0.5f + 0.5f;
		Vector3 color = Ramp(spec.Gradient, elevation);
		if (spec.GradientAway.Count > 0)
			color = Vector3.Lerp(Ramp(spec.GradientAway, elevation), color, Noise.Smooth(0.1f, 0.95f, toSun));
		Vector3 sun = new(MathF.Cos(sunYaw) * MathF.Cos(spec.Sun.Elevation * rad), MathF.Sin(sunYaw) * MathF.Cos(spec.Sun.Elevation * rad), MathF.Sin(spec.Sun.Elevation * rad));
		// wider than high, like a band along the horizon
		float angle = MathF.Acos(Math.Clamp(Vector3.Dot(sun, Vector3.Normalize(dir with { Z = sun.Z + (dir.Z - sun.Z) * 2.2f })), -1, 1)) / rad;
		float glow = MathF.Exp(-angle * angle / (spec.Sun.Width * spec.Sun.Width));
		color += V(spec.Sun.Color) * glow;

		if (dir.Z > 0 && spec.Clouds.Amount > 0)
		{
			// clouds on a curved layer, so they get flat towards the horizon but never infinitely small
			float turn = spec.Clouds.Yaw * rad, up = dir.Z + 0.12f;
			float px = (dir.X * MathF.Cos(turn) + dir.Y * MathF.Sin(turn)) / up / spec.Clouds.Stretch, py = (dir.Y * MathF.Cos(turn) - dir.X * MathF.Sin(turn)) / up;
			float s = spec.Clouds.Scale;
			float warp = Noise.Fbm(px * s * 0.7f, py * s * 0.7f, 7, 3, spec.Seed + 11) * 0.8f;
			float n = Noise.Fbm(px * s + warp, py * s + warp * 0.5f, 0, 6, spec.Seed) * 0.5f + 0.5f;
			float cover = Noise.Smooth(1 - spec.Clouds.Amount - 0.17f, 1 - spec.Clouds.Amount + 0.2f, n) * Noise.Smooth(0, 5, elevation);
			float lit = MathF.Exp(-MathF.Max(elevation, 0) / spec.Clouds.LitHeight) * (0.25f + 0.75f * toSun) * (1.25f - Noise.Smooth(0.35f, 0.85f, n));
			color = Vector3.Lerp(color, Vector3.Lerp(V(spec.Clouds.Dark), V(spec.Clouds.Lit), Math.Clamp(lit, 0, 1)), cover * 0.85f);
		}

		for (int i = 0; i < spec.Horizon.Count; i++)
		{
			Horizon h = spec.Horizon[i];
			int seed = spec.Seed * 50 + i * 13 + h.Seed;
			float top = h.Bottom + Outline(h, yaw / rad, flat, seed);
			if (elevation > top)
				continue;
			// upright grooves and level layers in the rock
			float a = h.Count / 6.283f * 5;
			float grooves = Noise.Fbm(flat.X * a * 4, flat.Y * a * 4, elevation * 0.12f, 4, seed + 5);
			float layers = Noise.Fbm(flat.X * 3, flat.Y * 3, elevation * 1.3f, 3, seed + 6);
			float light = 1 + h.Contrast * (grooves * 1.5f + layers * 0.8f) - h.Contrast * 0.4f * Noise.Smooth(1.2f, 0, top - elevation);
			Vector3 rock = V(h.Color) * MathF.Max(light, 0.2f);
			float haze = h.HazeAmount * (1 - Noise.Smooth(h.Bottom - 1, h.Bottom + h.Height, elevation));
			color = Vector3.Lerp(rock, V(h.Haze), Math.Clamp(haze, 0, 1));
		}
		return color;
	}

	private static float Outline(Horizon h, float yaw, Vector2 flat, int seed)
	{
		float f = h.Count / 6.283f;
		float n = Noise.Fbm(flat.X * f, flat.Y * f, 0, 2, seed) * 0.5f + 0.5f, small = Noise.Fbm(flat.X * f * 9, flat.Y * f * 9, 2, 3, seed + 1);
		float height;
		if (h.Type == "peaks")
			height = h.Height * Noise.Ridged(flat.X * f + 9, flat.Y * f + 9, 5, seed);
		else if (h.Type == "mesas")
		{
			// flat tops in three heights with a steep wall and a slope of rubble at the foot
			float Table(float edge, float part) => part * (0.75f * Noise.Smooth(edge, edge + 0.025f, n + small * 0.03f) + 0.25f * Noise.Smooth(edge - 0.1f, edge + 0.01f, n));
			height = h.Height * (0.06f + 0.04f * small + Table(0.45f, 0.4f) + Table(0.56f, 0.3f) + Table(0.64f, 0.24f));
			height += h.Height * 0.03f * small;
		}
		else
			throw new InvalidDataException($"unknown horizon \"{h.Type}\"");
		foreach (float[] s in h.Spires)
		{
			float d = MathF.Abs(MathF.IEEERemainder(yaw - s[0], 360)) / s[1];
			if (d < 1)
				height = MathF.Max(height, s[2] * (MathF.Pow(1 - d, 1.8f) * 0.7f + 0.3f * Noise.Smooth(0.32f, 0.2f, d)) * (1 + small * 0.1f));
		}
		return height;
	}
}
