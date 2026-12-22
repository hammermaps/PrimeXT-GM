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
#include "spherical_harmonics.h"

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

	void BuildCellProbes(pxwm::World &world, std::vector<pxwm::LightProbe> &probes)
	{
		probes.clear();
		for (const pxwm::Cell &cell : world.cells)
		{
			pxwm::LightProbe probe;
			probe.cell_id = cell.id;
			for (int a = 0; a < 3; ++a)
				probe.position[a] = (cell.local_min[a] + cell.local_max[a]) * 0.5f;
			const double center[3] = {
				double(cell.origin[0]) + double(probe.position[0]),
				double(cell.origin[1]) + double(probe.position[1]),
				double(cell.origin[2]) + double(probe.position[2])
			};
			SphericalHarmonics::RGB sh;
			for (const pxwm::Light &light : world.lights)
			{
				const double dx = light.origin[0] - center[0];
				const double dy = light.origin[1] - center[1];
				const double dz = light.origin[2] - center[2];
				const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
				if (dist <= 1e-6 || light.radius <= 0.0f) continue;
				const double atten = (1.0 - dist / double(light.radius)) * double(light.intensity);
				if (atten <= 0.0) continue;
				const float dir[3] = { float(dx / dist), float(dy / dist), float(dz / dist) };
				const float radiance[3] = {
					float(double(light.color[0]) * atten),
					float(double(light.color[1]) * atten),
					float(double(light.color[2]) * atten)
				};
				sh.Project(dir, radiance, 1.0f);
			}
			for (int band = 0; band < 9; ++band)
				for (int channel = 0; channel < 3; ++channel)
					probe.sh[band][channel] = sh.c[band][channel];
			probes.push_back(probe);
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
	if (!world.lights.empty())
	{
		std::vector<pxwm::LightProbe> probes;
		BuildCellProbes(world, probes);
		world.light_probes = std::move(probes);
	}
	pxwm::WriteOptions options;
	options.compress = true;
	if (!pxwm::WriteFile(world, path, error, &options))
	{
		Msg("PXWM rad: cannot write %s: %s\n", path.c_str(), error.c_str());
		return 1;
	}
	Msg("PXWM rad: %zu lights, %zu SH9 probes -> %s (WLGT/LPRB metadata pass; LMAP baking not implemented)\n",
		world.lights.size(), world.light_probes.size(), path.c_str());
	return 0;
}
