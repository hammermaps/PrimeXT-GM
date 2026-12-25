// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Globalization;
using System.Numerics;
using System.Text;

namespace PxMapTools;

/// <summary>Writes brushes in the Valve 220 map format.</summary>
public sealed class MapWriter
{
	private const string Hidden = "NULL"; // pxcsg leaves these faces out
	private readonly StringBuilder _text = new();
	public int Brushes { get; private set; }
	public override string ToString() => _text.ToString();

	private static string N(float v) => MathF.Round(v, 4).ToString("0.####", CultureInfo.InvariantCulture);
	private static string P(Vector3 v) => $"( {N(v.X)} {N(v.Y)} {N(v.Z)} )";

	public void Open(string className, params (string key, string value)[] keys)
	{
		_text.Append("{\n\"classname\" \"").Append(className).Append("\"\n");
		foreach ((string key, string value) in keys)
			_text.Append($"\"{key}\" \"{value}\"\n");
	}

	public void Close() => _text.Append("}\n");

	private void Face(Vector3 a, Vector3 b, Vector3 c, Vector3 inside, string texture, float scale)
	{
		Vector3 normal = Vector3.Normalize(Vector3.Cross(a - b, c - b));
		if (Vector3.Dot(normal, inside - b) > 0)
		{
			(a, c) = (c, a);
			normal = -normal;
		}
		Vector3 n = Vector3.Abs(normal);
		string axes = n.Z >= 0.5f ? "[ 1 0 0 0 ] [ 0 -1 0 0 ]" : n.X > n.Y ? "[ 0 1 0 0 ] [ 0 0 -1 0 ]" : "[ 1 0 0 0 ] [ 0 0 -1 0 ]";
		_text.Append($"{P(a)} {P(b)} {P(c)} {texture} {axes} 0 {N(scale)} {N(scale)}\n");
	}

	public void Box(Vector3 min, Vector3 max, string texture, float scale = 1)
	{
		Vector3 mid = (min + max) / 2;
		_text.Append("{\n");
		for (int axis = 0; axis < 3; axis++)
			foreach (Vector3 start in new[] { min, max })
			{
				Vector3 b = start, a = start, c = start;
				a[(axis + 1) % 3] += 64;
				c[(axis + 2) % 3] += 64;
				Face(a, b, c, mid, texture, scale);
			}
		_text.Append("}\n");
		Brushes++;
	}

	/// <summary>Smallest convex body around the points.</summary>
	public void Hull(IReadOnlyList<Vector3> points, string texture, float scale)
	{
		Vector3 mid = points.Aggregate(Vector3.Zero, (a, b) => a + b) / points.Count;
		var planes = new List<Vector4>();
		_text.Append("{\n");
		for (int i = 0; i < points.Count; i++)
			for (int j = i + 1; j < points.Count; j++)
				for (int k = j + 1; k < points.Count; k++)
				{
					Vector3 normal = Vector3.Cross(points[i] - points[j], points[k] - points[j]);
					if (normal.LengthSquared() < 1)
						continue;
					normal = Vector3.Normalize(normal);
					float d = Vector3.Dot(normal, points[j]);
					if (Vector3.Dot(normal, mid) > d)
						(normal, d) = (-normal, -d);
					if (points.Any(p => Vector3.Dot(normal, p) > d + 0.05f) || planes.Any(q => Vector3.Dot(new Vector3(q.X, q.Y, q.Z), normal) > 0.9995f && MathF.Abs(q.W - d) < 0.1f))
						continue;
					planes.Add(new Vector4(normal, d));
					Face(points[i], points[j], points[k], mid, texture, scale);
				}
		_text.Append("}\n");
		Brushes++;
	}

