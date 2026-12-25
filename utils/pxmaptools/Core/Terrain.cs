// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Numerics;

namespace PxMapTools;

/// <summary>
/// Heights of the landscape. The grid holds one height per corner. Features with "cells" change
/// the four corners of single cells instead, so neighbours can differ and leave a vertical step.
/// </summary>
public sealed class Terrain
{
	public TerrainSpec Spec { get; }
	public int CellsX { get; }
	public int CellsY { get; }
	private readonly float[,] _grid;
	private readonly float[,,] _cells;
	private readonly string _folder;

	/// <param name="folder">Folder that heightmaps are read from.</param>
	public Terrain(TerrainSpec spec, string folder = ".")
	{
		spec.Validate();
		Spec = spec;
		_folder = folder;
		CellsX = (int)(spec.Size[0] / spec.Cell);
		CellsY = (int)(spec.Size[1] / spec.Cell);
		_grid = new float[CellsX + 1, CellsY + 1];
		for (int x = 0; x <= CellsX; x++)
			for (int y = 0; y <= CellsY; y++)
				_grid[x, y] = spec.Base;
		int number = 0;
		foreach (Feature f in spec.Features.Where(f => f.Cells == null))
			ApplyToGrid(f, spec.Seed * 1000 + f.Seed + number++ * 7);

		_cells = new float[CellsX, CellsY, 4];
		for (int x = 0; x < CellsX; x++)
			for (int y = 0; y < CellsY; y++)
				for (int c = 0; c < 4; c++)
					_cells[x, y, c] = _grid[x + CornerX(c), y + CornerY(c)];
		foreach (Feature f in spec.Features.Where(f => f.Cells != null))
			ApplyToCells(f, spec.Seed * 1000 + f.Seed + number++ * 7);
		// whole numbers keep the planes of the brushes exact
		for (int x = 0; x < CellsX; x++)
			for (int y = 0; y < CellsY; y++)
				for (int c = 0; c < 4; c++)
					_cells[x, y, c] = MathF.Round(_cells[x, y, c]);
	}

	// corners run around the cell: 0 0, 1 0, 1 1, 0 1
	public static int CornerX(int c) => c is 1 or 2 ? 1 : 0;
	public static int CornerY(int c) => c >= 2 ? 1 : 0;

	public Vector2 Position(int x, int y) => new(Spec.Min[0] + x * Spec.Cell, Spec.Min[1] + y * Spec.Cell);

	public Vector3 Corner(int x, int y, int c)
	{
		Vector2 p = Position(x + CornerX(c), y + CornerY(c));
		return new Vector3(p, _cells[x, y, c]);
	}

	/// <summary>Height of the finished ground, on the same triangles as the brushes.</summary>
	public float HeightAt(float px, float py)
	{
		float gx = (px - Spec.Min[0]) / Spec.Cell, gy = (py - Spec.Min[1]) / Spec.Cell;
		int x = Math.Clamp((int)MathF.Floor(gx), 0, CellsX - 1), y = Math.Clamp((int)MathF.Floor(gy), 0, CellsY - 1);
		float u = Math.Clamp(gx - x, 0, 1), v = Math.Clamp(gy - y, 0, 1);
		float a = _cells[x, y, 0], b = _cells[x, y, 1], c = _cells[x, y, 2], d = _cells[x, y, 3];
		return u >= v ? a + (b - a) * u + (c - b) * v : a + (d - a) * v + (c - d) * u;
	}

	private float SampleGrid(float px, float py)
	{
		float gx = Math.Clamp((px - Spec.Min[0]) / Spec.Cell, 0, CellsX - 0.001f), gy = Math.Clamp((py - Spec.Min[1]) / Spec.Cell, 0, CellsY - 0.001f);
		int x = (int)gx, y = (int)gy;
		return float.Lerp(float.Lerp(_grid[x, y], _grid[x + 1, y], gx - x), float.Lerp(_grid[x, y + 1], _grid[x + 1, y + 1], gx - x), gy - y);
	}

