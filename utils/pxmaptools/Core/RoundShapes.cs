// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

namespace PxMapTools;

/// <summary>
/// The key "_round": turns boxes into columns, pipes, arches, gateways, balls and domes.
/// Gives the same shapes and textures as utils/pxcsg/roundbrush.cpp, change both together.
/// </summary>
public static class RoundShapes
{
	private const double Tolerance = 0.5, Smallest = 1;

	private sealed class Box
	{
		public Vec Center;
		public readonly Vec[] Axis = new Vec[3];
		public readonly double[] Half = new double[3];
		public readonly Side[,] Sides = new Side[3, 2];
		public Vec At(double u, double w, double z) => Center + Axis[0] * u + Axis[1] * w + Axis[2] * z;
	}

	/// <summary>Shape of an entity, null if its brushes stay as they are.</summary>
	public static string? ShapeOf(MapEntity entity)
	{
		string shape = entity.Value("_round").ToLowerInvariant();
		if (shape.Length == 0 && entity.ClassName.Equals("func_detail_round", StringComparison.OrdinalIgnoreCase))
			shape = "cylinder";
		return shape switch
		{
			"" or "0" or "none" => null,
			"1" or "cylinder" => "cylinder",
			"pipe" or "arch" or "gate" or "ball" or "dome" => shape,
			_ => throw new InvalidDataException($"unknown _round shape \"{shape}\""),
		};
	}

	/// <summary>Brushes that replace the box, null if the brush is no box or the wall does not fit.</summary>
	public static List<List<Side>>? Build(MapEntity entity, string shape, List<Side> brush, Func<string, (int width, int height)> size)
	{
		int axis = entity.Value("_round_axis").ToLowerInvariant() switch { "x" => 0, "y" => 1, "z" => 2, _ => -1 };
		bool standing = shape is "arch" or "gate";
		Box? box;
		if (standing && axis != 0 && axis != 1)
		{
			box = ReadBox(brush, 0);
			axis = box != null && box.Half[0] < box.Half[2] ? 1 : 0;
		}
		box = ReadBox(brush, axis < 0 ? 2 : axis);
		if (box == null)
			return null;
		double wall = entity.Number("_round_wall", 16), taper = Math.Clamp(entity.Number("_round_taper", 1), 0, 1);
		double height = standing ? box.Half[1] * 2 : box.Half[1], radius = Math.Max(box.Half[0], height);
		if ((shape is "pipe" or "arch" or "gate") && (wall < Smallest || wall > Math.Min(box.Half[0], height) - Smallest))
			return null;
		int wanted = (int)entity.Number("_round_segments", 0);
		int Count(double r, int limit)
		{
			double count = wanted > 0 ? wanted : r > Tolerance ? Math.PI / Math.Acos(1 - Tolerance / r) : 0;
			return Math.Clamp((int)Math.Ceiling(count / 4 - 0.001) * 4, 8, limit);
		}
		return shape switch
		{
			"pipe" or "arch" => Pipe(box, Count(radius, 64), wall, standing, size),
			"gate" => Gate(box, Count(box.Half[0] - wall, 64), wall, size),
			"ball" or "dome" => [Ball(box, Count(Math.Max(radius, box.Half[2]), 24), shape == "dome", size)],
			_ => [Cylinder(box, Count(radius, 64), taper, size)],
		};
	}

	private static Box? ReadBox(List<Side> sides, int wanted)
	{
		if (sides.Count != 6)
			return null;
		var pairs = new List<(int a, int b)>();
		for (int i = 0; i < 6; i++)
			for (int j = i + 1; j < 6; j++)
			{
				double dot = Vec.Dot(sides[i].Normal, sides[j].Normal);
				if (dot < -0.9999)
					pairs.Add((i, j));
				else if (Math.Abs(dot) > 0.001)
					return null;
			}
		if (pairs.Count != 3)
			return null;
		void Closest(int first, int n)
		{
			int best = first;
			for (int i = first + 1; i < 3; i++)
				if (Math.Abs(sides[pairs[i].a].Normal[n]) > Math.Abs(sides[pairs[best].a].Normal[n]) + 0.001)
					best = i;
			(pairs[first], pairs[best]) = (pairs[best], pairs[first]);
		}
		Closest(0, wanted);
		Closest(1, wanted == 0 ? 1 : 0);
		int[] order = [1, 2, 0], positive = [wanted == 0 ? 1 : 0, wanted == 2 ? 1 : 2, wanted];
		var box = new Box();
		for (int i = 0; i < 3; i++)
		{
			(int lo, int hi) = pairs[order[i]];
			if (sides[hi].Normal[positive[i]] < sides[lo].Normal[positive[i]])
				(lo, hi) = (hi, lo);
			box.Axis[i] = sides[hi].Normal;
			box.Half[i] = (sides[hi].Distance + sides[lo].Distance) / 2;
			box.Center += sides[hi].Normal * ((sides[hi].Distance - sides[lo].Distance) / 2);
			box.Sides[i, 0] = sides[lo];
			box.Sides[i, 1] = sides[hi];
			if (box.Half[i] * 2 < Smallest)
				return null;
		}
		return box;
	}

