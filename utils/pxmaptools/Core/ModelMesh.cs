// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

namespace PxMapTools;

public sealed class MeshOptions
{
	/// <summary>Largest edge of a triangle. Static models are lit at their corners, so large walls need some between.</summary>
	public double Grid { get; set; } = 128;
	/// <summary>Edges below this angle look round.</summary>
	public double SmoothAngle { get; set; } = 50;
	/// <summary>Place of the map that becomes the origin of the model, null for the middle of the underside.</summary>
	public Vec? Origin { get; set; }
	/// <summary>Only entities with this targetname or class, empty for all.</summary>
	public HashSet<string> Only { get; } = new(StringComparer.OrdinalIgnoreCase);
	/// <summary>Only brushes with their middle in this box.</summary>
	public (Vec min, Vec max)? Box { get; set; }
	/// <summary>Largest distance between a curve and its triangles.</summary>
	public double CurveError { get; set; } = 1;
}

public readonly record struct Vertex(Vec Position, Vec Normal, double U, double V);

/// <summary>Triangles made from the brushes and curves of a map.</summary>
public sealed class ModelMesh
{
	/// <summary>Limits of the model format for one part. Collision only works with the first part.</summary>
	public const int MaxVertices = 16384, MaxTriangles = 65535;

	private const double Epsilon = 0.02;
	private static readonly HashSet<string> Hidden = new(StringComparer.OrdinalIgnoreCase)
		{ "NULL", "SKY", "HINT", "SKIP", "SOLIDHINT", "BEVEL", "BEVELBRUSH", "BOUNDINGBOX", "BLACK_HIDDEN", "NOCLIP", "SPLITFACE", "CONTENTEMPTY" };

	private sealed record Face(Side Side, List<Vec> Points)
	{
		// the texture is moved near 0, models store texture coordinates with half precision
		public double MoveU, MoveV;
	}

	private sealed class Solid
	{
		public required List<Side> Sides;
		public required List<Face> Faces;
		public Vec Min, Max;
		public bool Carves;
	}

	public Dictionary<string, List<Vertex[]>> Triangles { get; } = new(StringComparer.OrdinalIgnoreCase);
	/// <summary>What things collide with: also invisible faces and clip brushes, but without parts that can be walked through.</summary>
	public Dictionary<string, List<Vertex[]>> Collision { get; } = new(StringComparer.OrdinalIgnoreCase);
	public List<string> Warnings { get; } = [];
	public Vec Origin { get; private set; }
	public Vec Min { get; private set; }
	public Vec Max { get; private set; }
	public int VertexCount { get; private set; }
	public int TriangleCount => Triangles.Values.Sum(t => t.Count);
	public int CollisionCount => Collision.Values.Sum(t => t.Count);
	public double Grid { get; private set; }
	public int BrushCount { get; private set; }