	private void ApplyToGrid(Feature f, int seed)
	{
		switch (f.Type)
		{
		case "smooth": Smooth(f); return;
		case "erosion": Erode(f, seed); return;
		}
		Func<Vector2, float, float> change = Prepare(f, seed);
		for (int x = 0; x <= CellsX; x++)
			for (int y = 0; y <= CellsY; y++)
				_grid[x, y] = change(Position(x, y), _grid[x, y]);
	}

	private void ApplyToCells(Feature f, int seed)
	{
		if (f.Type is "smooth" or "erosion")
			throw new InvalidDataException($"{f.Type} can't be limited to cells");
		if (f.Cells!.Length != 4)
			throw new InvalidDataException("cells needs four numbers");
		Func<Vector2, float, float> change = Prepare(f, seed);
		for (int x = 0; x < CellsX; x++)
			for (int y = 0; y < CellsY; y++)
			{
				Vector2 center = Position(x, y) + new Vector2(Spec.Cell / 2f);
				if (center.X < f.Cells[0] || center.Y < f.Cells[1] || center.X > f.Cells[2] || center.Y > f.Cells[3])
					continue;
				for (int c = 0; c < 4; c++)
					_cells[x, y, c] = change(Position(x + CornerX(c), y + CornerY(c)), _cells[x, y, c]);
			}
	}

