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

	void BuildLightmaps(pxwm::World &world, std::vector<pxwm::LightmapPage> &pages,
		std::vector<pxwm::LightmapBinding> &bindings)
	{
		constexpr uint32_t kPageSize = 32;
		pages.clear();
		bindings.clear();
		for (const pxwm::Mesh &mesh : world.meshes)
		{
			const pxwm::Cell *cell = nullptr;
			for (const pxwm::Cell &c : world.cells)
				if (c.id == mesh.cell_id) { cell = &c; break; }
			const double origin[3] = {
				cell ? double(cell->origin[0]) : 0.0,
				cell ? double(cell->origin[1]) : 0.0,
				cell ? double(cell->origin[2]) : 0.0
			};
			for (const pxwm::Submesh &sm : mesh.submeshes)
			{
				if (sm.index_count < 3 || sm.first_index >= mesh.indices.size()) continue;
				float umin = 1e30f, vmin = 1e30f, umax = -1e30f, vmax = -1e30f;
				const uint32_t end_index = std::min<uint32_t>(uint32_t(mesh.indices.size()), sm.first_index + sm.index_count);
				for (uint32_t i = sm.first_index; i < end_index; ++i)
				{
					const uint32_t vi = mesh.indices[i];
					if (vi >= mesh.vertices.size()) continue;
					const pxwm::Vertex &v = mesh.vertices[vi];
					umin = std::min(umin, v.uv[0]);
					vmin = std::min(vmin, v.uv[1]);
					umax = std::max(umax, v.uv[0]);
					vmax = std::max(vmax, v.uv[1]);
				}
				if (!(umax > umin) || !(vmax > vmin)) continue;
				pxwm::LightmapPage page;
				page.width = kPageSize;
				page.height = kPageSize;
				page.format = 0;
				page.data.resize(size_t(kPageSize) * size_t(kPageSize) * 3u);
				for (size_t i = 0; i + 2 < page.data.size(); i += 3)
				{
					page.data[i + 0] = 30;
					page.data[i + 1] = 30;
					page.data[i + 2] = 30;
				}
				for (uint32_t i = sm.first_index; i + 2 < end_index; i += 3)
				{
					const uint32_t ia = mesh.indices[i], ib = mesh.indices[i + 1], ic = mesh.indices[i + 2];
					if (ia >= mesh.vertices.size() || ib >= mesh.vertices.size() || ic >= mesh.vertices.size()) continue;
					const pxwm::Vertex &va = mesh.vertices[ia];
					const pxwm::Vertex &vb = mesh.vertices[ib];
					const pxwm::Vertex &vc = mesh.vertices[ic];
					const double u0 = va.uv[0], v0 = va.uv[1];
					const double u1 = vb.uv[0], v1 = vb.uv[1];
					const double u2 = vc.uv[0], v2 = vc.uv[1];
					const double denom = (v1 - v2) * (u0 - u2) + (u2 - u1) * (v0 - v2);
					if (std::fabs(denom) < 1e-9) continue;
					const double p0[3] = { double(va.position[0]), double(va.position[1]), double(va.position[2]) };
					const double p1[3] = { double(vb.position[0]), double(vb.position[1]), double(vb.position[2]) };
					const double p2[3] = { double(vc.position[0]), double(vc.position[1]), double(vc.position[2]) };
					const double e1[3] = { p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2] };
					const double e2[3] = { p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2] };
					double normal[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
					const double nlen = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
					if (nlen < 1e-12) continue;
					for (int a = 0; a < 3; ++a) normal[a] /= nlen;
					for (uint32_t y = 0; y < kPageSize; ++y)
					{
						for (uint32_t x = 0; x < kPageSize; ++x)
						{
							const double u = double(umin) + (double(x) + 0.5) / double(kPageSize) * double(umax - umin);
							const double v = double(vmin) + (double(y) + 0.5) / double(kPageSize) * double(vmax - vmin);
							const double w0 = ((v1 - v2) * (u - u2) + (u2 - u1) * (v - v2)) / denom;
							const double w1 = ((v2 - v0) * (u - u2) + (u0 - u2) * (v - v2)) / denom;
							const double w2 = 1.0 - w0 - w1;
							if (w0 < -1e-5 || w1 < -1e-5 || w2 < -1e-5) continue;
							double rgb[3] = { 0.12, 0.12, 0.12 };
							const double local[3] = {
								w0 * p0[0] + w1 * p1[0] + w2 * p2[0],
								w0 * p0[1] + w1 * p1[1] + w2 * p2[1],
								w0 * p0[2] + w1 * p1[2] + w2 * p2[2]
							};
							const double world_pos[3] = { origin[0] + local[0], origin[1] + local[1], origin[2] + local[2] };
							for (const pxwm::Light &light : world.lights)
							{
								const double dx = light.origin[0] - world_pos[0];
								const double dy = light.origin[1] - world_pos[1];
								const double dz = light.origin[2] - world_pos[2];
								const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
								if (dist > double(light.radius) || light.radius <= 0.0f) continue;
								const double atten = (1.0 - dist / double(light.radius)) * double(light.intensity);
								if (atten <= 0.0) continue;
								const double ndotl = dist > 1e-9
									? std::fabs(normal[0] * dx / dist + normal[1] * dy / dist + normal[2] * dz / dist)
									: 1.0;
								const double factor = atten * (0.15 + 0.85 * ndotl);
								for (int c = 0; c < 3; ++c)
									rgb[c] += double(light.color[c]) * factor;
							}
							const size_t offset = (size_t(y) * kPageSize + size_t(x)) * 3u;
							for (int c = 0; c < 3; ++c)
								page.data[offset + size_t(c)] = uint8_t(std::min(1.0, std::max(0.0, rgb[c])) * 255.0 + 0.5);
						}
					}
				}
				pxwm::LightmapBinding b;
				b.cell_id = mesh.cell_id;
				b.material_id = sm.material_id;
				b.owner_id = mesh.owner_id;
				uint32_t local_index = 0;
				for (const pxwm::LightmapPage &existing : pages)
					if (existing.cell_id == mesh.cell_id) local_index++;
				b.page_index = local_index;
				page.cell_id = mesh.cell_id;
				page.local_index = local_index;
				b.uv_min[0] = umin; b.uv_min[1] = vmin;
				b.uv_max[0] = umax; b.uv_max[1] = vmax;
				pages.push_back(std::move(page));
				bindings.push_back(b);
			}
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
	if (!world.meshes.empty() && !world.materials.empty())
	{
		std::vector<pxwm::LightmapPage> pages;
		std::vector<pxwm::LightmapBinding> bindings;
		BuildLightmaps(world, pages, bindings);
		world.lightmap_pages = std::move(pages);
		world.lightmap_bindings = std::move(bindings);
	}
	pxwm::WriteOptions options;
	options.compress = true;
	if (!pxwm::WriteFile(world, path, error, &options))
	{
		Msg("PXWM rad: cannot write %s: %s\n", path.c_str(), error.c_str());
		return 1;
	}
	Msg("PXWM rad: %zu lights, %zu SH9 probes, %zu lightmap pages/%zu bindings -> %s (WLGT/LPRB/LMAP LDR bake)\n",
		world.lights.size(), world.light_probes.size(), world.lightmap_pages.size(), world.lightmap_bindings.size(), path.c_str());
	return 0;
}
