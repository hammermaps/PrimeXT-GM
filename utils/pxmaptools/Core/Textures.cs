// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Globalization;
using System.Numerics;
using System.Text;

namespace PxMapTools;

/// <summary>Description of a texture that repeats without a seam.</summary>
public sealed class TextureSpec
{
	public string Name { get; set; } = "";
	/// <summary>rock, concrete, metal, planks, cloth, camo, fence, lamp, panel</summary>
	public string Kind { get; set; } = "rock";
	/// <summary>Pixels of the detailed files, the WAD gets wadSize.</summary>
	public int Size { get; set; } = 512;
	public int WadSize { get; set; } = 128;
	public int Seed { get; set; }
	/// <summary>Colors from dark to light.</summary>
	public List<float[]> Colors { get; set; } = [];
	/// <summary>Color of rust, stains or glowing parts.</summary>
	public float[] Second { get; set; } = [90, 45, 20];
	/// <summary>Share of the second color, or of the holes.</summary>
	public float Amount { get; set; } = 0.3f;
	/// <summary>Number of boards, slabs or meshes along the picture.</summary>
	public int Parts { get; set; } = 4;
	public bool Frame { get; set; }
	/// <summary>Strength of the relief in the normal map, 0 writes none.</summary>
	public float Bump { get; set; } = 2;
	/// <summary>Smoothness of the surface, 0 to 1, for the gloss map. A negative value writes none.</summary>
	public float Smooth { get; set; } = 0.2f;
	/// <summary>Share of bare metal, 0 to 1.</summary>
	public float Metal { get; set; }
	/// <summary>Depth of the parallax relief (reliefScale of the material), 0 writes no height map.</summary>
	public float Relief { get; set; }
}

public sealed class TextureSet
{
	public List<TextureSpec> Textures { get; set; } = [];
}

public static class TexturePainter
{
	// Gloss changes the smoothness of the texture, Rust turns it into matte dirt
	private readonly record struct Texel(Vector3 Color, float Height, float Alpha = 1, float Glow = 0, float Gloss = 0, float Rust = 0);

	public static string Write(TextureSpec spec, string detailed, WadWriter wad)
	{
		if (spec.Name.Length is 0 or > 15)
			throw new InvalidDataException($"the name \"{spec.Name}\" must have 1 to 15 characters");
		if (spec.WadSize % 16 != 0 || spec.Size % spec.WadSize != 0)
			throw new InvalidDataException($"{spec.Name}: wadSize must be a multiple of 16 and fit into size");
		if (spec.Colors.Count == 0)
			throw new InvalidDataException($"{spec.Name} needs colors");
		int n = spec.Size;
		var texels = new Texel[n * n];
		Parallel.For(0, n, y =>
		{
			for (int x = 0; x < n; x++)
				texels[y * n + x] = Paint(spec, (x + 0.5f) / n, (y + 0.5f) / n);
		});
		bool alpha = spec.Name[0] == '{', glow = spec.Kind == "lamp" || texels.Any(t => t.Glow > 0);
		int channels = alpha ? 4 : 3;
		var color = new byte[n * n * channels];
		var light = new byte[n * n * 3];
		var normal = new byte[n * n * 3];
		for (int i = 0; i < n * n; i++)
		{
			int x = i % n, y = i / n;
			for (int c = 0; c < 3; c++)
			{
				color[i * channels + c] = Byte(texels[i].Color[c]);
				light[i * 3 + c] = Byte(texels[i].Color[c] * texels[i].Glow);
			}
			if (alpha)
				color[i * 4 + 3] = texels[i].Alpha > 0.5f ? (byte)255 : (byte)0;
			float dx = texels[y * n + (x + n - 1) % n].Height - texels[y * n + (x + 1) % n].Height;
			float dy = texels[(y + n - 1) % n * n + x].Height - texels[(y + 1) % n * n + x].Height;
			// DirectX style: green points down in the picture
			Vector3 v = Vector3.Normalize(new Vector3(dx * spec.Bump * n / 64, dy * spec.Bump * n / 64, 1)) * 127.5f + new Vector3(127.5f);
			for (int c = 0; c < 3; c++)
				normal[i * 3 + c] = Byte(v[c]);
		}
		Png.Write(Path.Combine(detailed, spec.Name + ".png"), n, n, channels, 8, color);
		if (spec.Bump > 0)
			Png.Write(Path.Combine(detailed, spec.Name + "_norm.png"), n, n, 3, 8, normal);
		if (glow)
			Png.Write(Path.Combine(detailed, spec.Name + "_luma.png"), n, n, 3, 8, light);

		int m = spec.WadSize, step = n / m;
		var reduced = new byte[m * m * channels];
		for (int y = 0; y < m; y++)
			for (int x = 0; x < m; x++)
			{
				Vector3 sum = Vector3.Zero;
				float open = 0;
				for (int k = 0; k < step * step; k++)
				{
					Texel t = texels[(y * step + k / step) * n + x * step + k % step];
					sum += t.Color;
					open += t.Alpha;
				}
				for (int c = 0; c < 3; c++)
					reduced[(y * m + x) * channels + c] = Byte(sum[c] / (step * step));
				if (alpha)
					reduced[(y * m + x) * 4 + 3] = open * 2 > step * step ? (byte)255 : (byte)0;
			}
		wad.Add(spec.Name, m, m, channels, reduced);
		WriteSurface(spec, detailed, texels);
		return Material(spec);
	}