	private Func<Vector2, float, float> Prepare(Feature f, int seed)
	{
		Vector2 at = f.Points.Count == 0 && f.At.Length >= 2 ? new Vector2(f.At[0], f.At[1]) : Vector2.Zero;
		Vector2 radius = new(f.Radius[0], f.Radius.Length > 1 ? f.Radius[1] : f.Radius[0]);
		// distance from the middle, 1 at the edge, with an irregular outline
		float Distance(Vector2 p)
		{
			Vector2 d = (p - at) / radius;
			float len = d.Length();
			if (len < 1e-4f)
				return 0;
			Vector2 dir = d / len;
			return len * (1 + f.Rough * 0.7f * Noise.Fbm(dir.X * 1.6f + 9, dir.Y * 1.6f, 0.3f, 3, seed));
		}

		switch (f.Type)
		{
		case "noise":
			return (p, h) => h + f.Height * Noise.Fbm(p.X / f.Scale, p.Y / f.Scale, 0.5f, f.Octaves, seed);
		case "ridges":
			return (p, h) => h + f.Height * Noise.Ridged(p.X / f.Scale, p.Y / f.Scale, f.Octaves, seed);
		case "mountain":
			return (p, h) =>
			{
				float t = MathF.Max(1 - Distance(p), 0);
				float shape = MathF.Pow(t, 1.35f);
				return h + f.Height * shape * (1 - f.Rough + f.Rough * 1.6f * Noise.Ridged(p.X / f.Scale, p.Y / f.Scale, f.Octaves, seed));
			};
		case "range":
			RequirePoints(f, 2);
			return (p, h) =>
			{
				(float distance, float along, _) = Nearest(f.Points, p);
				float t = MathF.Max(1 - distance / f.Width, 0);
				float crest = 0.7f + 0.5f * Noise.Fbm(along / f.Scale, 0.5f, 0.5f, 3, seed + 3);
				return h + f.Height * MathF.Pow(t, 1.35f) * crest * (1 - f.Rough + f.Rough * 1.6f * Noise.Ridged(p.X / f.Scale, p.Y / f.Scale, f.Octaves, seed));
			};
		case "mesa":
			return (p, h) =>
			{
				float r = Distance(p) * MathF.Min(radius.X, radius.Y), edge = MathF.Min(radius.X, radius.Y);
				float wall = 1 - Noise.Smooth(edge - f.Falloff * 0.25f, edge, r);
				float foot = 1 - Noise.Smooth(edge - f.Falloff * 0.1f, edge + f.Falloff, r);
				return h + f.Height * (wall * 0.72f + foot * foot * 0.28f) + wall * f.Height * 0.06f * Noise.Fbm(p.X / 300, p.Y / 300, 0, 3, seed);
			};
		case "crater":
			return (p, h) =>
			{
				float r = Distance(p);
				float bowl = r < 1 ? -f.Depth * (1 - Noise.Smooth(0.35f, 1, r)) : 0;
				float rim = f.Height * MathF.Exp(-MathF.Pow((r - 1.04f) / (r < 1.04f ? 0.09f : 0.2f), 2));
				float bumps = f.Rough * f.Depth * 0.35f * Noise.Fbm(p.X / f.Scale * 3, p.Y / f.Scale * 3, 0, f.Octaves, seed) * (1 - Noise.Smooth(0.9f, 1.25f, r)) * Noise.Smooth(0.2f, 0.5f, r);
				return h + bowl + rim + bumps;
			};
		case "border":
			return (p, h) =>
			{
				float edge = MathF.Min(MathF.Min(p.X - Spec.Min[0], p.Y - Spec.Min[1]), MathF.Min(Spec.Min[0] + Spec.Size[0] - p.X, Spec.Min[1] + Spec.Size[1] - p.Y));
				float t = 1 - Noise.Smooth(0, f.Width * (1 + f.Rough * Noise.Fbm(p.X / f.Scale, p.Y / f.Scale, 0, 3, seed)), edge);
				return h + f.Height * t * (1 + f.Rough * Noise.Fbm(p.X / f.Scale * 2, p.Y / f.Scale * 2, 4, f.Octaves, seed));
			};
		case "flatten":
			return (p, h) =>
			{
				float outside;
				if (f.Rect is { Length: 4 } r)
				{
					Vector2 d = Vector2.Max(Vector2.Max(new Vector2(r[0], r[1]) - p, p - new Vector2(r[2], r[3])), Vector2.Zero);
					outside = d.Length();
				}
				else
					outside = MathF.Max((p - at).Length() - radius.X, 0);
				return float.Lerp(f.Height, h, Noise.Smooth(0, MathF.Max(f.Falloff, 0.001f), outside));
			};
		case "path":
			RequirePoints(f, 2);
			List<float[]> points = f.Points.Select(q => q.Length > 2 ? q : [q[0], q[1], SampleGrid(q[0], q[1])]).ToList();
			return (p, h) =>
			{
				(float distance, _, float height) = Nearest(points, p);
				return float.Lerp(height, h, Noise.Smooth(f.Width / 2, f.Width / 2 + f.Falloff, distance));
			};
		case "terrace":
			return (_, h) =>
			{
				float t = h / f.Step, floor = MathF.Floor(t);
				return float.Lerp(h, (floor + Noise.Smooth(0.6f, 1, t - floor)) * f.Step, f.Amount);
			};
		case "heightmap":
			GrayImage image = GrayImage.Read(Path.Combine(_folder, f.File ?? throw new InvalidDataException("heightmap needs a file")));
			return (p, h) => h + f.Height * image.Sample((p.X - Spec.Min[0]) / Spec.Size[0], 1 - (p.Y - Spec.Min[1]) / Spec.Size[1]);
		default:
			throw new InvalidDataException($"unknown feature \"{f.Type}\"");
		}
	}

	private static void RequirePoints(Feature f, int count)
	{
		if (f.Points.Count < count || f.Points.Any(p => p.Length < 2))
			throw new InvalidDataException($"{f.Type} needs at least {count} points");
	}

	// distance to a line, length along it and the height there
	private static (float distance, float along, float height) Nearest(List<float[]> points, Vector2 p)
	{
		(float distance, float along, float height) best = (float.MaxValue, 0, 0);
		float length = 0;
		for (int i = 0; i + 1 < points.Count; i++)
		{
			Vector2 a = new(points[i][0], points[i][1]), b = new(points[i + 1][0], points[i + 1][1]);
			float size = (b - a).Length();
			float t = size > 0 ? Math.Clamp(Vector2.Dot(p - a, b - a) / (size * size), 0, 1) : 0;
			float d = (a + (b - a) * t - p).Length();
			if (d < best.distance)
				best = (d, length + size * t, points[i].Length > 2 ? float.Lerp(points[i][2], points[i + 1][2], t) : 0);
			length += size;
		}
		return best;
	}