	/// <summary>The texture of a flat side, led around a curve.</summary>
	private sealed class Wrap
	{
		private readonly Side _side;
		private double _alongS, _alongT;
		private readonly double _acrossS, _acrossT, _startS, _startT;

		public Wrap(Side side, Vec origin, Vec tangent, Vec axis)
		{
			_side = side;
			(_alongS, _alongT) = (Vec.Dot(side.S, tangent), Vec.Dot(side.T, tangent));
			(_acrossS, _acrossT) = (Vec.Dot(side.S, axis), Vec.Dot(side.T, axis));
			(_startS, _startT) = (Vec.Dot(side.S, origin) + side.ShiftS, Vec.Dot(side.T, origin) + side.ShiftT);
		}

		// a closed curve needs a whole number of repetitions
		public Wrap Close(double length, Func<string, (int width, int height)> size)
		{
			(int width, int height) = size(_side.Texture);
			double Whole(double along, int pixels)
			{
				double count = pixels > 0 ? length * along / pixels : 0;
				return Math.Abs(count) < 0.01 ? along : along * Math.Max(1, Math.Floor(Math.Abs(count) + 0.5)) / Math.Abs(count);
			}
			(_alongS, _alongT) = (Whole(_alongS, width), Whole(_alongT, height));
			return this;
		}

		public Side Apply(Vec a, Vec b, Vec c, Vec inside, Vec center, Vec tangent, Vec axis, double s, double m, double stretch = 1)
		{
			Vec u = tangent * (_alongS * stretch) + axis * _acrossS, v = tangent * (_alongT * stretch) + axis * _acrossT;
			return Outward(a, b, c, inside, _side.Texture, u, _startS + s * _alongS + m * _acrossS - Vec.Dot(center, u), v, _startT + s * _alongT + m * _acrossT - Vec.Dot(center, v));
		}
	}

	private static Side Outward(Vec a, Vec b, Vec c, Vec inside, string texture, Vec s, double shiftS, Vec t, double shiftT)
	{
		Side side = Side.Through(a, b, c, texture, s, shiftS, t, shiftT);
		return Vec.Dot(side.Normal, inside) > side.Distance ? side with { Normal = side.Normal * -1, Distance = -side.Distance } : side;
	}

	private static Side Like(Side side, Vec a, Vec b, Vec c, Vec inside) => Outward(a, b, c, inside, side.Texture, side.S, side.ShiftS, side.T, side.ShiftT);

	private sealed class Curve
	{
		public readonly List<(double u, double w)> Points = [];
		private readonly List<double> _lengths = [];

		public Curve(double cu, double cw, double ru, double rw, double turn, int segments)
		{
			for (int i = 0; i <= segments; i++)
			{
				double c = Math.Cos(turn * i / segments), s = Math.Sin(turn * i / segments);
				(double u, double w) p = (cu + ru * (Math.Abs(c) < 1e-9 ? 0 : c), cw + rw * (Math.Abs(s) < 1e-9 ? 0 : s));
				_lengths.Add(i == 0 ? 0 : _lengths[^1] + Math.Sqrt((p.u - Points[^1].u) * (p.u - Points[^1].u) + (p.w - Points[^1].w) * (p.w - Points[^1].w)));
				Points.Add(p);
			}
		}

		public double Middle(int i) => (_lengths[i] + _lengths[i + 1]) / 2;
		public double Total => _lengths[^1];
	}

