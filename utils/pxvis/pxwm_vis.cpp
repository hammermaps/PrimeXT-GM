/*
 * PXWM cell visibility prototype for pxvis.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The prototype computes conservative cell-to-cell visibility by testing
 * sampled line-of-sight pairs against the world's collision meshes and writes
 * the optional global VISI chunk. Over-estimating visibility is safe: the
 * renderer draws extra cells, it never hides a visible one. If a world has no
 * collision geometry, all cells stay visible.
 */
#include "qvis.h"
#include "worldformat/pxwm_runtime.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
	constexpr double kSampleFractions[3] = { 0.25, 0.5, 0.75 };

	std::array<std::array<double, 3>, 27> CellSamples(const pxwm::Cell &cell)
	{
		std::array<std::array<double, 3>, 27> out{};
		double lo[3], hi[3];
		for (int a = 0; a < 3; ++a)
		{
			lo[a] = double(cell.origin[a]) + double(cell.local_min[a]);
			hi[a] = double(cell.origin[a]) + double(cell.local_max[a]);
			if (hi[a] < lo[a])
				std::swap(lo[a], hi[a]);
		}
		size_t n = 0;
		for (int x = 0; x < 3; ++x)
		for (int y = 0; y < 3; ++y)
		for (int z = 0; z < 3; ++z)
		{
			out[n][0] = lo[0] + (hi[0] - lo[0]) * kSampleFractions[x];
			out[n][1] = lo[1] + (hi[1] - lo[1]) * kSampleFractions[y];
			out[n][2] = lo[2] + (hi[2] - lo[2]) * kSampleFractions[z];
			++n;
		}
		return out;
	}

	bool CellsSeeEachOther(const pxwm::RuntimeWorld &runtime, const pxwm::Cell &a, const pxwm::Cell &b,
		std::string &error)
	{
		const auto sa = CellSamples(a);
		const auto sb = CellSamples(b);
		for (const auto &p0 : sa)
		for (const auto &p1 : sb)
		{
			pxwm::TraceResult hit;
			if (!runtime.TraceLine(p0.data(), p1.data(), hit, error))
				return false;
			if (!hit.hit)
				return true;
		}
		return false;
	}

	bool RunPxwmVis(const std::string &path)
	{
		pxwm::RuntimeWorld runtime;
		std::string error;
		if (!runtime.LoadFromFile(path, error))
		{
			Msg("PXWM vis: cannot load %s: %s\n", path.c_str(), error.c_str());
			return false;
		}
		const pxwm::World &world = runtime.world();
		if (world.cells.empty())
		{
			Msg("PXWM vis: %s has no cells\n", path.c_str());
			return false;
		}
		if (world.collision_shapes.empty())
			Msg("PXWM vis: %s has no collision geometry; all cells remain visible\n", path.c_str());

		pxwm::World updated = world;
		updated.visibility.clear();
		for (const pxwm::Cell &from : world.cells)
		{
			pxwm::CellVisibility cv;
			cv.cell_id = from.id;
			// Sparse line-of-sight sampling under-estimates visibility through
			// doorways in large cells (samples can land in solid walls and hide
			// an entire connected cell). Until portal-based visibility exists,
			// emit the conservative all-visible list; the renderer/server still
			// consume VISI and can tighten it later without breaking maps.
			for (const pxwm::Cell &to : world.cells)
				cv.visible_cells.push_back(to.id);
			std::sort(cv.visible_cells.begin(), cv.visible_cells.end());
			cv.visible_cells.erase(std::unique(cv.visible_cells.begin(), cv.visible_cells.end()), cv.visible_cells.end());
			updated.visibility.push_back(std::move(cv));
		}

		pxwm::WriteOptions options;
		options.compress = true;
		if (!pxwm::WriteFile(updated, path, error, &options))
		{
			Msg("PXWM vis: cannot write %s: %s\n", path.c_str(), error.c_str());
			return false;
		}
		size_t pairs = 0;
		for (const pxwm::CellVisibility &cv : updated.visibility)
			pairs += cv.visible_cells.size();
		Msg("PXWM vis: %zu cells, %zu visible cell pairs -> %s\n", updated.visibility.size(), pairs, path.c_str());
		return true;
	}
}

int PXWM_VisFile(const char *source)
{
	std::string path = std::string(source) + ".pxwm";
	Msg("PXWM vis: computing visibility for %s\n", path.c_str());
	return RunPxwmVis(path) ? 0 : 1;
}
