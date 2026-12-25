// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Text;

namespace PxMapTools;

public sealed record Texture(string Name, int Width, int Height, int Channels, byte[] Pixels);

/// <summary>Finds textures in WAD3 files.</summary>
public sealed class WadReader
{
	private readonly Dictionary<string, (byte[] file, int offset, int size)> _entries = new(StringComparer.OrdinalIgnoreCase);

	/// <summary>Textures of files that were opened first win.</summary>
	public void Open(string path)
	{
		byte[] file = File.ReadAllBytes(path);
		if (file.Length < 12 || Encoding.ASCII.GetString(file, 0, 4) is not ("WAD3" or "WAD2"))
			throw new InvalidDataException($"{path} is no WAD file");
		int count = BitConverter.ToInt32(file, 4), table = BitConverter.ToInt32(file, 8);
		if (count < 0 || table < 12 || table + (long)count * 32 > file.Length)
			throw new InvalidDataException($"{path} is damaged");
		for (int i = 0; i < count; i++)
		{
			int at = table + i * 32, offset = BitConverter.ToInt32(file, at), size = BitConverter.ToInt32(file, at + 4);
			if (file[at + 12] != 0x43 || file[at + 13] != 0 || offset < 12 || size < 40 || (long)offset + size > file.Length)
				continue;
			string name = Encoding.ASCII.GetString(file, at + 16, 16);
			name = name.IndexOf('\0') is >= 0 and var end ? name[..end] : name;
			_entries.TryAdd(name, (file, offset, size));
		}
	}

	public (int width, int height)? Size(string name) =>
		_entries.TryGetValue(name, out var e) ? (BitConverter.ToInt32(e.file, e.offset + 16), BitConverter.ToInt32(e.file, e.offset + 20)) : null;

	public Texture? Read(string name)
	{
		if (!_entries.TryGetValue(name, out var e))
			return null;
		(int width, int height) = Size(name)!.Value;
		int data = BitConverter.ToInt32(e.file, e.offset + 24);
		if (width < 1 || height < 1 || width > 4096 || height > 4096 || data < 40)
			return null;
		long palette = data + (long)width * height * 85 / 64 + 2;
		if (palette + 768 > e.size)
			return null;
		bool holes = name[0] == '{';
		int channels = holes ? 4 : 3;
		var pixels = new byte[width * height * channels];
		for (int i = 0; i < width * height; i++)
		{
			int color = e.file[e.offset + data + i];
			if (holes && color == 255)
				continue;
			Array.Copy(e.file, e.offset + palette + color * 3, pixels, i * channels, 3);
			if (holes)
				pixels[i * 4 + 3] = 255;
		}
		return new Texture(name, width, height, channels, pixels);
	}
}