	public ModelMesh(List<MapEntity> map, MeshOptions options, Func<string, (int width, int height)> size)
	{
		var faces = new List<Face>();
		var curves = new List<(string texture, Vertex[] triangle)>();
		Vec? originBrush = null;
		var world = new List<Solid>();
		var contact = new List<Solid>();
		var contactCurves = new List<(string texture, Vertex[] triangle)>();
		foreach (MapEntity entity in map)
		{
			string name = entity.ClassName;
			if (entity.Brushes.Count + entity.Patches.Count == 0 || options.Only.Count > 0 && !options.Only.Contains(name) && !options.Only.Contains(entity.Value("targetname")))
				continue;
			bool part = name.Equals("worldspawn", StringComparison.OrdinalIgnoreCase) || name.StartsWith("func_detail", StringComparison.OrdinalIgnoreCase) || name.Equals("func_group", StringComparison.OrdinalIgnoreCase);
			if (!part && options.Only.Count == 0 && (name.StartsWith("trigger_", StringComparison.OrdinalIgnoreCase) || name is "func_ladder" or "func_water" or "func_buyzone" or "func_mortar_field"))
			{
				Warnings.Add($"{name} is left out");
				continue;
			}
			bool passable = name.Equals("func_illusionary", StringComparison.OrdinalIgnoreCase) || entity.Value("zhlt_noclip") == "1";
			List<Solid> group = part ? world : [];
			foreach (List<Side> sides in Rounded(entity, size))
			{
				if (sides.Any(s => s.Texture.Equals("ORIGIN", StringComparison.OrdinalIgnoreCase)))
				{
					if (Make(sides) is { } marker)
						originBrush ??= (marker.Min + marker.Max) * 0.5;
					continue;
				}
				if (sides.Any(s => IsLiquid(s.Texture)))
				{
					Warnings.Add($"liquid \"{sides[0].Texture}\" is left out, models can't hold water");
					continue;
				}
				if (Make(sides) is not { } solid)
				{
					Warnings.Add("a brush without a volume is left out");
					continue;
				}
				Vec middle = (solid.Min + solid.Max) * 0.5;
				if (options.Box is { } box && Enumerable.Range(0, 3).Any(i => middle[i] < box.min[i] || middle[i] > box.max[i]))
					continue;
				if (!passable && !sides.Any(s => Empty.Contains(s.Texture)))
					contact.Add(solid);
				if (sides.All(s => IsClip(s.Texture)))
					continue;
				group.Add(solid);
				BrushCount++;
			}
			if (!part)
				faces.AddRange(Carve(group));
			foreach (Patch patch in entity.Patches)
			{
				var triangles = Divide(patch, options.CurveError).Select(t => (patch.Texture, t)).ToList();
				if (!IsHidden(patch.Texture))
					curves.AddRange(triangles);
				if (!passable)
					contactCurves.AddRange(triangles);
			}
		}
		faces.AddRange(Carve(world));
		if (faces.Count == 0 && curves.Count == 0)
			throw new InvalidDataException("there are no visible faces in the map (or none that match the choice)");

		IEnumerable<Vec> all = faces.SelectMany(f => f.Points).Concat(curves.SelectMany(c => c.triangle.Select(v => v.Position)));
		(Min, Max) = (all.Aggregate(Vec.Min), all.Aggregate(Vec.Max));
		Origin = options.Origin ?? originBrush ?? new Vec((Min.X + Max.X) / 2, (Min.Y + Max.Y) / 2, Min.Z);

		foreach (Face face in faces)
		{
			(int width, int height) = size(face.Side.Texture);
			// a multiple of the texture, so nothing moves
			face.MoveU = Math.Floor(face.Points.Min(p => Vec.Dot(p, face.Side.S) + face.Side.ShiftS) / width);
			face.MoveV = Math.Floor(face.Points.Min(p => Vec.Dot(p, face.Side.T) + face.Side.ShiftT) / height);
		}

		// a coarser grid if the model gets too large
		for (Grid = options.Grid; ; Grid *= 2)
		{
			bool last = Grid <= 0 || Grid > 4096;
			VertexCount = Assemble(Triangles, last ? faces : faces.SelectMany(f => Cut(f, Grid)).ToList(), curves, options.SmoothAngle, size);
			if (VertexCount <= MaxVertices && TriangleCount <= MaxTriangles)
				break;
			if (last)
				throw new InvalidDataException($"{VertexCount} vertices and {TriangleCount} triangles are too many for a model that can be walked on (limit {MaxVertices} and {MaxTriangles}). Divide it with --box or --only.");
		}
		if (options.Grid > 0 && Grid != options.Grid)
			Warnings.Add($"the model is large, triangles have edges up to {(Grid > 4096 ? "any length" : Grid + " units")} instead of {options.Grid}");

		// invisible faces take the most frequent texture: it decides about the sounds of steps
		string common = Triangles.MaxBy(t => t.Value.Count).Key;
		int vertices = Assemble(Collision, Carve(contact, true).Select(f => IsHidden(f.Side.Texture) ? f with { Side = f.Side with { Texture = common } } : f).ToList(),
			contactCurves.Select(c => (IsHidden(c.texture) ? common : c.texture, c.triangle)).ToList(), 0, size);
		if (vertices > MaxVertices || CollisionCount > MaxTriangles)
			throw new InvalidDataException($"the collision shape has {vertices} vertices and {CollisionCount} triangles, that is too many (limit {MaxVertices} and {MaxTriangles}). Divide the model with --box or --only.");
	}

	// brushes that only help the compiler
	private static readonly HashSet<string> Empty = new(StringComparer.OrdinalIgnoreCase) { "HINT", "SKIP", "SOLIDHINT", "BOUNDINGBOX", "NOCLIP", "SPLITFACE", "CONTENTEMPTY", "SKY" };
	private static bool IsClip(string texture) => texture.StartsWith("clip", StringComparison.OrdinalIgnoreCase);

