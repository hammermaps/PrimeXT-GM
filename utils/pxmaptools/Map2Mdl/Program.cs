// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Diagnostics;
using System.Globalization;
using System.Text;
using PxMapTools;

const string usage = """
	pxmap2mdl - makes a model that can be walked on from the brushes of a map

	pxmap2mdl <file.map> --game <mod folder> [options]

	  --name <name>          name of the model, otherwise that of the map
	  --only <name>          only brushes of this targetname or class (can be repeated)
	  --box "x y z x y z"    only brushes with their middle in this area
	  --origin "x y z"       place of the map that becomes the origin of the model
	                         (otherwise an ORIGIN brush, or the middle of the underside)
	  --grid <units>         longest edge of a triangle, for the light (128, 0 = off)
	  --smooth <degrees>     edges below this angle look round (50)
	  --curve <units>        accuracy of curves (1)
	  --wad <file>           further WAD file (can be repeated)
	  --compiler <file>      pxstudiomdl, otherwise searched for next to this program
	  --keep <folder>        keep the SMD, QC and textures

	Writes models/<name>.mdl and scripts/<name>.mat into the mod folder and
	<name>_prefab.map next to the map: the model with the lights and cubemaps, ready to be pasted.
	""";

string? source = null, game = null, name = null, compiler = null, keep = null;
var options = new MeshOptions();
var wads = new List<string>();
try
{
	for (int i = 0; i < args.Length; i++)
	{
		string Value() => ++i < args.Length ? args[i] : throw new InvalidDataException($"{args[i - 1]} needs a value");
		switch (args[i])
		{
		case "--game": game = Value(); break;
		case "--name": name = Value(); break;
		case "--only": options.Only.Add(Value()); break;
		case "--box":
			double[] box = Numbers(Value(), 6);
			Vec a = new(box[0], box[1], box[2]), b = new(box[3], box[4], box[5]);
			options.Box = (Vec.Min(a, b), Vec.Max(a, b));
			break;
		case "--origin":
			double[] at = Numbers(Value(), 3);
			options.Origin = new Vec(at[0], at[1], at[2]);
			break;
		case "--grid":
			options.Grid = Numbers(Value(), 1)[0];
			if (options.Grid is not 0 and < 8)
				throw new InvalidDataException("--grid must be 0 or at least 8");
			break;
		case "--smooth": options.SmoothAngle = Math.Clamp(Numbers(Value(), 1)[0], 0, 180); break;
		case "--curve": options.CurveError = Math.Max(Numbers(Value(), 1)[0], 0.05); break;
		case "--wad": wads.Add(Value()); break;
		case "--compiler": compiler = Value(); break;
		case "--keep": keep = Value(); break;
		default:
			if (args[i].StartsWith("--") || source != null)
				throw new InvalidDataException($"unknown option \"{args[i]}\"");
			source = args[i];
			break;
		}
	}
	if (source == null || game == null)
	{
		Console.WriteLine(usage);
		return args.Length == 0 ? 0 : 2;
	}
	name ??= Path.GetFileNameWithoutExtension(source);
	if (name.Length is 0 or > 40 || name.Any(c => !char.IsAsciiLetterOrDigit(c) && c is not ('_' or '-')))
		throw new InvalidDataException($"\"{name}\" is no good name for a model, use letters, digits and _ (--name)");
	if (!Directory.Exists(game))
		throw new InvalidDataException($"the mod folder {game} does not exist");
	compiler ??= FindCompiler() ?? throw new InvalidDataException("pxstudiomdl was not found, give its place with --compiler");

	List<MapEntity> map = MapFile.Read(source);
	var textures = new WadReader();
	foreach (string wad in wads)
		textures.Open(wad);
	string home = Path.GetDirectoryName(Path.GetFullPath(source))!;
	foreach (string entry in map[0].Value("wad").Split(';', StringSplitOptions.RemoveEmptyEntries))
	{
		string file = Path.GetFileName(entry.Replace('\\', '/'));
		string? found = new[] { entry, Path.Combine(home, file), Path.Combine(game, file), Path.Combine(game, "..", "valve", file) }.FirstOrDefault(File.Exists);
		if (found != null)
			textures.Open(found);
		else
			Console.WriteLine($"warning: {file} was not found");
	}
	var missing = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
	(int, int) Size(string texture)
	{
		if (textures.Size(texture) is { width: > 0, height: > 0 } size)
			return size;
		if (!ModelMesh.IsHidden(texture))
			missing.Add(texture);
		return (128, 128);
	}

	var mesh = new ModelMesh(map, options, Size);
	foreach (IGrouping<string, string> warning in mesh.Warnings.GroupBy(w => w))
		Console.WriteLine($"warning: {warning.Key}{(warning.Count() > 1 ? $" ({warning.Count()} times)" : "")}");
	foreach (string texture in missing)
		Console.WriteLine($"warning: the texture {texture} is in none of the WAD files");

	string work = Directory.CreateTempSubdirectory("pxmap2mdl").FullName;
	try
	{
		Write(work, mesh, textures);
		Compile(work, compiler);
		Install(work, mesh, map);
	}
	finally
	{
		if (keep != null)
		{
			Directory.CreateDirectory(keep);
			foreach (string file in Directory.GetFiles(work))
				File.Copy(file, Path.Combine(keep, Path.GetFileName(file)), true);
		}
		Directory.Delete(work, true);
	}
	Vec size = mesh.Max - mesh.Min;
	Console.WriteLine(Text($"models/{name}.mdl: {mesh.BrushCount} brushes, {mesh.VertexCount} vertices, {mesh.TriangleCount} triangles ({mesh.CollisionCount} for collision), {mesh.Triangles.Count} textures, {size.X:0} x {size.Y:0} x {size.Z:0} units"));
	return 0;
}
catch (Exception e) when (e is IOException or InvalidDataException or UnauthorizedAccessException or System.ComponentModel.Win32Exception)
{
	Console.Error.WriteLine($"error: {e.Message}");
	return 1;
}