	public void Ground(Terrain terrain)
	{
		TerrainSpec spec = terrain.Spec;
		if (spec.Entity.Length > 0)
			Open(spec.Entity);
		for (int x = 0; x < terrain.CellsX; x++)
			for (int y = 0; y < terrain.CellsY; y++)
			{
				Vector3[] c = [terrain.Corner(x, y, 0), terrain.Corner(x, y, 1), terrain.Corner(x, y, 2), terrain.Corner(x, y, 3)];
				float low = c.Min(p => p.Z), bottom = low - spec.Thickness;
				foreach (float[] box in spec.Clear)
				{
					if (c[1].X <= box[0] || c[0].X >= box[3] || c[2].Y <= box[1] || c[0].Y >= box[4] || low <= box[2])
						continue;
					if (low < box[5] + 1)
						throw new InvalidDataException($"the ground at {c[0].X} {c[0].Y} (height {low}) cuts into the free box that ends at {box[5]}");
					bottom = MathF.Max(bottom, box[5]);
				}
				bool step = Enumerable.Range(0, 4).Any(e => IsStep(terrain, x, y, e));
				if (step && spec.CliffTexture != null)
					bottom = MathF.Min(bottom, Enumerable.Range(0, 4).Where(e => IsStep(terrain, x, y, e)).Min(e => NeighbourLow(terrain, x, y, e)) - 8);
				// a step above a free box must not reach down into it
				foreach (float[] box in spec.Clear)
					if (c[1].X > box[0] && c[0].X < box[3] && c[2].Y > box[1] && c[0].Y < box[4] && low > box[2])
						bottom = MathF.Max(bottom, box[5]);
				Prism(terrain, x, y, c, [0, 1, 2], bottom);
				Prism(terrain, x, y, c, [0, 2, 3], bottom);
			}
		if (spec.Entity.Length > 0)
			Close();
	}

	// edge e runs from corner e to e + 1: south, east, north, west
	private static bool Neighbour(Terrain t, int x, int y, int e, out int nx, out int ny)
	{
		(nx, ny) = e switch { 0 => (x, y - 1), 1 => (x + 1, y), 2 => (x, y + 1), _ => (x - 1, y) };
		return nx >= 0 && ny >= 0 && nx < t.CellsX && ny < t.CellsY;
	}

	private static (float a, float b) NeighbourEdge(Terrain t, int e, int nx, int ny) =>
		(t.Corner(nx, ny, EdgeStart(e)).Z, t.Corner(nx, ny, EdgeEnd(e)).Z);

	// the same two places, seen from the cell on the other side
	private static int EdgeStart(int e) => e switch { 0 => 3, 1 => 0, 2 => 1, _ => 2 };
	private static int EdgeEnd(int e) => e switch { 0 => 2, 1 => 3, 2 => 0, _ => 1 };

	private static bool IsStep(Terrain t, int x, int y, int e)
	{
		if (!Neighbour(t, x, y, e, out int nx, out int ny))
			return false;
		(float a, float b) = NeighbourEdge(t, e, nx, ny);
		return t.Corner(x, y, e).Z > a || t.Corner(x, y, (e + 1) % 4).Z > b;
	}

	private static float NeighbourLow(Terrain t, int x, int y, int e)
	{
		Neighbour(t, x, y, e, out int nx, out int ny);
		(float a, float b) = NeighbourEdge(t, e, nx, ny);
		return MathF.Min(a, b);
	}

	private void Prism(Terrain terrain, int x, int y, Vector3[] c, int[] tri, float bottom)
	{
		TerrainSpec spec = terrain.Spec;
		Vector3 a = c[tri[0]], b = c[tri[1]], d = c[tri[2]], down = new(0, 0, 64);
		Vector3 top = (a + b + d) / 3, inside = top with { Z = (top.Z + bottom) / 2 };
		Vector3 normal = Vector3.Normalize(Vector3.Cross(b - a, d - a));
		float slope = MathF.Acos(Math.Clamp(MathF.Abs(normal.Z), 0, 1)) * 180 / MathF.PI;
		Material material = spec.Materials.FirstOrDefault(m => slope >= m.Slope[0] && slope <= m.Slope[1] && top.Z >= m.Height[0] && top.Z <= m.Height[1]
			&& (m.Near == null || Vector2.Distance(new Vector2(top.X, top.Y), new Vector2(m.Near[0], m.Near[1])) <= m.Near[2])) ?? spec.Materials[^1];
		_text.Append("{\n");
		Face(a, b, d, inside, material.Texture, material.Scale);
		Face(a with { Z = bottom }, b with { Z = bottom }, d with { Z = bottom }, inside, Hidden, 1);
		for (int i = 0; i < 3; i++)
		{
			int from = tri[i], to = tri[(i + 1) % 3];
			bool open = to == (from + 1) % 4 && spec.CliffTexture != null && IsStep(terrain, x, y, from);
			Face(c[from], c[from] - down, c[to], inside, open ? spec.CliffTexture! : Hidden, open ? spec.CliffScale : 1);
		}
		_text.Append("}\n");
		Brushes++;
	}