	private sealed record Edge((double u, double w) From, Side? Flat = null, Wrap? Wrap = null, double S = 0, bool Reverse = false);

	private static Edge Along(Curve curve, int i, Wrap wrap, bool reverse) => new(curve.Points[reverse ? i + 1 : i], null, wrap, curve.Middle(i), reverse);

	private static List<Side> Extrude(Box box, List<Edge> edges)
	{
		Vec inside = box.At(edges.Average(e => e.From.u), edges.Average(e => e.From.w), 0);
		var sides = new List<Side>();
		for (int i = 0; i < edges.Count; i++)
		{
			Edge edge = edges[i];
			(double u, double w) next = edges[(i + 1) % edges.Count].From;
			Vec a = box.At(edge.From.u, edge.From.w, -box.Half[2]), b = box.At(next.u, next.w, -box.Half[2]), c = box.At(next.u, next.w, box.Half[2]);
			if (edge.Wrap != null)
				sides.Add(edge.Wrap.Apply(a, b, c, inside, (box.At(edge.From.u, edge.From.w, 0) + box.At(next.u, next.w, 0)) * 0.5, (edge.Reverse ? a - b : b - a).Unit, box.Axis[2], edge.S, 0));
			else
				sides.Add(Like(edge.Flat ?? box.Sides[0, 0] with { Texture = "NULL" }, a, b, c, inside));
		}
		Ends(sides, box, inside, 0, 1);
		return sides;
	}

	private static void Ends(List<Side> sides, Box box, Vec inside, int first, int last)
	{
		for (int end = first; end <= last; end++)
		{
			double z = end == 1 ? box.Half[2] : -box.Half[2];
			sides.Add(Like(box.Sides[2, end], box.At(1, 0, z), box.At(0, 0, z), box.At(0, 1, z), inside));
		}
	}

	private static List<Side> Cylinder(Box box, int segments, double taper, Func<string, (int, int)> size)
	{
		var curve = new Curve(0, 0, box.Half[0], box.Half[1], Math.Tau, segments);
		Wrap wrap = new Wrap(box.Sides[0, 1], box.At(box.Half[0], 0, 0), box.Axis[1], box.Axis[2]).Close(curve.Total, size);
		if (taper == 1)
			return Extrude(box, Enumerable.Range(0, segments).Select(i => Along(curve, i, wrap, false)).ToList());
		bool pointed = taper * Math.Min(box.Half[0], box.Half[1]) < Smallest;
		double scale = pointed ? 0 : taper, lo = -box.Half[2], hi = box.Half[2];
		var sides = new List<Side>();
		for (int i = 0; i < segments; i++)
		{
			(double u, double w) p = curve.Points[i], q = curve.Points[i + 1];
			Vec a = box.At(p.u, p.w, lo), b = box.At(q.u, q.w, lo), a2 = box.At(p.u * scale, p.w * scale, hi), b2 = box.At(q.u * scale, q.w * scale, hi);
			Vec bottom = (a + b) * 0.5, top = (a2 + b2) * 0.5, tangent = (b - a).Unit, slope = top - bottom;
			slope = (slope - tangent * Vec.Dot(slope, tangent)).Unit;
			sides.Add(wrap.Apply(a, b, a2, box.Center, (bottom + top) * 0.5, tangent, slope, curve.Middle(i), 0, 2 / (1 + scale)));
		}
		Ends(sides, box, box.Center, 0, pointed ? 0 : 1);
		return sides;
	}

	private static List<List<Side>> Pipe(Box box, int segments, double wall, bool half, Func<string, (int, int)> size)
	{
		double middle = half ? -box.Half[1] : 0, height = half ? box.Half[1] * 2 : box.Half[1], turn = half ? Math.PI : Math.Tau;
		int count = half ? segments / 2 : segments;
		Curve outer = new(0, middle, box.Half[0], height, turn, count), inner = new(0, middle, box.Half[0] - wall, height - wall, turn, count);
		var outside = new Wrap(box.Sides[0, 1], box.At(outer.Points[0].u, outer.Points[0].w, 0), box.Axis[1], box.Axis[2]);
		var inside = new Wrap(box.Sides[0, 0], box.At(inner.Points[0].u, inner.Points[0].w, 0), box.Axis[1], box.Axis[2]);
		if (!half)
		{
			outside.Close(outer.Total, size);
			inside.Close(inner.Total, size);
		}
		return Enumerable.Range(0, count).Select(i => Extrude(box,
		[
			Along(outer, i, outside, false),
			new(outer.Points[i + 1], half && i == count - 1 ? box.Sides[1, 0] : null),
			Along(inner, i, inside, true),
			new(inner.Points[i], half && i == 0 ? box.Sides[1, 0] : null),
		])).ToList();
	}

