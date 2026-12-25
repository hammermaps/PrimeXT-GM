// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Globalization;

namespace PxMapTools;

/// <summary>Double precision vector: the planes of a map need more than a float.</summary>
public readonly record struct Vec(double X, double Y, double Z)
{
	public static Vec operator +(Vec a, Vec b) => new(a.X + b.X, a.Y + b.Y, a.Z + b.Z);
	public static Vec operator -(Vec a, Vec b) => new(a.X - b.X, a.Y - b.Y, a.Z - b.Z);
	public static Vec operator *(Vec a, double s) => new(a.X * s, a.Y * s, a.Z * s);
	public double this[int i] => i == 0 ? X : i == 1 ? Y : Z;
	public double Length => Math.Sqrt(Dot(this, this));
	public Vec Unit => Length is var l && l > 0 ? this * (1 / l) : this;
	public static double Dot(Vec a, Vec b) => a.X * b.X + a.Y * b.Y + a.Z * b.Z;
	public static Vec Cross(Vec a, Vec b) => new(a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X);
	public static Vec Min(Vec a, Vec b) => new(Math.Min(a.X, b.X), Math.Min(a.Y, b.Y), Math.Min(a.Z, b.Z));
	public static Vec Max(Vec a, Vec b) => new(Math.Max(a.X, b.X), Math.Max(a.Y, b.Y), Math.Max(a.Z, b.Z));
}

/// <summary>One side of a brush. S and T turn a position into pixels of the texture.</summary>
public sealed record Side(Vec Normal, double Distance, string Texture, Vec S, double ShiftS, Vec T, double ShiftT)
{
	public Vec Point => Normal * Distance;

	/// <summary>Side through three points in the order of a map file.</summary>
	public static Side Through(Vec a, Vec b, Vec c, string texture, Vec s, double shiftS, Vec t, double shiftT)
	{
		Vec normal = Vec.Cross(a - b, c - b).Unit;
		return new(normal, Vec.Dot(normal, b), texture, s, shiftS, t, shiftT);
	}
}

/// <summary>Curve of Quake 3: control points with positions and texture coordinates (0 to 1).</summary>
public sealed record Patch(string Texture, int Width, int Height, Vec[] Points, (double u, double v)[] Coordinates);

public sealed class MapEntity
{
	public Dictionary<string, string> Keys { get; } = new(StringComparer.OrdinalIgnoreCase);
	public List<List<Side>> Brushes { get; } = [];
	public List<Patch> Patches { get; } = [];
	public string ClassName => Value("classname");
	public string Value(string key) => Keys.GetValueOrDefault(key, "");
	public double Number(string key, double other) =>
		double.TryParse(Value(key), NumberStyles.Float, CultureInfo.InvariantCulture, out double v) ? v : other;

	public Vec? Origin
	{
		get
		{
			string[] p = Value("origin").Split(' ', StringSplitOptions.RemoveEmptyEntries);
			return p.Length == 3 && p.All(v => double.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out _))
				? new Vec(MapFile.Parse(p[0]), MapFile.Parse(p[1]), MapFile.Parse(p[2])) : null;
		}
	}
}

/// <summary>Reads map files in the Valve 220 and the older Worldcraft format, with curves (patchDef2).</summary>
public static class MapFile
{
	internal static double Parse(string text) => double.Parse(text, NumberStyles.Float, CultureInfo.InvariantCulture);

	public static List<MapEntity> Read(string path)
	{
		var tokens = new Tokens(File.ReadAllText(path));
		var entities = new List<MapEntity>();
		while (tokens.Next() is { } token)
		{
			if (token != "{")
				throw tokens.Error("{", token);
			var entity = new MapEntity();
			while ((token = tokens.Need()) != "}")
			{
				if (token == "{")
					ReadBrush(tokens, entity);
				else
					entity.Keys[token] = tokens.Need();
			}
			entities.Add(entity);
		}
		if (entities.Count == 0)
			throw new InvalidDataException($"{path} is empty");
		return entities;
	}