	/// <summary>Entry of the material file: values the renderer uses without or with the maps.</summary>
	private static string Material(TextureSpec spec)
	{
		var text = new StringBuilder($"\"{spec.Name}\"\n{{\n");
		if (spec.Smooth >= 0)
			text.Append(CultureInfo.InvariantCulture, $"\t\"smoothness\"\t\"{spec.Smooth}\"\n");
		if (spec.Relief > 0)
			text.Append(CultureInfo.InvariantCulture, $"\t\"reliefScale\"\t\"{spec.Relief}\"\n");
		return text.Append("}\n").ToString();
	}

	// gloss map (red smoothness, green metal, blue occlusion) and height map, both at half size
	private static void WriteSurface(TextureSpec spec, string detailed, Texel[] texels)
	{
		int n = spec.Size, m = Math.Max(n / 2, 1), step = n / m;
		if (spec.Smooth >= 0)
		{
			float[] around = Blur(texels, n, Math.Max(n / 64, 1));
			var gloss = new byte[m * m * 3];
			for (int y = 0; y < m; y++)
				for (int x = 0; x < m; x++)
				{
					Vector3 sum = Vector3.Zero;
					for (int k = 0; k < step * step; k++)
					{
						int i = (y * step + k / step) * n + x * step + k % step;
						Texel t = texels[i];
						sum += new Vector3(
							float.Lerp(Math.Clamp(spec.Smooth + t.Gloss, 0, 1), 0.08f, t.Rust),
							spec.Metal * (1 - t.Rust),
							Math.Clamp(1 - (around[i] - t.Height) * 1.5f, 0.45f, 1));
					}
					for (int c = 0; c < 3; c++)
						gloss[(y * m + x) * 3 + c] = Byte(sum[c] / (step * step) * 255);
				}
			Png.Write(Path.Combine(detailed, spec.Name + "_pbr.png"), m, m, 3, 8, gloss);
		}
		if (spec.Relief <= 0)
			return;
		float low = texels.Min(t => t.Height), range = Math.Max(texels.Max(t => t.Height) - low, 1e-4f);
		var height = new byte[m * m * 3];
		for (int y = 0; y < m; y++)
			for (int x = 0; x < m; x++)
			{
				float sum = 0;
				for (int k = 0; k < step * step; k++)
					sum += texels[(y * step + k / step) * n + x * step + k % step].Height;
				height.AsSpan((y * m + x) * 3, 3).Fill(Byte((sum / (step * step) - low) / range * 255));
			}
		Png.Write(Path.Combine(detailed, spec.Name + "_hmap.png"), m, m, 3, 8, height);
	}

	// mean height around every texel, repeating like the picture
	private static float[] Blur(Texel[] texels, int n, int radius)
	{
		var across = new float[n * n];
		var result = new float[n * n];
		Parallel.For(0, n, y =>
		{
			for (int x = 0; x < n; x++)
				for (int k = -radius; k <= radius; k++)
					across[y * n + x] += texels[y * n + (x + k + n) % n].Height / (2 * radius + 1);
		});
		Parallel.For(0, n, y =>
		{
			for (int x = 0; x < n; x++)
				for (int k = -radius; k <= radius; k++)
					result[y * n + x] += across[(y + k + n) % n * n + x] / (2 * radius + 1);
		});
		return result;
	}

	private static byte Byte(float v) => (byte)Math.Clamp(v + 0.5f, 0, 255);

