// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Text;

namespace PxMapTools;

/// <summary>Writes textures into a WAD3 file: four sizes and a palette of 256 colors each.</summary>
public sealed class WadWriter
{
	private const byte MipTexture = 0x43;
	private readonly List<(string name, byte[] data)> _entries = [];

	/// <param name="pixels">RGB, or RGBA for names that begin with "{".</param>
	public void Add(string name, int width, int height, int channels, byte[] pixels)
	{
		if (name.Length is 0 or > 15 || width % 16 != 0 || height % 16 != 0)
			throw new InvalidDataException($"{name}: the size must be a multiple of 16 and the name have 1 to 15 characters");
		bool holes = channels == 4;
		var colors = new List<int>(width * height);
		for (int i = 0; i < width * height; i++)
			if (!holes || pixels[i * 4 + 3] > 127)
				colors.Add(pixels[i * channels] << 16 | pixels[i * channels + 1] << 8 | pixels[i * channels + 2]);
		List<int> palette = Reduce(colors, holes ? 255 : 256);
		while (palette.Count < (holes ? 255 : 256))
			palette.Add(0);
		if (holes)
			palette.Add(0x0000FF); // the last color is the hole
		var nearest = new Dictionary<int, byte>();
		byte Find(int color)
		{
			if (nearest.TryGetValue(color, out byte found))
				return found;
			int best = int.MaxValue;
			for (int i = 0; i < (holes ? 255 : 256); i++)
			{
				int r = (color >> 16) - (palette[i] >> 16), g = (color >> 8 & 255) - (palette[i] >> 8 & 255), b = (color & 255) - (palette[i] & 255);
				int d = r * r * 3 + g * g * 4 + b * b * 2;
				if (d < best)
					(best, found) = (d, (byte)i);
			}
			return nearest[color] = found;
		}

		using var stream = new MemoryStream();
		using var file = new BinaryWriter(stream);
		file.Write(Name(name));
		file.Write(width);
		file.Write(height);
		int offset = 40;
		for (int level = 0; level < 4; level++)
		{
			file.Write(offset);
			offset += (width >> level) * (height >> level);
		}
		for (int level = 0; level < 4; level++)
		{
			int step = 1 << level;
			for (int y = 0; y < height; y += step)
				for (int x = 0; x < width; x += step)
				{
					int r = 0, g = 0, b = 0, count = 0;
					for (int k = 0; k < step * step; k++)
					{
						int at = ((y + k / step) * width + x + k % step) * channels;
						if (holes && pixels[at + 3] <= 127)
							continue;
						(r, g, b, count) = (r + pixels[at], g + pixels[at + 1], b + pixels[at + 2], count + 1);
					}
					file.Write(count * 2 < step * step ? (byte)255 : Find((r / count) << 16 | (g / count) << 8 | b / count));
				}
		}
		file.Write((short)256);
		foreach (int color in palette)
			file.Write([(byte)(color >> 16), (byte)(color >> 8), (byte)color]);
		file.Write((short)0);
		_entries.Add((name, stream.ToArray()));
	}

	// median cut: split the box with the longest side until there are enough colors
	private static List<int> Reduce(List<int> colors, int count)
	{
		if (colors.Count == 0)
			return [];
		static int Part(int color, int channel) => color >> (16 - channel * 8) & 255;
		static (int size, int channel) Longest(List<int> box) =>
			Enumerable.Range(0, 3).Select(c => (box.Max(v => Part(v, c)) - box.Min(v => Part(v, c)), c)).Max();
		var boxes = new PriorityQueue<(List<int> box, int channel), int>();
		void Put(List<int> box)
		{
			(int size, int channel) = Longest(box);
			boxes.Enqueue((box, channel), -size * (int)Math.Sqrt(box.Count));
		}
		Put(colors);
		while (boxes.Count < count)
		{
			(List<int> box, int channel) = boxes.Peek();
			if (Longest(box).size == 0)
				break;
			boxes.Dequeue();
			box.Sort((a, b) => Part(a, channel).CompareTo(Part(b, channel)));
			int middle = box.Count / 2;
			Put(box[..middle]);
			Put(box[middle..]);
		}
		return boxes.UnorderedItems.Select(item => item.Element.box).Select(box =>
			(int)box.Average(v => Part(v, 0)) << 16 | (int)box.Average(v => Part(v, 1)) << 8 | (int)box.Average(v => Part(v, 2))).ToList();
	}

	private static byte[] Name(string name)
	{
		var bytes = new byte[16];
		Encoding.ASCII.GetBytes(name, bytes);
		return bytes;
	}

	public void Save(string path)
	{
		using var file = new BinaryWriter(File.Create(path));
		file.Write("WAD3"u8);
		file.Write(_entries.Count);
		file.Write(12 + _entries.Sum(e => e.data.Length));
		foreach ((_, byte[] data) in _entries)
			file.Write(data);
		int offset = 12;
		foreach ((string name, byte[] data) in _entries)
		{
			file.Write(offset);
			file.Write(data.Length);
			file.Write(data.Length);
			file.Write([MipTexture, 0, 0, 0]);
			file.Write(Name(name));
			offset += data.Length;
		}
	}
}
