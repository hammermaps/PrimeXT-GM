/*
 * PXWM lighting metadata prototype for pxrad.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * First PXWM slice: re-derive WLGT chunks from light entities, validate and
 * rewrite the world while preserving geometry, collision, patches and VISI.
 * Lightmap (LMAP) and light-probe (LPRB) baking are intentionally not part of
 * this metadata pass yet.
 */
#include "qrad.h"
#include "worldformat/pxwm.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
	bool ContainsLightClass(const std::string &classname)
	{
		std::string upper = classname;
		for (char &c : upper)
			c = char(std::toupper((unsigned char)c));
		return upper.find("LIGHT") != std::string::npos;
	}

	void CollectEntityLights(const pxwm::World &world, std::vector<pxwm::Light> &lights)
	{
		lights.clear();
		uint64_t next_id = 1;
		for (const pxwm::Entity &ent : world.entities)
		{
			if (!ContainsLightClass(ent.classname))
				continue;
			double color[3] = { 1.0, 1.0, 1.0 };
			double intensity = 1.0;
			double radius = 512.0;
			for (const auto &kv : ent.keyvalues)
			{
				std::string key = kv.first;
				for (char &c : key)
					c = char(std::toupper((unsigned char)c));
				if (key == "_LIGHT" || key == "LIGHT" || key == "COLOR")
				{
					double r = 255.0, g = 255.0, b = 255.0;
					if (std::sscanf(kv.second.c_str(), "%lf %lf %lf", &r, &g, &b) == 3)
					{
						color[0] = r / 255.0;
						color[1] = g / 255.0;
						color[2] = b / 255.0;
					}
				}
				else if (key == "_INTENSITY" || key == "INTENSITY")
				{
					const double v = std::atof(kv.second.c_str());
					if (std::isfinite(v) && v >= 0.0) intensity = v;
				}
				else if (key == "_RADIUS" || key == "RADIUS" || key == "DISTANCE")
				{
					const double v = std::atof(kv.second.c_str());
					if (std::isfinite(v) && v > 0.0) radius = v;
				}
			}
			pxwm::Light light;
			light.id = next_id++;
			light.type = 0;
			light.flags = 0;
			for (int a = 0; a < 3; ++a)
			{
				light.origin[a] = ent.origin[a];
				light.color[a] = float(color[a]);
			}
			light.intensity = float(intensity);
			light.radius = float(radius);
			light.cell_id = ent.cell_id;
			lights.push_back(light);
		}
	}
}

int PXWM_RadFile(const char *source)
{
	const std::string path = std::string(source) + ".pxwm";
	pxwm::World world;
	std::string error;
	if (!pxwm::ParseFile(path, world, error))
	{
		Msg("PXWM rad: cannot load %s: %s\n", path.c_str(), error.c_str());
		return 1;
	}
	std::vector<pxwm::Light> lights;
	CollectEntityLights(world, lights);
	if (!lights.empty())
		world.lights = std::move(lights);
	pxwm::WriteOptions options;
	options.compress = true;
	if (!pxwm::WriteFile(world, path, error, &options))
	{
		Msg("PXWM rad: cannot write %s: %s\n", path.c_str(), error.c_str());
		return 1;
	}
	Msg("PXWM rad: %zu lights -> %s (WLGT metadata pass; LMAP/LPRB baking not implemented)\n",
		world.lights.size(), path.c_str());
	return 0;
}