	private static List<List<Side>> Gate(Box box, int segments, double wall, Func<string, (int, int)> size)
	{
		double hu = box.Half[0], hw = box.Half[1], radius = hu - wall, height = hw * 2 - wall, rise = Math.Min(radius, height), spring = -hw + height - rise;
		int count = segments / 2;
		var curve = new Curve(0, spring, radius, rise, Math.PI, count);
		var inside = new Wrap(box.Sides[0, 0], box.At(curve.Points[0].u, curve.Points[0].w, 0), box.Axis[1], box.Axis[2]);
		var brushes = new List<List<Side>>();
		for (int s = 0; s < 2; s++)
		{
			double sign = s == 1 ? 1 : -1;
			brushes.Add(Extrude(box, [new((sign * hu, -hw), box.Sides[1, 0]), new((sign * radius, -hw), box.Sides[0, 1 - s]), new((sign * radius, hw), box.Sides[1, 1]), new((sign * hu, hw), box.Sides[0, s])]));
		}
		for (int i = 0; i < count; i++)
		{
			(double u, double w) p = curve.Points[i], q = curve.Points[i + 1];
			brushes.Add(Extrude(box, [Along(curve, i, inside, true), new(p), new((p.u, hw), box.Sides[1, 1]), new((q.u, hw))]));
		}
		return brushes;
	}

	private static List<Side> Ball(Box box, int segments, bool dome, Func<string, (int, int)> size)
	{
		int rings = dome ? segments / 4 : segments / 2;
		double floor = dome ? -box.Half[2] : 0, height = dome ? box.Half[2] * 2 : box.Half[2], first = dome ? 0 : -Math.PI / 2, wide = (box.Half[0] + box.Half[1]) / 2;
		var equator = new Curve(0, 0, box.Half[0], box.Half[1], Math.Tau, segments);
		Wrap wrap = new Wrap(box.Sides[0, 1], box.At(box.Half[0], 0, floor), box.Axis[1], box.Axis[2]).Close(equator.Total, size);
		double m = dome ? 0 : -new Curve(0, 0, wide, height, Math.PI / 2, rings / 2).Total;
		var sides = new List<Side>();
		for (int r = 0; r < rings; r++)
		{
			double a0 = first + (Math.PI / 2 - first) * r / rings, a1 = first + (Math.PI / 2 - first) * (r + 1) / rings;
			double c0 = !dome && r == 0 ? 0 : Math.Cos(a0), c1 = r == rings - 1 ? 0 : Math.Cos(a1), z0 = floor + height * Math.Sin(a0), z1 = floor + height * Math.Sin(a1);
			double step = Math.Sqrt((c1 - c0) * wide * (c1 - c0) * wide + (z1 - z0) * (z1 - z0));
			for (int i = 0; i < segments; i++)
			{
				(double u, double w) p = equator.Points[i], q = equator.Points[i + 1];
				Vec a = box.At(p.u * c0, p.w * c0, z0), b = box.At(q.u * c0, q.w * c0, z0), c = box.At(p.u * c1, p.w * c1, z1), d = box.At(q.u * c1, q.w * c1, z1);
				Vec tangent = (box.Axis[0] * (q.u - p.u) + box.Axis[1] * (q.w - p.w)).Unit, slope = (c + d - a - b) * 0.5;
				slope = (slope - tangent * Vec.Dot(slope, tangent)).Unit;
				(Vec x, Vec y, Vec z) = c0 > 0 ? (a, b, c) : (a, c, d);
				sides.Add(wrap.Apply(x, y, z, box.Center, (a + b + c + d) * 0.25, tangent, slope, equator.Middle(i), m + step / 2, 2 / (c0 + c1)));
			}
			m += step;
		}
		if (dome)
			Ends(sides, box, box.Center, 0, 0);
		return sides;
	}
}