	public static bool IsHidden(string texture) => Hidden.Contains(texture) || texture.StartsWith("aaatrigger", StringComparison.OrdinalIgnoreCase) || texture.StartsWith("clip", StringComparison.OrdinalIgnoreCase) || texture.StartsWith("content", StringComparison.OrdinalIgnoreCase);
	private static bool IsLiquid(string texture) => texture[0] is '!' or '*';

	private IEnumerable<List<Side>> Rounded(MapEntity entity, Func<string, (int, int)> size)
	{
		string? shape = RoundShapes.ShapeOf(entity);
		if (shape == null || entity.ClassName.Equals("worldspawn", StringComparison.OrdinalIgnoreCase))
			return entity.Brushes;
		return entity.Brushes.SelectMany(brush =>
		{
			if (brush.Any(s => s.Texture.Equals("ORIGIN", StringComparison.OrdinalIgnoreCase)))
				return [brush];
			List<List<Side>>? round = RoundShapes.Build(entity, shape, brush, size);
			if (round == null)
				Warnings.Add($"{entity.ClassName}: a brush can't be made round, only boxes can and the wall must fit");
			return round ?? [brush];
		});
	}

	private static Solid? Make(List<Side> sides)
	{
		var faces = new List<Face>();
		for (int i = 0; i < sides.Count; i++)
		{
			Side side = sides[i];
			// a second side in the same plane adds nothing
			if (sides.Take(i).Any(o => Vec.Dot(o.Normal, side.Normal) > 0.99999 && Math.Abs(o.Distance - side.Distance) < Epsilon))
				continue;
			Vec up = Math.Abs(side.Normal.Z) > 0.8 ? new(1, 0, 0) : new(0, 0, 1);
			Vec a = Vec.Cross(up, side.Normal).Unit * 65536, b = Vec.Cross(side.Normal, a.Unit).Unit * 65536;
			// counterclockwise, seen from outside
			List<Vec> points = [side.Point - a - b, side.Point + a - b, side.Point + a + b, side.Point - a + b];
			foreach (Side other in sides)
				if (!ReferenceEquals(other, side) && points.Count > 0 && !(Vec.Dot(other.Normal, side.Normal) > 0.99999 && Math.Abs(other.Distance - side.Distance) < Epsilon))
					points = Split(points, other).back;
			points = Clean(points);
			if (points.Count >= 3)
				faces.Add(new Face(side, points));
		}
		if (faces.Count < 4)
			return null;
		IEnumerable<Vec> all = faces.SelectMany(f => f.Points);
		return new Solid { Sides = sides, Faces = faces, Min = all.Aggregate(Vec.Min), Max = all.Aggregate(Vec.Max), Carves = sides.All(s => s.Texture[0] != '{') };
	}

	private static List<Vec> Clean(List<Vec> points)
	{
		var result = new List<Vec>();
		foreach (Vec p in points)
			if (result.Count == 0 || (result[^1] - p).Length > Epsilon)
				result.Add(p);
		while (result.Count > 1 && (result[0] - result[^1]).Length <= Epsilon)
			result.RemoveAt(result.Count - 1);
		return result;
	}

	private static (List<Vec> front, List<Vec> back) Split(List<Vec> points, Side plane)
	{
		var front = new List<Vec>();
		var back = new List<Vec>();
		for (int i = 0; i < points.Count; i++)
		{
			Vec a = points[i], b = points[(i + 1) % points.Count];
			double da = Vec.Dot(plane.Normal, a) - plane.Distance, db = Vec.Dot(plane.Normal, b) - plane.Distance;
			if (da > -Epsilon / 4) front.Add(a);
			if (da < Epsilon / 4) back.Add(a);
			if (da > Epsilon / 4 && db < -Epsilon / 4 || da < -Epsilon / 4 && db > Epsilon / 4)
			{
				Vec m = a + (b - a) * (da / (da - db));
				front.Add(m);
				back.Add(m);
			}
		}
		return (front, back);
	}

	private static double Area(List<Vec> points)
	{
		Vec sum = default;
		for (int i = 1; i + 1 < points.Count; i++)
			sum += Vec.Cross(points[i] - points[0], points[i + 1] - points[0]);
		return sum.Length / 2;
	}