	private void Smooth(Feature f)
	{
		for (int n = 0; n < f.Iterations; n++)
		{
			var old = (float[,])_grid.Clone();
			for (int x = 0; x <= CellsX; x++)
				for (int y = 0; y <= CellsY; y++)
				{
					float sum = old[Math.Max(x - 1, 0), y] + old[Math.Min(x + 1, CellsX), y] + old[x, Math.Max(y - 1, 0)] + old[x, Math.Min(y + 1, CellsY)];
					_grid[x, y] = float.Lerp(old[x, y], sum / 4, f.Amount);
				}
		}
	}

	/// <summary>Drops of water that carry ground downhill, "iterations" drops per corner.</summary>
	private void Erode(Feature f, int seed)
	{
		var random = new Random(seed);
		long drops = (long)f.Iterations * CellsX * CellsY;
		for (long n = 0; n < drops; n++)
		{
			float x = random.NextSingle() * (CellsX - 1), y = random.NextSingle() * (CellsY - 1);
			Vector2 dir = Vector2.Zero;
			float speed = 1, water = 1, load = 0;
			for (int step = 0; step < 40; step++)
			{
				int ix = (int)x, iy = (int)y;
				float u = x - ix, v = y - iy;
				float a = _grid[ix, iy], b = _grid[ix + 1, iy], c = _grid[ix, iy + 1], d = _grid[ix + 1, iy + 1];
				Vector2 slope = new(float.Lerp(b - a, d - c, v), float.Lerp(c - a, d - b, u));
				float height = float.Lerp(float.Lerp(a, b, u), float.Lerp(c, d, u), v);
				dir = dir * 0.3f - slope * 0.7f;
				if (dir.LengthSquared() < 1e-6f)
					break;
				dir = Vector2.Normalize(dir);
				float nx = x + dir.X, ny = y + dir.Y;
				if (nx < 0 || ny < 0 || nx >= CellsX - 1 || ny >= CellsY - 1)
					break;
				float drop = SampleIndex(nx, ny) - height;
				float capacity = MathF.Max(-drop / Spec.Cell, 0.01f) * speed * water * 6 * f.Amount * Spec.Cell / 8;
				float move = drop > 0 ? -MathF.Min(drop, load) : load > capacity ? -(load - capacity) * 0.3f : MathF.Min((capacity - load) * 0.3f, -drop);
				_grid[ix, iy] -= move * (1 - u) * (1 - v);
				_grid[ix + 1, iy] -= move * u * (1 - v);
				_grid[ix, iy + 1] -= move * (1 - u) * v;
				_grid[ix + 1, iy + 1] -= move * u * v;
				load += move;
				speed = MathF.Min(MathF.Sqrt(MathF.Max(speed * speed - drop / Spec.Cell, 0.01f)), 4);
				water *= 0.96f;
				(x, y) = (nx, ny);
			}
		}
	}

	private float SampleIndex(float x, float y)
	{
		int ix = (int)x, iy = (int)y;
		return float.Lerp(float.Lerp(_grid[ix, iy], _grid[ix + 1, iy], x - ix), float.Lerp(_grid[ix, iy + 1], _grid[ix + 1, iy + 1], x - ix), y - iy);
	}

	public GrayImage ToImage(out float low, out float high)
	{
		low = float.MaxValue; high = float.MinValue;
		foreach (float h in _cells)
			(low, high) = (MathF.Min(low, h), MathF.Max(high, h));
		var image = new GrayImage(CellsX + 1, CellsY + 1);
		for (int x = 0; x <= CellsX; x++)
			for (int y = 0; y <= CellsY; y++)
			{
				Vector2 p = Position(x, CellsY - y);
				image[x, y] = high > low ? (HeightAt(p.X, p.Y) - low) / (high - low) : 0;
			}
		return image;
	}
}