static string Text(FormattableString text) => text.ToString(CultureInfo.InvariantCulture);

static double[] Numbers(string text, int count)
{
	string[] parts = text.Split(' ', StringSplitOptions.RemoveEmptyEntries);
	double[] values = parts.Select(p => double.TryParse(p, NumberStyles.Float, CultureInfo.InvariantCulture, out double v) && double.IsFinite(v) ? v : throw new InvalidDataException($"\"{p}\" is no number")).ToArray();
	return values.Length == count ? values : throw new InvalidDataException($"{count} numbers are needed, not \"{text}\"");
}

static string? FindCompiler()
{
	string file = OperatingSystem.IsWindows() ? "pxstudiomdl.exe" : "pxstudiomdl", here = AppContext.BaseDirectory;
	return new[] { "", "..", "../RelWithDebInfo/primext/devkit", "../Debug/primext/devkit" }.Select(folder => Path.GetFullPath(Path.Combine(here, folder, file))).FirstOrDefault(File.Exists);
}

// file names on Windows can't hold every sign that is allowed in a WAD
static string FileName(string texture) => string.Concat(texture.ToLowerInvariant().Select(c => "*?<>|:\"/\\".Contains(c) ? '_' : c));

void Write(string folder, ModelMesh mesh, WadReader textures)
{
	var modes = new StringBuilder();
	foreach (string texture in mesh.Triangles.Keys.Union(mesh.Collision.Keys, StringComparer.OrdinalIgnoreCase).Order(StringComparer.OrdinalIgnoreCase))
	{
		string file = FileName(texture) + ".png";
		Texture? image = textures.Read(texture);
		if (image != null)
			Png.Write(Path.Combine(folder, file), image.Width, image.Height, image.Channels, 8, image.Pixels);
		else
			Png.Write(Path.Combine(folder, file), 16, 16, 3, 8, Enumerable.Range(0, 256).SelectMany(i => (i / 16 / 8 + i % 16 / 8) % 2 == 0 ? new byte[] { 255, 0, 255 } : [0, 0, 0]).ToArray());
		if (texture[0] == '{')
			modes.Append($"$texrendermode \"{file}\" masked_solid\n");
	}
	Mesh("mesh", mesh.Triangles);
	if (mesh.CollisionCount > 0)
		Mesh("collision", mesh.Collision);
	void Mesh(string part, Dictionary<string, List<Vertex[]>> triangles)
	{
		var smd = new StringBuilder("version 1\nnodes\n0 \"root\" -1\nend\nskeleton\ntime 0\n0 0 0 0 0 0 0\nend\ntriangles\n");
		foreach ((string texture, List<Vertex[]> list) in triangles.OrderBy(t => t.Key, StringComparer.OrdinalIgnoreCase))
			foreach (Vertex[] triangle in list)
			{
				smd.Append(FileName(texture)).Append(".png\n");
				foreach (Vertex v in triangle)
					smd.Append(Text($"0 {v.Position.X:0.####} {v.Position.Y:0.####} {v.Position.Z:0.####} {v.Normal.X:0.#####} {v.Normal.Y:0.#####} {v.Normal.Z:0.#####} {v.U:0.######} {v.V:0.######}\n"));
			}
		File.WriteAllText(Path.Combine(folder, part + ".smd"), smd.Append("end\n").ToString());
	}
	// the first model of the part is empty, so the shape stays invisible
	string shape = mesh.CollisionCount > 0 ? "$bodygroup \"collision\"\n{\nblank\nstudio \"collision\"\n}\n" : "";
	// the compiler turns models by 90 degrees, unless told otherwise
	File.WriteAllText(Path.Combine(folder, name + ".qc"), $"$modelname \"{name}.mdl\"\n$cd \".\"\n$cdtexture \".\"\n$scale 1.0\n$origin 0 0 0 -90\n$freecoords\n{modes}$body \"body\" \"mesh\"\n{shape}$sequence \"idle\" \"mesh\" fps 1\n");
}