	/// <summary>Faces without the parts that lie inside of other brushes.</summary>
	private static List<Face> Carve(List<Solid> solids, bool contact = false)
	{
		var results = new List<Face>[solids.Count];
		Parallel.For(0, solids.Count, i =>
		{
			var done = new List<Face>();
			foreach (Face face in solids[i].Faces)
			{
				if (!contact && IsHidden(face.Side.Texture))
					continue;
				Vec min = face.Points.Aggregate(Vec.Min), max = face.Points.Aggregate(Vec.Max);
				List<List<Vec>> pieces = [face.Points];
				for (int j = 0; j < solids.Count && pieces.Count > 0; j++)
				{
					Solid other = solids[j];
					// a fence hides nothing, unless the neighbour is the same kind
					if (j == i || !contact && !other.Carves && solids[i].Carves)
						continue;
					if (Enumerable.Range(0, 3).Any(a => min[a] > other.Max[a] + Epsilon || max[a] < other.Min[a] - Epsilon))
						continue;
					pieces = pieces.SelectMany(p => Outside(p, face.Side, other, j < i)).ToList();
				}
				done.AddRange(pieces.Select(p => new Face(face.Side, p)));
			}
			results[i] = done;
		});
		return results.SelectMany(r => r).ToList();
	}

	private static List<List<Vec>> Outside(List<Vec> piece, Side own, Solid other, bool earlier)
	{
		var kept = new List<List<Vec>>();
		List<Vec> rest = piece;
		foreach (Side side in other.Sides)
		{
			double low = double.MaxValue, high = double.MinValue;
			foreach (Vec p in rest)
			{
				double d = Vec.Dot(side.Normal, p) - side.Distance;
				(low, high) = (Math.Min(low, d), Math.Max(high, d));
			}
			if (high < Epsilon && low > -Epsilon)
			{
				// in one plane: the earlier brush keeps its face, touching brushes hide each other
				if (Vec.Dot(side.Normal, own.Normal) > 0 && !earlier)
					return [piece];
				continue;
			}
			if (low > -Epsilon)
				return [piece];
			if (high < Epsilon)
				continue;
			(List<Vec> front, List<Vec> back) = Split(rest, side);
			front = Clean(front);
			if (front.Count >= 3 && Area(front) > 0.01)
				kept.Add(front);
			rest = Clean(back);
			if (rest.Count < 3 || Area(rest) < 0.01)
				return [piece];
		}
		return kept;
	}

	private static IEnumerable<Face> Cut(Face face, double grid)
	{
		var pieces = new List<List<Vec>> { face.Points };
		for (int axis = 0; axis < 3; axis++)
		{
			Vec normal = axis == 0 ? new(1, 0, 0) : axis == 1 ? new(0, 1, 0) : new(0, 0, 1);
			var next = new List<List<Vec>>();
			foreach (List<Vec> piece in pieces)
			{
				List<Vec> rest = piece;
				double low = piece.Min(p => p[axis]), high = piece.Max(p => p[axis]);
				for (double at = (Math.Floor(low / grid) + 1) * grid; at < high - 1; at += grid)
				{
					if (at < low + 1)
						continue;
					(List<Vec> front, List<Vec> back) = Split(rest, new Side(normal, at, "", default, 0, default, 0));
					if ((back = Clean(back)).Count >= 3)
						next.Add(back);
					rest = Clean(front);
				}
				if (rest.Count >= 3)
					next.Add(rest);
			}
			pieces = next;
		}
		return pieces.Select(p => new Face(face.Side, p) { MoveU = face.MoveU, MoveV = face.MoveV });
	}

	private static (long, long, long) Key(Vec p, double size) => ((long)Math.Floor(p.X / size), (long)Math.Floor(p.Y / size), (long)Math.Floor(p.Z / size));