	public void Rocks(Terrain terrain, Scatter s, int seed)
	{
		var random = new Random(seed);
		float Between(float a, float b) => a + (b - a) * random.NextSingle();
		for (int n = 0, tries = 0; n < s.Count && tries < s.Count * 50; tries++)
		{
			Vector2 at = new(Between(s.Rect[0], s.Rect[2]), Between(s.Rect[1], s.Rect[3]));
			// small rocks are more frequent than large ones
			float share = random.NextSingle(), radius = s.Radius[0] + (s.Radius[1] - s.Radius[0]) * share * share * share;
			if (s.Avoid.Any(a => Vector2.Distance(at, new Vector2(a[0], a[1])) < a[2] + radius) || s.AvoidLines.Any(l => LineDistance(at, l) < l[4] + radius))
				continue;
			float ground = terrain.HeightAt(at.X, at.Y), flat = Between(0.5f, 0.95f);
			var points = new List<Vector3>();
			for (int i = 0; i < 11; i++)
			{
				// spread evenly over a ball, then moved
				float z = 1 - 2 * (i + 0.5f) / 11, turn = i * 2.39996f + Between(-0.4f, 0.4f), r = MathF.Sqrt(1 - z * z), size = radius * Between(0.72f, 1.1f);
				points.Add(new Vector3(MathF.Round(at.X + MathF.Cos(turn) * r * size), MathF.Round(at.Y + MathF.Sin(turn) * r * size), MathF.Round(ground + radius * 0.2f + z * size * flat)));
			}
			Hull(points, s.Texture, s.Scale);
			n++;
		}
	}

	private static float LineDistance(Vector2 p, float[] l)
	{
		Vector2 a = new(l[0], l[1]), b = new(l[2], l[3]);
		float t = Math.Clamp(Vector2.Dot(p - a, b - a) / MathF.Max((b - a).LengthSquared(), 1), 0, 1);
		return Vector2.Distance(p, a + (b - a) * t);
	}

	public void SkyWalls(TerrainSpec spec, SkyBox sky)
	{
		float x0 = spec.Min[0], y0 = spec.Min[1], x1 = x0 + spec.Size[0], y1 = y0 + spec.Size[1], w = sky.Wall, b = sky.Bottom, t = sky.Top;
		Box(new(x0 - w, y0 - w, b - w), new(x1 + w, y1 + w, b), sky.Texture);
		Box(new(x0 - w, y0 - w, t), new(x1 + w, y1 + w, t + w), sky.Texture);
		Box(new(x0 - w, y0 - w, b), new(x0, y1 + w, t), sky.Texture);
		Box(new(x1, y0 - w, b), new(x1 + w, y1 + w, t), sky.Texture);
		Box(new(x0, y0 - w, b), new(x1, y0, t), sky.Texture);
		Box(new(x0, y1, b), new(x1, y1 + w, t), sky.Texture);
	}

	/// <summary>
	/// Puts the landscape into a map: sky walls into the worldspawn, ground and rocks as entities at the end.
	/// Everything between the two marks of an earlier run is replaced.
	/// </summary>
	public static string Merge(string map, Terrain terrain, out int brushes)
	{
		const string begin = "// pxterrain begin\n", end = "// pxterrain end\n";
		map = map.Replace("\r\n", "\n");
		for (int from; (from = map.IndexOf(begin, StringComparison.Ordinal)) >= 0;)
		{
			int to = map.IndexOf(end, from, StringComparison.Ordinal);
			if (to < 0)
				throw new InvalidDataException("the mark \"pxterrain end\" is missing");
			map = map.Remove(from, to + end.Length - from);
		}
		int close = map.IndexOf("\n}\n", StringComparison.Ordinal);
		if (!map.TrimStart().StartsWith('{') && !map.TrimStart().StartsWith("//") || close < 0)
			throw new InvalidDataException("this is no map file");
		// brushes of the worldspawn end with "}" as well, so count the brackets
		int depth = 0, at = 0;
		foreach (string line in map.Split('\n'))
		{
			if (line.Trim() == "{") depth++;
			if (line.Trim() == "}" && --depth == 0) break;
			at += line.Length + 1;
		}
		TerrainSpec spec = terrain.Spec;
		var world = new MapWriter();
		var rest = new MapWriter();
		if (spec.Sky != null)
			world.SkyWalls(spec, spec.Sky);
		(spec.Entity.Length > 0 ? rest : world).Ground(terrain);
		if (spec.Rocks.Count > 0)
		{
			rest.Open("func_detail", ("zhlt_detaillevel", "2"));
			for (int i = 0; i < spec.Rocks.Count; i++)
				rest.Rocks(terrain, spec.Rocks[i], spec.Seed * 31 + spec.Rocks[i].Seed + i);
			rest.Close();
		}
		brushes = world.Brushes + rest.Brushes;
		string tail = map[at..].TrimEnd('\n') + "\n";
		return map[..at] + begin + world + end + tail + begin + rest + end;
	}
}
