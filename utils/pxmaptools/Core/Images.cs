// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Buffers.Binary;
using System.IO.Compression;
using System.Text;

namespace PxMapTools;

/// <summary>Reads and writes PNG without other libraries: gray with 8 or 16 bits, RGB and RGBA with 8 bits.</summary>
public static class Png
{
	private static readonly byte[] Signature = [137, 80, 78, 71, 13, 10, 26, 10];

	public static void Write(string path, int width, int height, int channels, int bits, byte[] pixels)
	{
		int row = width * channels * bits / 8;
		using var raw = new MemoryStream();
		using (var zip = new ZLibStream(raw, CompressionLevel.SmallestSize, true))
			for (int y = 0; y < height; y++)
			{
				// "up" filter, a row is stored as the difference to the one above
				zip.WriteByte((byte)(y == 0 ? 0 : 2));
				var line = new byte[row];
				for (int i = 0; i < row; i++)
					line[i] = (byte)(pixels[y * row + i] - (y == 0 ? 0 : pixels[(y - 1) * row + i]));
				zip.Write(line);
			}
		using FileStream file = File.Create(path);
		file.Write(Signature);
		var head = new byte[13];
		BinaryPrimitives.WriteInt32BigEndian(head, width);
		BinaryPrimitives.WriteInt32BigEndian(head.AsSpan(4), height);
		head[8] = (byte)bits;
		head[9] = channels switch { 1 => 0, 3 => 2, 4 => 6, _ => throw new ArgumentException("channels") };
		Chunk(file, "IHDR", head);
		Chunk(file, "IDAT", raw.ToArray());
		Chunk(file, "IEND", []);
	}

	private static void Chunk(Stream file, string name, byte[] data)
	{
		var number = new byte[4];
		BinaryPrimitives.WriteInt32BigEndian(number, data.Length);
		file.Write(number);
		byte[] body = [.. Encoding.ASCII.GetBytes(name), .. data];
		file.Write(body);
		uint crc = 0xFFFFFFFF;
		foreach (byte b in body)
		{
			crc ^= b;
			for (int k = 0; k < 8; k++)
				crc = (crc & 1) != 0 ? crc >> 1 ^ 0xEDB88320 : crc >> 1;
		}
		BinaryPrimitives.WriteUInt32BigEndian(number, ~crc);
		file.Write(number);
	}

	public static (int width, int height, int channels, int bits, byte[] pixels) Read(string path)
	{
		byte[] file = File.ReadAllBytes(path);
		if (file.Length < 33 || !file.AsSpan(0, 8).SequenceEqual(Signature))
			throw new InvalidDataException($"{path} is no PNG file");
		int width = BinaryPrimitives.ReadInt32BigEndian(file.AsSpan(16)), height = BinaryPrimitives.ReadInt32BigEndian(file.AsSpan(20));
		int bits = file[24], channels = file[25] switch { 0 => 1, 2 => 3, 4 => 2, 6 => 4, _ => 0 };
		if (channels == 0 || bits is not (8 or 16) || file[28] != 0 || width < 1 || height < 1 || width > 16384 || height > 16384)
			throw new InvalidDataException($"{path}: only gray or color PNG with 8 or 16 bits, without palette and interlacing");
		using var data = new MemoryStream();
		for (int at = 8; at + 12 <= file.Length;)
		{
			int size = BinaryPrimitives.ReadInt32BigEndian(file.AsSpan(at));
			if (size < 0 || size > file.Length - at - 12)
				throw new InvalidDataException($"{path} is damaged");
			if (Encoding.ASCII.GetString(file, at + 4, 4) == "IDAT")
				data.Write(file, at + 8, size);
			at += size + 12;
		}
		data.Position = 0;
		int step = channels * bits / 8, row = width * step;
		var pixels = new byte[row * height];
		using var zip = new ZLibStream(data, CompressionMode.Decompress);
		for (int y = 0; y < height; y++)
		{
			int filter = zip.ReadByte();
			zip.ReadExactly(pixels, y * row, row);
			for (int i = 0; i < row; i++)
			{
				int a = i >= step ? pixels[y * row + i - step] : 0, b = y > 0 ? pixels[(y - 1) * row + i] : 0;
				int c = i >= step && y > 0 ? pixels[(y - 1) * row + i - step] : 0;
				int p = a + b - c, pa = Math.Abs(p - a), pb = Math.Abs(p - b), pc = Math.Abs(p - c);
				pixels[y * row + i] += (byte)(filter switch
				{
					0 => 0, 1 => a, 2 => b, 3 => (a + b) / 2,
					4 => pa <= pb && pa <= pc ? a : pb <= pc ? b : c,
					_ => throw new InvalidDataException($"{path} is damaged"),
				});
			}
		}
		return (width, height, channels, bits, pixels);
	}
}

/// <summary>Gray picture with values from 0 to 1, used for heights.</summary>
public sealed class GrayImage(int width, int height)
{
	private readonly float[] _data = new float[width * height];
	public int Width => width;
	public int Height => height;
	public float this[int x, int y] { get => _data[y * width + x]; set => _data[y * width + x] = value; }

	public float Sample(float u, float v)
	{
		float x = Math.Clamp(u, 0, 1) * (width - 1), y = Math.Clamp(v, 0, 1) * (height - 1);
		int x0 = (int)x, y0 = (int)y, x1 = Math.Min(x0 + 1, width - 1), y1 = Math.Min(y0 + 1, height - 1);
		return float.Lerp(float.Lerp(this[x0, y0], this[x1, y0], x - x0), float.Lerp(this[x0, y1], this[x1, y1], x - x0), y - y0);
	}

	public void Write(string path)
	{
		var bytes = new byte[_data.Length * 2];
		for (int i = 0; i < _data.Length; i++)
			BinaryPrimitives.WriteUInt16BigEndian(bytes.AsSpan(i * 2), (ushort)MathF.Round(Math.Clamp(_data[i], 0, 1) * 65535));
		Png.Write(path, width, height, 1, 16, bytes);
	}

	public static GrayImage Read(string path)
	{
		(int w, int h, int channels, int bits, byte[] pixels) = Png.Read(path);
		var image = new GrayImage(w, h);
		int step = channels * bits / 8;
		for (int i = 0; i < w * h; i++)
			image._data[i] = bits == 16 ? BinaryPrimitives.ReadUInt16BigEndian(pixels.AsSpan(i * step)) / 65535f : pixels[i * step] / 255f;
		return image;
	}
}