	private int Assemble(Dictionary<string, List<Vertex[]>> result, List<Face> faces, List<(string texture, Vertex[] triangle)> curves, double smooth, Func<string, (int width, int height)> size)
	{
		// corners that are almost the same become one
		var cells = new Dictionary<(long, long, long), List<int>>();
		var points = new List<Vec>();
		int Index(Vec p)
		{
			(long x, long y, long z) = Key(p, 1);
			for (long i = x - 1; i <= x + 1; i++)
				for (long j = y - 1; j <= y + 1; j++)
					for (long k = z - 1; k <= z + 1; k++)
						if (cells.TryGetValue((i, j, k), out List<int>? near))
							foreach (int n in near)
								if ((points[n] - p).Length < 0.06)
									return n;
			if (!cells.TryGetValue((x, y, z), out List<int>? cell))
				cells[(x, y, z)] = cell = [];
			cell.Add(points.Count);
			points.Add(p);
			return points.Count - 1;
		}

		var loops = faces.Select(f => (face: f, corners: f.Points.Select(Index).Distinct().ToList())).Where(l => l.corners.Count >= 3).ToList();
		foreach ((_, Vertex[] triangle) in curves)
			foreach (Vertex v in triangle)
				Index(v.Position);

		// corners of neighbours on an edge belong to it, otherwise fine cracks show
		const double block = 32;
		var blocks = new Dictionary<(long, long, long), List<int>>();
		for (int i = 0; i < points.Count; i++)
		{
			(long, long, long) key = Key(points[i], block);
			if (!blocks.TryGetValue(key, out List<int>? list))
				blocks[key] = list = [];
			list.Add(i);
		}
		var filled = new List<int>[loops.Count];
		Parallel.For(0, loops.Count, n =>
		{
			List<int> corners = loops[n].corners;
			var line = new List<int>();
			for (int i = 0; i < corners.Count; i++)
			{
				Vec a = points[corners[i]], b = points[corners[(i + 1) % corners.Count]], d = b - a;
				double length = d.Length;
				var on = new SortedList<double, int>();
				var seen = new HashSet<(long, long, long)>();
				for (double s = 0; s <= length + 8; s += 8)
				{
					Vec at = a + d * (Math.Min(s, length) / length);
					foreach (Vec shift in new Vec[] { new(-0.1, -0.1, -0.1), new(0.1, 0.1, 0.1), new(0.1, -0.1, 0.1), new(-0.1, 0.1, 0.1), new(0.1, 0.1, -0.1) })
						if (seen.Add(Key(at + shift, block)) && blocks.TryGetValue(Key(at + shift, block), out List<int>? near))
							foreach (int k in near)
							{
								double t = Vec.Dot(points[k] - a, d) / length;
								if (t > 0.1 && t < length - 0.1 && (points[k] - a - d * (t / length)).Length < 0.05 && !corners.Contains(k))
									on.TryAdd(t, k);
							}
				}
				line.Add(corners[i]);
				line.AddRange(on.Values);
			}
			filled[n] = line;
		});

		// normals: mean of all faces at a corner that lie within the angle
		var around = new List<(Vec normal, double weight)>[points.Count];
		void Collect(int at, Vec normal, double weight)
		{
			around[at] ??= [];
			int same = around[at].FindIndex(e => Vec.Dot(e.normal, normal) > 0.9999);
			if (same < 0)
				around[at].Add((normal, weight));
			else
				around[at][same] = (normal, around[at][same].weight + weight);
		}
		for (int n = 0; n < loops.Count; n++)
		{
			double area = Area(loops[n].face.Points);
			foreach (int k in filled[n])
				Collect(k, loops[n].face.Side.Normal, area);
		}
		double limit = Math.Cos(smooth * Math.PI / 180);
		Vec Normal(int at, Vec own) => around[at].Where(e => Vec.Dot(e.normal, own) >= limit - 1e-6).Aggregate(default(Vec), (sum, e) => sum + e.normal * Math.Sqrt(e.weight)) is { Length: > 1e-6 } v ? v.Unit : own;

		result.Clear();
		void Add(string texture, Vertex[] triangle)
		{
			if (!result.TryGetValue(texture, out List<Vertex[]>? list))
				result[texture] = list = [];
			list.Add(triangle);
		}
		int extra = 0;
		for (int n = 0; n < loops.Count; n++)
		{
			(Face face, _) = loops[n];
			(int width, int height) = size(face.Side.Texture);
			Vertex Corner(Vec p, Vec normal) => new(p - Origin, normal,
				(Vec.Dot(p, face.Side.S) + face.Side.ShiftS) / width - face.MoveU, 1 - ((Vec.Dot(p, face.Side.T) + face.Side.ShiftT) / height - face.MoveV));
			List<int> loop = filled[n];
			Vertex[] corners = loop.Select(k => Corner(points[k], Normal(k, face.Side.Normal))).ToArray();
			double Size(int i, int j, int k) => Vec.Cross(points[loop[j]] - points[loop[i]], points[loop[k]] - points[loop[i]]).Length;
			int count = loop.Count, root = Enumerable.Range(0, count).FirstOrDefault(r => Enumerable.Range(1, count - 2).All(i => Size(r, (r + i) % count, (r + i + 1) % count) > 0.02), -1);
			if (root >= 0)
				for (int i = 1; i + 1 < count; i++)
					Add(face.Side.Texture, [corners[root], corners[(root + i) % count], corners[(root + i + 1) % count]]);
			else
			{
				// corners on every edge: triangles around the middle
				Vertex middle = Corner(loop.Aggregate(default(Vec), (sum, k) => sum + points[k]) * (1.0 / count), face.Side.Normal);
				extra++;
				for (int i = 0; i < count; i++)
					Add(face.Side.Texture, [middle, corners[i], corners[(i + 1) % count]]);
			}
		}
		foreach ((string texture, Vertex[] triangle) in curves)
			Add(texture, triangle.Select(v => v with { Position = v.Position - Origin }).ToArray());
		return points.Count + extra;
	}