	private static Vector3 Ramp(TextureSpec s, float t)
	{
		t = Math.Clamp(t, 0, 1) * (s.Colors.Count - 1);
		int i = Math.Min((int)t, Math.Max(s.Colors.Count - 2, 0));
		float[] a = s.Colors[i], b = s.Colors[Math.Min(i + 1, s.Colors.Count - 1)];
		return Vector3.Lerp(new(a[0], a[1], a[2]), new(b[0], b[1], b[2]), t - i);
	}

	// noise that repeats after the picture
	private static float Tile(TextureSpec s, float u, float v, int period, int octaves, int salt, float gain = 0.5f) =>
		Noise.Fbm(u * period, v * period, 0.5f + salt, octaves, s.Seed * 97 + salt, period, gain);

	private static Texel Paint(TextureSpec s, float u, float v)
	{
		Vector3 second = new(s.Second[0], s.Second[1], s.Second[2]);
		float grain = Tile(s, u, v, 64, 2, 9);
		switch (s.Kind)
		{
		case "rock":
		{
			float shift = Tile(s, u, v, 4, 3, 1) * 0.12f;
			float h = Tile(s, u + shift, v - shift, 8, 6, 2, 0.62f) + 0.25f * Tile(s, u, v, 3, 2, 3);
			float crack = MathF.Abs(Tile(s, u + shift, v + shift, 6, 3, 4));
			h -= 0.18f * (1 - Noise.Smooth(0, 0.045f, crack));
			float t = 0.5f + h * 1.05f + grain * 0.5f;
			Vector3 c = Vector3.Lerp(Ramp(s, t), second, s.Amount * Noise.Smooth(0.05f, 0.4f, Tile(s, u, v, 5, 4, 6)));
			return new(c, h, Gloss: -grain * 0.3f);
		}
		case "concrete":
		{
			float h = Tile(s, u, v, 6, 6, 1, 0.6f) * 0.5f + grain * 0.18f;
			float stain = Noise.Smooth(0.02f, 0.5f, Tile(s, u, v, 5, 5, 5));
			Vector3 c = Vector3.Lerp(Ramp(s, 0.5f + h), second, stain * s.Amount);
			float hole = Tile(s, u, v, 24, 2, 7);
			if (hole > 0.52f)
				(c, h) = (c * 0.6f, h - 0.4f);
			if (s.Parts > 0)
			{
				float pu = u * s.Parts % 1, pv = v * s.Parts % 1, edge = MathF.Min(MathF.Min(pu, 1 - pu), MathF.Min(pv, 1 - pv)) / s.Parts;
				float joint = 1 - Noise.Smooth(0.002f, 0.008f, edge);
				c *= (1 - 0.55f * joint) * (0.93f + 0.14f * Noise.Value((int)(u * s.Parts), (int)(v * s.Parts), s.Seed));
				h -= joint * 0.5f;
			}
			return new(c, h * 0.6f, Gloss: stain * 0.15f - grain * 0.15f);
		}
		case "metal":
		{
			float rust = Noise.Smooth(1 - s.Amount - 0.25f, 1 - s.Amount + 0.15f, Tile(s, u, v, 5, 6, 3, 0.6f) * 0.9f + 0.5f);
			float h = grain * 0.1f + Tile(s, u, v, 32, 3, 4) * rust * 0.5f;
			Vector3 c = Vector3.Lerp(Ramp(s, 0.5f + grain * 0.4f + Tile(s, u, v, 4, 3, 2) * 0.5f), second * (0.8f + Tile(s, u, v, 24, 3, 8)), rust);
			if (s.Frame)
			{
				float edge = MathF.Min(MathF.Min(u, 1 - u), MathF.Min(v, 1 - v));
				float line = MathF.Abs(edge - 0.06f);
				c *= 0.55f + 0.45f * Noise.Smooth(0.004f, 0.016f, line);
				h -= 0.4f * (1 - Noise.Smooth(0.004f, 0.016f, line));
			}
			return new(c, h * 0.5f, Rust: rust);
		}
		case "planks":
		{
			bool border = s.Frame && MathF.Min(MathF.Min(u, 1 - u), MathF.Min(v, 1 - v)) < 0.1f;
			bool upright = border && MathF.Min(u, 1 - u) < 0.1f;
			(float along, float across) = upright ? (v, u) : (u, v);
			float board = across * (border ? 10 : s.Parts);
			int number = (int)board + (border ? 40 : 0);
			float place = board % 1, edge = MathF.Min(place, 1 - place) / (border ? 10 : s.Parts);
			float wood = Noise.Fbm(along * 8, across * 48, number * 3.7f, 3, s.Seed * 97 + 2, 8) + grain * 0.3f;
			float gap = 1 - Noise.Smooth(0.002f, 0.012f, edge);
			Vector3 c = Vector3.Lerp(Ramp(s, 0.45f + wood * 0.9f + (Noise.Value(number, 1, s.Seed) - 0.5f) * 0.35f), second, s.Amount * Noise.Smooth(0, 0.5f, Tile(s, u, v, 4, 4, 6)));
			return new(c * (1 - gap * 0.7f) * (border ? 0.88f : 1), wood * 0.3f - gap * 0.6f + (border ? 0.3f : 0), Gloss: wood * 0.2f, Rust: gap);
		}
		case "cloth":
		{
			float weave = MathF.Sin(u * MathF.Tau * 64) * MathF.Sin(v * MathF.Tau * 64);
			float h = Tile(s, u, v, 4, 4, 1);
			return new(Vector3.Lerp(Ramp(s, 0.5f + h * 0.7f + weave * 0.12f + grain * 0.2f), second, s.Amount * Noise.Smooth(0.1f, 0.4f, Tile(s, u, v, 5, 3, 4))), h * 0.4f + weave * 0.08f);
		}
		case "camo":
		{
			float a = Tile(s, u, v, 6, 3, 1), b = Tile(s, u, v, 7, 3, 2), hole = Tile(s, u, v, 16, 3, 3) * 0.5f + 0.5f;
			Vector3 c = Ramp(s, a > 0.08f ? 1 : b > 0.05f ? 0.5f : 0) * (0.85f + grain * 0.5f);
			return new(c, a * 0.5f + grain * 0.2f, hole < s.Amount ? 0 : 1);
		}
		case "fence":
		{
			float x = u * s.Parts, y = v * s.Parts, d1 = MathF.Abs((x + y) % 1 - 0.5f), d2 = MathF.Abs((x - y + s.Parts) % 1 - 0.5f);
			float wire = MathF.Min(d1, d2);
			// round wires
			return new(Ramp(s, 0.5f + grain * 0.6f + (d1 < d2 ? 0.2f : -0.1f)), MathF.Sqrt(MathF.Max(1 - wire * wire / (0.09f * 0.09f), 0)) * 0.3f, wire < 0.09f ? 1 : 0, Rust: Noise.Smooth(0.1f, 0.4f, Tile(s, u, v, 6, 3, 5)) * 0.6f);
		}
		case "lamp":
		{
			float edge = MathF.Min(MathF.Min(u, 1 - u), MathF.Min(v, 1 - v));
			float tube = s.Parts > 0 ? 0.8f + 0.2f * MathF.Cos((v * s.Parts - 0.5f) * MathF.Tau) : 1;
			return edge < 0.07f ? new(new Vector3(48, 46, 42) + new Vector3(grain * 20), 0.3f, Rust: 0.6f) : new(Ramp(s, tube), (tube - 1) * 0.5f, 1, 1);
		}
		case "panel":
		{
			// front of a device: dial, rows of switches and a grille
			Vector3 c = Ramp(s, 0.5f + grain * 0.5f);
			float edge = MathF.Min(MathF.Min(u, 1 - u), MathF.Min(v, 1 - v));
			if (edge < 0.03f) return new(c * 0.6f, 0.2f);
			if (u is > 0.3f and < 0.62f && v is > 0.14f and < 0.44f)
			{
				bool scale = v < 0.3f && (int)(u * 80) % 3 == 0, needle = MathF.Abs(u - 0.4f - (0.44f - v) * 0.4f) < 0.006f;
				return new(needle ? new(150, 30, 20) : scale ? new(50, 40, 30) : second, 0, 1, scale || needle ? 0.2f : 0.8f, Gloss: 0.4f);
			}
			if (u > 0.68f && u < 0.94f && v > 0.14f && v < 0.8f)
				return (int)(u * 40) % 2 == 0 && (int)(v * 40) % 2 == 0 ? new(c * 0.2f, -0.3f) : new(c, 0);
			Vector2 knob = new((u * 6) % 1 - 0.5f, (v * 6) % 1 - 0.5f);
			if (u < 0.66f && (v > 0.5f && v < 0.84f || u < 0.3f && v > 0.16f) && knob.Length() < 0.27f)
				return new(c * (knob.Y < -0.1f && MathF.Abs(knob.X) < 0.05f ? 2.4f : 0.45f), 0.4f);
			return new(c, 0);
		}
		default:
			throw new InvalidDataException($"{s.Name}: unknown kind \"{s.Kind}\"");
		}
	}
}
