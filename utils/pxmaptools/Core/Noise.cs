// Copyright (C) 2026 PrimeXT contributors
// SPDX-License-Identifier: GPL-3.0-or-later

using System.Numerics;

namespace PxMapTools;

/// <summary>Repeatable gradient noise. The same seed gives the same result on every computer.</summary>
public static class Noise
{
	private static uint Hash(int x, int y, int z, int seed)
	{
		uint h = (uint)seed * 0x9E3779B1u ^ (uint)x * 0x85EBCA77u ^ (uint)y * 0xC2B2AE3Du ^ (uint)z * 0x27D4EB2Fu;
		h = (h ^ (h >> 15)) * 0x2C1B3C6Du;
		h = (h ^ (h >> 12)) * 0x297A2D39u;
		return h ^ (h >> 15);
	}

	/// <summary>Random value from 0 to 1 for a whole-numbered place.</summary>
	public static float Value(int x, int y, int seed) => Hash(x, y, 0, seed) / (float)uint.MaxValue;

	private static float Grad(uint h, float x, float y, float z)
	{
		uint g = h & 15;
		float u = g < 8 ? x : y;
		float v = g < 4 ? y : g is 12 or 14 ? x : z;
		return ((g & 1) == 0 ? u : -u) + ((g & 2) == 0 ? v : -v);
	}

	private static float Fade(float t) => t * t * t * (t * (t * 6 - 15) + 10);
	private static int Wrap(int v, int period) => period > 0 ? ((v % period) + period) % period : v;

	/// <summary>Noise from about -1 to 1. With a period, the pattern repeats without a seam in x and y.</summary>
	public static float Gradient(float x, float y, float z, int seed, int period = 0)
	{
		int ix = (int)MathF.Floor(x), iy = (int)MathF.Floor(y), iz = (int)MathF.Floor(z);
		float fx = x - ix, fy = y - iy, fz = z - iz;
		float u = Fade(fx), v = Fade(fy), w = Fade(fz);
		int x0 = Wrap(ix, period), x1 = Wrap(ix + 1, period), y0 = Wrap(iy, period), y1 = Wrap(iy + 1, period);
		float Plane(int z0, float dz) => float.Lerp(
			float.Lerp(Grad(Hash(x0, y0, z0, seed), fx, fy, dz), Grad(Hash(x1, y0, z0, seed), fx - 1, fy, dz), u),
			float.Lerp(Grad(Hash(x0, y1, z0, seed), fx, fy - 1, dz), Grad(Hash(x1, y1, z0, seed), fx - 1, fy - 1, dz), u), v);
		return float.Lerp(Plane(iz, fz), Plane(iz + 1, fz - 1), w);
	}

	public static float Fbm(float x, float y, float z, int octaves, int seed, int period = 0, float gain = 0.5f)
	{
		float sum = 0, amplitude = 1, total = 0;
		for (int i = 0; i < octaves; i++)
		{
			sum += Gradient(x, y, z, seed + i * 101, period) * amplitude;
			total += amplitude;
			amplitude *= gain;
			x *= 2; y *= 2; z *= 2; period *= 2;
		}
		return sum / total;
	}

	/// <summary>Noise with sharp crests, from 0 to 1.</summary>
	public static float Ridged(float x, float y, int octaves, int seed)
	{
		float sum = 0, amplitude = 1, total = 0, weight = 1;
		for (int i = 0; i < octaves; i++)
		{
			float n = 1 - MathF.Abs(Gradient(x, y, 0.5f, seed + i * 101)) * 1.6f;
			n = MathF.Max(n, 0) * MathF.Max(n, 0) * weight;
			weight = Math.Clamp(n * 1.6f, 0, 1);
			sum += n * amplitude;
			total += amplitude;
			amplitude *= 0.5f;
			x *= 2; y *= 2;
		}
		return sum / total;
	}

	public static float Smooth(float a, float b, float x)
	{
		float t = a == b ? (x < a ? 0 : 1) : Math.Clamp((x - a) / (b - a), 0, 1);
		return t * t * (3 - 2 * t);
	}
}