	private static IEnumerable<Vertex[]> Divide(Patch patch, double error)
	{
		// the same number of steps for a whole curve, so its parts meet
		int Steps(bool across)
		{
			double worst = 0;
			int width = across ? patch.Width : patch.Height, height = across ? patch.Height : patch.Width;
			Vec At(int along, int other) => across ? patch.Points[other * patch.Width + along] : patch.Points[along * patch.Width + other];
			for (int other = 0; other < height; other++)
				for (int i = 0; i + 2 < width; i += 2)
					worst = Math.Max(worst, ((At(i, other) + At(i + 2, other)) * 0.5 - At(i + 1, other)).Length / 2);
			return Math.Clamp((int)Math.Ceiling(Math.Sqrt(worst / error)), 1, 16);
		}
		int stepsX = Steps(true), stepsY = Steps(false);
		int columns = (patch.Width - 1) / 2 * stepsX + 1, rows = (patch.Height - 1) / 2 * stepsY + 1;
		var grid = new Vertex[columns, rows];
		for (int x = 0; x < columns; x++)
			for (int y = 0; y < rows; y++)
			{
				int px = Math.Min(x / stepsX, (patch.Width - 1) / 2 - 1), py = Math.Min(y / stepsY, (patch.Height - 1) / 2 - 1);
				double s = (double)x / stepsX - px, t = (double)y / stepsY - py;
				double[] a = [(1 - s) * (1 - s), 2 * s * (1 - s), s * s], b = [(1 - t) * (1 - t), 2 * t * (1 - t), t * t], da = [2 * s - 2, 2 - 4 * s, 2 * s], db = [2 * t - 2, 2 - 4 * t, 2 * t];
				Vec p = default, dx = default, dy = default;
				double u = 0, v = 0;
				for (int i = 0; i < 3; i++)
					for (int j = 0; j < 3; j++)
					{
						int k = (py * 2 + j) * patch.Width + px * 2 + i;
						p += patch.Points[k] * (a[i] * b[j]);
						dx += patch.Points[k] * (da[i] * b[j]);
						dy += patch.Points[k] * (a[i] * db[j]);
						u += patch.Coordinates[k].u * a[i] * b[j];
						v += patch.Coordinates[k].v * a[i] * b[j];
					}
				grid[x, y] = new Vertex(p, Vec.Cross(dy, dx).Unit, u, 1 - v);
			}
		for (int x = 0; x + 1 < columns; x++)
			for (int y = 0; y + 1 < rows; y++)
				foreach (Vertex[] t in new Vertex[][] { [grid[x, y], grid[x, y + 1], grid[x + 1, y + 1]], [grid[x, y], grid[x + 1, y + 1], grid[x + 1, y]] })
				{
					Vec normal = Vec.Cross(t[1].Position - t[0].Position, t[2].Position - t[0].Position);
					if (normal.Length < 0.01)
						continue;
					// a corner where a side of the curve shrinks to a point has no normal of its own
					yield return t.Select(c => c.Normal.Length < 0.5 ? c with { Normal = normal.Unit } : c).ToArray();
				}
	}
}