	private static void ReadBrush(Tokens tokens, MapEntity entity)
	{
		var sides = new List<Side>();
		string token;
		while ((token = tokens.Need()) != "}")
		{
			if (token.Equals("patchDef2", StringComparison.OrdinalIgnoreCase))
			{
				entity.Patches.Add(ReadPatch(tokens));
				continue;
			}
			var p = new Vec[3];
			for (int i = 0; i < 3; i++)
			{
				if (i > 0)
					token = tokens.Need();
				if (token != "(")
					throw tokens.Error("(", token);
				p[i] = new Vec(tokens.Number(), tokens.Number(), tokens.Number());
				tokens.Expect(")");
			}
			string texture = tokens.Need();
			Vec s, t;
			double shiftS, shiftT, scaleS, scaleT;
			if (tokens.Peek() == "[")
			{
				tokens.Expect("[");
				s = new Vec(tokens.Number(), tokens.Number(), tokens.Number());
				shiftS = tokens.Number();
				tokens.Expect("]");
				tokens.Expect("[");
				t = new Vec(tokens.Number(), tokens.Number(), tokens.Number());
				shiftT = tokens.Number();
				tokens.Expect("]");
				tokens.Number(); // the turn is already part of the axes
				scaleS = tokens.Number();
				scaleT = tokens.Number();
			}
			else
			{
				shiftS = tokens.Number();
				shiftT = tokens.Number();
				double turn = tokens.Number() * Math.PI / 180;
				scaleS = tokens.Number();
				scaleT = tokens.Number();
				Vec normal = Vec.Cross(p[0] - p[1], p[2] - p[1]).Unit;
				(Vec a, Vec b) = BaseAxes(normal);
				s = a * Math.Cos(turn) - b * Math.Sin(turn);
				t = a * Math.Sin(turn) + b * Math.Cos(turn);
			}
			// some editors add flags behind the scale
			while (tokens.Peek() is { } more && more != "(" && more != "}")
				tokens.Need();
			if (Vec.Cross(p[0] - p[1], p[2] - p[1]).Length < 1e-6)
				continue;
			sides.Add(Side.Through(p[0], p[1], p[2], texture, s * (1 / (scaleS == 0 ? 1 : scaleS)), shiftS, t * (1 / (scaleT == 0 ? 1 : scaleT)), shiftT));
		}
		if (sides.Count >= 4)
			entity.Brushes.Add(sides);
	}

	private static (Vec s, Vec t) BaseAxes(Vec normal)
	{
		// the order decides for faces at exactly 45 degrees
		(Vec n, Vec s, Vec t)[] table =
		[
			(new(0, 0, 1), new(1, 0, 0), new(0, -1, 0)), (new(0, 0, -1), new(1, 0, 0), new(0, -1, 0)),
			(new(1, 0, 0), new(0, 1, 0), new(0, 0, -1)), (new(-1, 0, 0), new(0, 1, 0), new(0, 0, -1)),
			(new(0, 1, 0), new(1, 0, 0), new(0, 0, -1)), (new(0, -1, 0), new(1, 0, 0), new(0, 0, -1)),
		];
		double best = 0;
		(Vec, Vec) axes = (table[0].s, table[0].t);
		foreach ((Vec n, Vec s, Vec t) in table)
			if (Vec.Dot(normal, n) > best + 0.0001)
				(best, axes) = (Vec.Dot(normal, n), (s, t));
		return axes;
	}

	private static Patch ReadPatch(Tokens tokens)
	{
		tokens.Expect("{");
		string texture = tokens.Need();
		tokens.Expect("(");
		int width = (int)tokens.Number(), height = (int)tokens.Number();
		while (tokens.Need() != ")") { }
		if (width < 3 || height < 3 || width > 129 || height > 129 || width % 2 == 0 || height % 2 == 0)
			throw new InvalidDataException($"line {tokens.Line}: a curve with {width} x {height} points is not possible");
		var points = new Vec[width * height];
		var coordinates = new (double, double)[width * height];
		tokens.Expect("(");
		for (int x = 0; x < width; x++)
		{
			tokens.Expect("(");
			for (int y = 0; y < height; y++)
			{
				tokens.Expect("(");
				points[y * width + x] = new Vec(tokens.Number(), tokens.Number(), tokens.Number());
				coordinates[y * width + x] = (tokens.Number(), tokens.Number());
				tokens.Expect(")");
			}
			tokens.Expect(")");
		}
		tokens.Expect(")");
		tokens.Expect("}");
		return new Patch(texture, width, height, points, coordinates);
	}

	private sealed class Tokens(string text)
	{
		private int _at;
		private string? _peeked;
		public int Line { get; private set; } = 1;

		public string? Next()
		{
			if (_peeked != null)
			{
				string found = _peeked;
				_peeked = null;
				return found;
			}
			for (; _at < text.Length; _at++)
			{
				if (text[_at] == '\n')
					Line++;
				else if (text[_at] == '/' && _at + 1 < text.Length && text[_at + 1] == '/')
				{
					while (_at + 1 < text.Length && text[_at + 1] != '\n')
						_at++;
				}
				else if (!char.IsWhiteSpace(text[_at]))
					break;
			}
			if (_at >= text.Length)
				return null;
			int start = _at;
			if (text[_at] == '"')
			{
				int end = text.IndexOf('"', _at + 1);
				if (end < 0)
					throw new InvalidDataException($"line {Line}: the quotation mark is not closed");
				_at = end + 1;
				return text[(start + 1)..end];
			}
			while (_at < text.Length && !char.IsWhiteSpace(text[_at]))
				_at++;
			return text[start.._at];
		}

		public string? Peek() => _peeked ??= Next();
		public string Need() => Next() ?? throw new InvalidDataException("the map file ends too early");
		public Exception Error(string wanted, string found) => new InvalidDataException($"line {Line}: \"{wanted}\" expected, found \"{found}\"");

		public void Expect(string wanted)
		{
			string found = Need();
			if (found != wanted)
				throw Error(wanted, found);
		}

		public double Number()
		{
			string found = Need();
			return double.TryParse(found, NumberStyles.Float, CultureInfo.InvariantCulture, out double v) && double.IsFinite(v) ? v : throw Error("number", found);
		}
	}
}