void Compile(string folder, string program)
{
	var start = new ProcessStartInfo(Path.GetFullPath(program), [name + ".qc"]) { WorkingDirectory = folder, RedirectStandardOutput = true, RedirectStandardError = true, RedirectStandardInput = true };
	using Process process = Process.Start(start)!;
	process.StandardInput.Close();
	Task<string> errors = process.StandardError.ReadToEndAsync();
	string output = process.StandardOutput.ReadToEnd() + errors.Result;
	process.WaitForExit();
	if (process.ExitCode != 0 || !File.Exists(Path.Combine(folder, name + ".mdl")))
		throw new InvalidDataException($"pxstudiomdl failed:\n{output.Trim()}");
}

void Install(string folder, ModelMesh mesh, List<MapEntity> map)
{
	Directory.CreateDirectory(Path.Combine(game!, "models"));
	File.Copy(Path.Combine(folder, name + ".mdl"), Path.Combine(game!, "models", name + ".mdl"), true);

	// the detailed textures of the map are used again
	string[] kinds = [".dds", ".ktx2", ".tga", ".png", ".bmp"];
	string? Find(string texture) => Directory.Exists(Path.Combine(game!, "textures"))
		? Directory.EnumerateFiles(Path.Combine(game!, "textures")).FirstOrDefault(f => kinds.Contains(Path.GetExtension(f).ToLowerInvariant()) && Path.GetFileNameWithoutExtension(f).Equals(texture, StringComparison.OrdinalIgnoreCase)) : null;
	var materials = new StringBuilder($"// made by pxmap2mdl for models/{name}.mdl\n");
	int count = 0;
	foreach (string texture in mesh.Triangles.Keys.Order(StringComparer.OrdinalIgnoreCase))
	{
		var lines = new List<string>();
		foreach ((string key, string ending) in new[] { ("diffuseMap", ""), ("normalMap", "_norm"), ("glossMap", "_gloss"), ("glossMap", "_pbr") })
			if (Find(texture + ending) is { } file && !lines.Any(l => l.Contains(key)))
				lines.Add($"\t\"{key}\"\t\"textures/{Path.GetFileNameWithoutExtension(file)}\"\n");
		// models find these two only in a folder of their own
		foreach (string ending in new[] { "_luma", "_hmap" })
			if (Find(texture + ending) is { } file)
			{
				string target = Path.Combine(game!, "textures", name!);
				Directory.CreateDirectory(target);
				File.Copy(file, Path.Combine(target, FileName(texture) + ending + Path.GetExtension(file).ToLowerInvariant()), true);
			}
		if (lines.Count == 0)
			continue;
		materials.Append($"\"{name}/{FileName(texture)}\"\n{{\n{string.Concat(lines)}}}\n\n");
		count++;
	}
	string script = Path.Combine(game!, "scripts", name + ".mat");
	if (count > 0)
	{
		if (File.Exists(script) && !File.ReadLines(script).FirstOrDefault("").StartsWith("// made by pxmap2mdl"))
			throw new InvalidDataException($"{script} was not made by this program and is not replaced, choose another --name");
		Directory.CreateDirectory(Path.Combine(game!, "scripts"));
		File.WriteAllText(script, materials.ToString());
	}

	// a small map with everything that belongs to the model, in relation to its origin
	var prefab = new MapWriter();
	prefab.Open("worldspawn", ("mapversion", "220"), ("wad", map[0].Value("wad")));
	prefab.Close();
	prefab.Open("env_static", ("origin", "0 0 0"), ("model", $"models/{name}.mdl"), ("angles", "0 0 0"), ("scale", "1.0"), ("spawnflags", mesh.CollisionCount > 0 ? "1" : "0"));
	prefab.Close();
	Vec margin = new(64, 64, 64), low = mesh.Min - margin, high = mesh.Max + margin;
	foreach (MapEntity entity in map)
	{
		if (entity.Origin is not { } origin || entity.Brushes.Count + entity.Patches.Count > 0 || entity.ClassName.StartsWith("info_player", StringComparison.OrdinalIgnoreCase) || entity.ClassName is "light_environment" or "info_node" or "info_node_air")
			continue;
		if (Enumerable.Range(0, 3).Any(i => origin[i] < low[i] || origin[i] > high[i]))
			continue;
		Vec moved = origin - mesh.Origin;
		prefab.Open(entity.ClassName, [("origin", Text($"{moved.X:0.##} {moved.Y:0.##} {moved.Z:0.##}")), .. entity.Keys.Where(k => k.Key is not ("classname" or "origin")).Select(k => (k.Key, k.Value))]);
		prefab.Close();
	}
	string place = Path.Combine(Path.GetDirectoryName(Path.GetFullPath(source!))!, name + "_prefab.map");
	File.WriteAllText(place, prefab.ToString());
	Console.WriteLine($"{place}: the model with its lights and cubemaps, paste it into a map");
}
