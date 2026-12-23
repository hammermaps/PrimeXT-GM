/*
 * Shared PXWM output backend for pxcsg/pxbsp (prototype).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Converts the post-BSP30 face/texinfo/entity state produced by the existing
 * pxcsg -> pxbsp pipeline into a PXWM v1 World. Static world triangles are
 * clipped into 4096-unit cells; render geometry and collision geometry are
 * emitted as separate chunks. This is the first compiler-backend slice and
 * deliberately stays behind -format=pxwm; the BSP30 path remains the default.
 */
#include "pxwm_export.h"

#include "cmdlib.h"
#include "mathlib.h"
#include "bspfile.h"
#include "worldformat/pxwm.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
	struct Tri
	{
		double p[3][3];
	};

	struct CellBuilder
	{
		pxwm::Mesh mesh;
		pxwm::CollisionShape collision;
	};

	struct Stats
	{
		int faces = 0;
		int source_tris = 0;
		int clipped_tris = 0;
		int degenerate_tris = 0;
		int cells = 0;
		int materials = 0;
		int entities = 0;
		int patches = 0;
		int lights = 0;
		int assets = 0;
		int welded_render_vertices = 0;
		int welded_collision_vertices = 0;
		int duplicate_collision_tris = 0;
	};

	constexpr uint32_t kDefaultCellSize = 4096;
	constexpr double kAreaEpsilon = 1e-6;

	bool IsFinite(double v)
	{
		return std::isfinite(v);
	}

	bool TextureName(int texinfo, std::string &name)
	{
		name = "default";
		if (texinfo < 0 || texinfo >= g_numtexinfo || !g_dtexdata)
			return false;
		const dtexinfo_t *info = &g_texinfo[texinfo];
		if (info->miptex < 0)
			return false;
		const dmiptexlump_t *lump = reinterpret_cast<const dmiptexlump_t *>(g_dtexdata);
		if (info->miptex >= lump->nummiptex)
			return false;
		const int ofs = lump->dataofs[info->miptex];
		if (ofs < 0 || ofs + int(sizeof(miptex_t)) > g_texdatasize)
			return false;
		const miptex_t *miptex = reinterpret_cast<const miptex_t *>(g_dtexdata + ofs);
		if (!miptex->name[0])
			return false;
		name = miptex->name;
		return true;
	}

	void TextureCoords(int texinfo, const double p[3], float uv[2])
	{
		uv[0] = 0;
		uv[1] = 0;
		if (texinfo < 0 || texinfo >= g_numtexinfo)
			return;
		const dtexinfo_t &tx = g_texinfo[texinfo];
		uv[0] = float(p[0] * tx.vecs[0][0] + p[1] * tx.vecs[0][1] + p[2] * tx.vecs[0][2] + tx.vecs[0][3]);
		uv[1] = float(p[0] * tx.vecs[1][0] + p[1] * tx.vecs[1][1] + p[2] * tx.vecs[1][2] + tx.vecs[1][3]);
	}

	bool FaceVertices(const dface_t &face, std::vector<std::array<double, 3>> &out)
	{
		out.clear();
		if (face.numedges < 3)
			return false;
		out.reserve(size_t(face.numedges));
		for (int i = 0; i < face.numedges; ++i)
		{
			const int edge_index = face.firstedge + i;
			if (edge_index < 0 || edge_index >= g_numsurfedges)
				return false;
			const int e = g_dsurfedges[edge_index];
			const int edge = abs(e);
			if (edge <= 0 || edge >= g_numedges)
				return false;
			const int vert = g_dedges[edge].v[(e > 0) ? 0 : 1];
			if (vert < 0 || vert >= g_numvertexes)
				return false;
			const float *v = g_dvertexes[vert].point;
			out.push_back({ double(v[0]), double(v[1]), double(v[2]) });
		}
		return out.size() >= 3;
	}

	void TriangleNormal(const Tri &tri, double normal[3])
	{
		const double ax = tri.p[1][0] - tri.p[0][0];
		const double ay = tri.p[1][1] - tri.p[0][1];
		const double az = tri.p[1][2] - tri.p[0][2];
		const double bx = tri.p[2][0] - tri.p[0][0];
		const double by = tri.p[2][1] - tri.p[0][1];
		const double bz = tri.p[2][2] - tri.p[0][2];
		normal[0] = ay * bz - az * by;
		normal[1] = az * bx - ax * bz;
		normal[2] = ax * by - ay * bx;
		const double len = std::sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
		if (len > 1e-12)
		{
			normal[0] /= len;
			normal[1] /= len;
			normal[2] /= len;
		}
	}

	double TriangleArea2(const Tri &tri)
	{
		double n[3];
		TriangleNormal(tri, n);
		const double ax = tri.p[1][0] - tri.p[0][0];
		const double ay = tri.p[1][1] - tri.p[0][1];
		const double az = tri.p[1][2] - tri.p[0][2];
		const double bx = tri.p[2][0] - tri.p[0][0];
		const double by = tri.p[2][1] - tri.p[0][1];
		const double bz = tri.p[2][2] - tri.p[0][2];
		const double cx = ay * bz - az * by;
		const double cy = az * bx - ax * bz;
		const double cz = ax * by - ay * bx;
		return 0.5 * std::sqrt(cx * cx + cy * cy + cz * cz);
	}

	void UpdateBounds(const float p[3], float mins[3], float maxs[3])
	{
		for (int a = 0; a < 3; ++a)
		{
			mins[a] = std::min(mins[a], p[a]);
			maxs[a] = std::max(maxs[a], p[a]);
		}
	}

	int NextEntityId()
	{
		static int next_id = 0;
		return ++next_id;
	}

	std::string StripQuotes(const std::string &token)
	{
		if (token.size() >= 2 && token.front() == '"' && token.back() == '"')
			return token.substr(1, token.size() - 2);
		return token;
	}

	// Entity parsing is implemented against a local World so the parser can be
	// called from WritePXWMFile without leaking globals.
	void ParseEntityTokens(const std::vector<std::string> &tokens, pxwm::World &world,
		const pxwm::CellGrid &grid, const std::map<uint64_t, pxwm::Cell> &cells, int &count)
	{
		count = 0;
		size_t i = 0;
		while (i < tokens.size())
		{
			if (tokens[i] != "{")
			{
				++i;
				continue;
			}
			++i;
			pxwm::Entity ent;
			ent.id = uint64_t(NextEntityId());
			ent.classname = "unknown";
			ent.cell_id = pxwm::kGlobalCellId;
			bool have_origin = false;
			double origin[3] = { 0, 0, 0 };
			bool have_angle_key = false;
			bool have_angles_key = false;
			float angle_angles[3] = { 0, 0, 0 };
			float euler_angles[3] = { 0, 0, 0 };
			while (i < tokens.size() && tokens[i] != "}")
			{
				if (i + 1 >= tokens.size())
					break;
				std::string key = StripQuotes(tokens[i++]);
				std::string value = StripQuotes(tokens[i++]);
				if (key == "classname")
					ent.classname = value;
				else if (key == "origin")
				{
					double v[3] = {};
					if (std::sscanf(value.c_str(), "%lf %lf %lf", &v[0], &v[1], &v[2]) == 3)
					{
						for (int a = 0; a < 3; ++a) origin[a] = v[a];
						have_origin = true;
					}
				}
				else if (key == "angle")
				{
					double yaw = 0.0;
					if (std::sscanf(value.c_str(), "%lf", &yaw) == 1)
					{
						// Match mapents.cpp: Quake style -1/-2 mean up/down.
						angle_angles[0] = yaw == -1.0 ? -90.0f : (yaw == -2.0 ? 90.0f : 0.0f);
						angle_angles[1] = yaw >= 0.0 ? float(yaw) : 0.0f;
						angle_angles[2] = 0.0f;
						have_angle_key = true;
					}
				}
				else if (key == "angles")
				{
					double v[3] = {};
					if (std::sscanf(value.c_str(), "%lf %lf %lf", &v[0], &v[1], &v[2]) == 3)
					{
						for (int a = 0; a < 3; ++a) euler_angles[a] = float(v[a]);
						have_angles_key = true;
					}
				}
				// Emit orientation only once through the canonical "angles"
				// field in PXWM metadata. Replaying the raw "angle"/"angles"
				// keyvalues later can override it in map key order (e.g. the
				// intro-room keyboard has angle=315 before default angles=0).
				if (key != "angle" && key != "angles")
					ent.keyvalues.emplace_back(std::move(key), std::move(value));
			}
			if (i < tokens.size() && tokens[i] == "}")
				++i;
			for (int a = 0; a < 3; ++a) ent.origin[a] = have_origin ? origin[a] : 0.0;
			if (have_angle_key)
			{
				for (int a = 0; a < 3; ++a) ent.angles[a] = angle_angles[a];
			}
			else if (have_angles_key)
			{
				for (int a = 0; a < 3; ++a) ent.angles[a] = euler_angles[a];
			}
			if (have_origin)
			{
				int32_t idx[3] = {};
				if (grid.IndexForPoint(ent.origin, idx))
				{
					uint64_t cid = 0;
					if (grid.IdForIndex(idx[0], idx[1], idx[2], cid) && cells.find(cid) != cells.end())
						ent.cell_id = cid;
				}
			}
			world.entities.push_back(std::move(ent));
			count++;
		}
	}

	void BindEntityCells(pxwm::World &world, const pxwm::CellGrid &grid,
		const std::map<uint64_t, pxwm::Cell> &cells)
	{
		for (pxwm::Entity &ent : world.entities)
		{
			bool has_origin = false;
			for (const auto &kv : ent.keyvalues)
			{
				if (kv.first == "origin")
				{
					has_origin = true;
					break;
				}
			}
			if (!has_origin)
				continue;
			int32_t idx[3] = {};
			if (!grid.IndexForPoint(ent.origin, idx))
				continue;
			uint64_t cid = 0;
			if (grid.IdForIndex(idx[0], idx[1], idx[2], cid) && cells.find(cid) != cells.end())
				ent.cell_id = cid;
		}
	}

	bool ContainsLightClass(const std::string &classname)
	{
		std::string upper = classname;
		for (char &c : upper)
			c = char(std::toupper((unsigned char)c));
		return upper.find("LIGHT") != std::string::npos;
	}

	void CollectEntityLights(pxwm::World &world, Stats &stats)
	{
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
				for (char &c : key) c = char(std::toupper((unsigned char)c));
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
			world.lights.push_back(light);
			stats.lights++;
		}
	}

	struct ParsedPatch
	{
		std::string texture;
		uint32_t width = 0;
		uint32_t height = 0;
		std::vector<double> points; // row-major: v * width + u, xyz
		std::vector<float> uvs; // row-major: v * width + u, uv
	};

	class MapTokenReader
	{
	public:
		explicit MapTokenReader(const std::string &text) : m_text(text) {}

		bool Next(std::string &out)
		{
			out.clear();
			for (;;)
			{
				while (m_pos < m_text.size())
				{
					const unsigned char c = (unsigned char)m_text[m_pos];
					if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
						++m_pos;
					else break;
				}
				if (m_pos >= m_text.size())
					return false;
				if (m_text[m_pos] == '/' && m_pos + 1 < m_text.size() && m_text[m_pos + 1] == '/')
				{
					m_pos += 2;
					while (m_pos < m_text.size() && m_text[m_pos] != '\n') ++m_pos;
					continue;
				}
				if (m_text[m_pos] == '/' && m_pos + 1 < m_text.size() && m_text[m_pos + 1] == '*')
				{
					m_pos += 2;
					while (m_pos + 1 < m_text.size() && !(m_text[m_pos] == '*' && m_text[m_pos + 1] == '/')) ++m_pos;
					if (m_pos + 1 < m_text.size()) m_pos += 2;
					continue;
				}
				break;
			}
			const char c = m_text[m_pos];
			if (c == '"')
			{
				++m_pos;
				while (m_pos < m_text.size() && m_text[m_pos] != '"')
					out.push_back(m_text[m_pos++]);
				if (m_pos < m_text.size()) ++m_pos;
				return true;
			}
			if (c == '{' || c == '}' || c == '(' || c == ')')
			{
				out.push_back(c);
				++m_pos;
				return true;
			}
			while (m_pos < m_text.size())
			{
				const char ch = m_text[m_pos];
				if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '{' || ch == '}' || ch == '(' || ch == ')')
					break;
				out.push_back(ch);
				++m_pos;
			}
			return !out.empty();
		}

	private:
		const std::string &m_text;
		size_t m_pos = 0;
	};

	void ParseMapPatches(const std::string &path, std::vector<ParsedPatch> &patches)
	{
		FILE *f = std::fopen(path.c_str(), "rb");
		if (!f)
			return;
		std::string text;
		char buf[4096];
		size_t n = 0;
		while ((n = std::fread(buf, 1, sizeof(buf), f)) != 0)
			text.append(buf, n);
		std::fclose(f);
		MapTokenReader reader(text);
		std::string tok;
		while (reader.Next(tok))
		{
			if (tok != "patchDef2")
				continue;
			ParsedPatch pp;
			if (!reader.Next(tok) || tok != "{") continue;
			if (!reader.Next(pp.texture)) continue;
			if (!reader.Next(tok) || tok != "(") continue;
			double dims[5] = {};
			bool ok = true;
			for (int k = 0; k < 5; ++k)
			{
				if (!reader.Next(tok)) { ok = false; break; }
				dims[k] = std::atof(tok.c_str());
			}
			if (!ok || !reader.Next(tok) || tok != ")") continue;
			if (dims[0] < 2 || dims[1] < 2 || dims[0] > 32 || dims[1] > 32) continue;
			pp.width = uint32_t(dims[0]);
			pp.height = uint32_t(dims[1]);
			const size_t count = size_t(pp.width) * size_t(pp.height);
			pp.points.assign(count * 3, 0.0);
			pp.uvs.assign(count * 2, 0.0f);
			if (!reader.Next(tok) || tok != "(") continue;
			for (uint32_t j = 0; j < pp.width && ok; ++j)
			{
				if (!reader.Next(tok) || tok != "(") { ok = false; break; }
				for (uint32_t i = 0; i < pp.height && ok; ++i)
				{
					double vals[5] = {};
					if (!reader.Next(tok) || tok != "(") { ok = false; break; }
					for (int k = 0; k < 5; ++k)
					{
						if (!reader.Next(tok)) { ok = false; break; }
						vals[k] = std::atof(tok.c_str());
					}
					if (!ok || !reader.Next(tok) || tok != ")") { ok = false; break; }
					const size_t idx = size_t(i) * size_t(pp.width) + size_t(j);
					for (int a = 0; a < 3; ++a) pp.points[idx * 3 + a] = vals[a];
					pp.uvs[idx * 2 + 0] = float(vals[3]);
					pp.uvs[idx * 2 + 1] = float(vals[4]);
				}
				if (!ok || !reader.Next(tok) || tok != ")") { ok = false; break; }
			}
			if (!ok || !reader.Next(tok) || tok != ")")
				continue;
			patches.push_back(std::move(pp));
		}
	}

	void OptimizeCellBuilder(CellBuilder &builder, Stats &stats)
	{
		// Weld exact duplicate render vertices; this keeps submesh index ranges
		// valid because triangles are never reordered or removed from GEOM.
		if (!builder.mesh.vertices.empty() && builder.mesh.indices.size() % 3 == 0)
		{
			std::vector<pxwm::Vertex> welded;
			std::map<std::array<float, 8>, uint32_t> lookup;
			std::vector<uint32_t> remap(builder.mesh.vertices.size(), 0);
			for (size_t i = 0; i < builder.mesh.vertices.size(); ++i)
			{
				const pxwm::Vertex &v = builder.mesh.vertices[i];
				std::array<float, 8> key = {
					v.position[0], v.position[1], v.position[2],
					v.normal[0], v.normal[1], v.normal[2],
					v.uv[0], v.uv[1]
				};
				auto it = lookup.find(key);
				if (it != lookup.end())
				{
					remap[i] = it->second;
					continue;
				}
				uint32_t index = uint32_t(welded.size());
				welded.push_back(v);
				lookup.emplace(key, index);
				remap[i] = index;
			}
			stats.welded_render_vertices += int(builder.mesh.vertices.size() - welded.size());
			for (uint32_t &index : builder.mesh.indices)
			{
				if (index >= remap.size())
					continue;
				index = remap[index];
			}
			builder.mesh.vertices.swap(welded);
		}

		// Weld collision vertices and drop duplicate/degenerate collision
		// triangles independently from render geometry.
		if (!builder.collision.vertices.empty() && builder.collision.indices.size() % 3 == 0)
		{
			std::vector<float> welded;
			std::map<std::array<float, 3>, uint32_t> lookup;
			const size_t old_count = builder.collision.vertices.size() / 3;
			std::vector<uint32_t> remap(old_count, 0);
			for (size_t i = 0; i < old_count; ++i)
			{
				std::array<float, 3> key = {
					builder.collision.vertices[i * 3],
					builder.collision.vertices[i * 3 + 1],
					builder.collision.vertices[i * 3 + 2]
				};
				auto it = lookup.find(key);
				if (it != lookup.end())
				{
					remap[i] = it->second;
					continue;
				}
				uint32_t index = uint32_t(welded.size() / 3);
				welded.push_back(key[0]);
				welded.push_back(key[1]);
				welded.push_back(key[2]);
				lookup.emplace(key, index);
				remap[i] = index;
			}
			std::vector<uint32_t> new_indices;
			std::set<std::array<uint32_t, 3>> seen;
			for (size_t i = 0; i + 2 < builder.collision.indices.size(); i += 3)
			{
				uint32_t a_old = builder.collision.indices[i];
				uint32_t b_old = builder.collision.indices[i + 1];
				uint32_t c_old = builder.collision.indices[i + 2];
				if (a_old >= remap.size() || b_old >= remap.size() || c_old >= remap.size())
				{
					new_indices.push_back(a_old);
					new_indices.push_back(b_old);
					new_indices.push_back(c_old);
					continue;
				}
				std::array<uint32_t, 3> tri = { remap[a_old], remap[b_old], remap[c_old] };
				if (tri[0] == tri[1] || tri[1] == tri[2] || tri[0] == tri[2])
				{
					stats.duplicate_collision_tris++;
					continue;
				}
				std::array<uint32_t, 3> key = tri;
				std::sort(key.begin(), key.end());
				if (!seen.insert(key).second)
				{
					stats.duplicate_collision_tris++;
					continue;
				}
				new_indices.push_back(tri[0]);
				new_indices.push_back(tri[1]);
				new_indices.push_back(tri[2]);
			}
			stats.welded_collision_vertices += int(old_count - welded.size() / 3);
			builder.collision.vertices.swap(welded);
			builder.collision.indices.swap(new_indices);
		}
	}

	bool BuildWorld(const std::vector<std::array<double, 3>> &world_bounds, const std::string &map_path,
		pxwm::World &world, Stats &stats, std::string &error)
	{
		world = pxwm::World();
		world.info.cell_size = kDefaultCellSize;
		world.info.grid_origin[0] = world.info.grid_origin[1] = world.info.grid_origin[2] = 0;
		for (int a = 0; a < 3; ++a)
		{
			world.info.world_min[a] = world_bounds[0][a];
			world.info.world_max[a] = world_bounds[1][a];
		}
		pxwm::CellGrid grid;
		grid.cell_size = kDefaultCellSize;
		grid.origin[0] = grid.origin[1] = grid.origin[2] = 0;

		std::map<std::string, uint32_t> material_ids;
		std::map<uint64_t, pxwm::Cell> cells;
		std::map<std::tuple<uint64_t, uint64_t, uint32_t>, CellBuilder> builders;

		auto materialForTexture = [&](const std::string &texture) -> uint32_t
		{
			auto it = material_ids.find(texture);
			if (it != material_ids.end())
				return it->second;
			const uint32_t id = uint32_t(world.materials.size() + 1);
			pxwm::Material mat;
			mat.id = id;
			mat.name = texture;
			mat.base_texture = texture;
			mat.shader = 1;
			world.materials.push_back(mat);
			material_ids[texture] = id;
			return id;
		};

		auto ensureCell = [&](uint64_t cid, int64_t origin[3]) -> pxwm::Cell &
		{
			auto it = cells.find(cid);
			if (it != cells.end())
				return it->second;
			pxwm::Cell cell;
			cell.id = cid;
			for (int a = 0; a < 3; ++a)
			{
				cell.origin[a] = origin[a];
				cell.local_min[a] = 1e30f;
				cell.local_max[a] = -1e30f;
			}
			auto res = cells.emplace(cid, cell);
			return res.first->second;
		};

		auto appendTri = [&](uint64_t cid, uint64_t owner_id, const int64_t origin[3], uint32_t material_id,
			const double tri[3][3], const double normal[3], int texinfo)
		{
			CellBuilder &builder = builders[{ cid, owner_id, material_id }];
			if (builder.mesh.submeshes.empty())
			{
				builder.mesh.cell_id = cid;
				builder.mesh.owner_id = owner_id;
				builder.collision.cell_id = cid;
				builder.collision.owner_id = owner_id;
				builder.collision.kind = pxwm::kCollisionTriangleMesh;
				builder.collision.content_flags = 0;
				builder.collision.material_id = material_id;
			}
			const uint32_t base = uint32_t(builder.mesh.vertices.size());
			for (int i = 0; i < 3; ++i)
			{
				pxwm::Vertex v;
				float local[3];
				for (int a = 0; a < 3; ++a)
				{
					local[a] = float(tri[i][a] - double(origin[a]));
					v.position[a] = local[a];
				}
				v.normal[0] = float(normal[0]);
				v.normal[1] = float(normal[1]);
				v.normal[2] = float(normal[2]);
				TextureCoords(texinfo, tri[i], v.uv);
				builder.mesh.vertices.push_back(v);
				builder.collision.vertices.push_back(local[0]);
				builder.collision.vertices.push_back(local[1]);
				builder.collision.vertices.push_back(local[2]);
			}
			builder.mesh.indices.push_back(base);
			builder.mesh.indices.push_back(base + 1);
			builder.mesh.indices.push_back(base + 2);
			// GoldSrc face edge order is clockwise when viewed from the front;
			// flip collision triangles so PhysX/trace normals point outward.
			builder.collision.indices.push_back(base);
			builder.collision.indices.push_back(base + 2);
			builder.collision.indices.push_back(base + 1);
			stats.clipped_tris++;
		};

		// Parse entities before geometry so entity-owned brush submodels can
		// be assigned stable PXWM owner ids. Cell binding is completed after
		// the clipped cells exist.
		std::vector<std::string> tokens;
		std::string current;
		bool in_quote = false;
		for (int i = 0; i < g_entdatasize; ++i)
		{
			const char c = g_dentdata[i];
			if (!c) break;
			if (in_quote)
			{
				current.push_back(c);
				if (c == '"') { in_quote = false; tokens.push_back(current); current.clear(); }
				continue;
			}
			if (c == '"')
			{
				if (!current.empty()) { tokens.push_back(current); current.clear(); }
				current.push_back(c);
				in_quote = true;
			}
			else if (c == '{' || c == '}')
			{
				if (!current.empty()) { tokens.push_back(current); current.clear(); }
				tokens.push_back(std::string(1, c));
			}
			else if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
			{
				if (!current.empty()) { tokens.push_back(current); current.clear(); }
			}
			else current.push_back(c);
		}
		if (!current.empty()) tokens.push_back(current);
		{
			std::map<uint64_t, pxwm::Cell> empty_cells;
			ParseEntityTokens(tokens, world, grid, empty_cells, stats.entities);
		}

		// Preserve brush submodel bounds on the owning entity even when the
		// compiler emitted no faces for it (trigger brushes are invisible).
		for (pxwm::Entity &ent : world.entities)
		{
			int modnum = 0;
			bool has_model = false;
			for (const auto &kv : ent.keyvalues)
			{
				if (kv.first == "model" && kv.second.size() > 1 && kv.second[0] == '*')
				{
					modnum = std::atoi(kv.second.c_str() + 1);
					has_model = true;
					break;
				}
			}
			if (!has_model || modnum < 1 || modnum >= g_nummodels)
				continue;
			char mins[128], maxs[128];
			std::snprintf(mins, sizeof(mins), "%.9g %.9g %.9g",
				g_dmodels[modnum].mins[0], g_dmodels[modnum].mins[1], g_dmodels[modnum].mins[2]);
			std::snprintf(maxs, sizeof(maxs), "%.9g %.9g %.9g",
				g_dmodels[modnum].maxs[0], g_dmodels[modnum].maxs[1], g_dmodels[modnum].maxs[2]);
			ent.keyvalues.emplace_back("pxwm_mins", mins);
			ent.keyvalues.emplace_back("pxwm_maxs", maxs);
		}

		// Map GoldSrc brush submodels (*1, *2, ...) to their owner entities
		// and stamp each face with the matching PXWM owner id.
		std::map<int, uint64_t> submodel_owner;
		for (const pxwm::Entity &ent : world.entities)
		{
			for (const auto &kv : ent.keyvalues)
			{
				if (kv.first != "model" || kv.second.size() < 2 || kv.second[0] != '*')
					continue;
				const int modnum = std::atoi(kv.second.c_str() + 1);
				if (modnum > 0 && modnum < g_nummodels)
					submodel_owner[modnum] = ent.id;
			}
		}
		std::vector<uint64_t> face_owner(g_numfaces, 0);
		for (int modnum = 1; modnum < g_nummodels; ++modnum)
		{
			auto it = submodel_owner.find(modnum);
			if (it == submodel_owner.end())
				continue;
			const dmodel_t &bm = g_dmodels[modnum];
			for (int fi = bm.firstface; fi < bm.firstface + bm.numfaces; ++fi)
			{
				if (fi >= 0 && fi < g_numfaces)
					face_owner[fi] = it->second;
			}
		}

		for (int fi = 0; fi < g_numfaces; ++fi)
		{
			const dface_t &face = g_dfaces[fi];
			const uint64_t owner_id = (fi < int(face_owner.size())) ? face_owner[fi] : 0;
			std::vector<std::array<double, 3>> points;
			if (!FaceVertices(face, points))
				continue;
			std::string texture;
			TextureName(face.texinfo, texture);
			const uint32_t material_id = materialForTexture(texture);
			double normal[3] = { 0, 0, 1 };
			if (face.planenum >= 0 && face.planenum < g_numplanes)
			{
				const float *n = g_dplanes[face.planenum].normal;
				normal[0] = double(n[0]);
				normal[1] = double(n[1]);
				normal[2] = double(n[2]);
				if (face.side)
				{
					normal[0] = -normal[0];
					normal[1] = -normal[1];
					normal[2] = -normal[2];
				}
			}
			stats.faces++;
			for (size_t i = 1; i + 1 < points.size(); ++i)
			{
				Tri tri = { { { points[0][0], points[0][1], points[0][2] },
					{ points[i][0], points[i][1], points[i][2] },
					{ points[i + 1][0], points[i + 1][1], points[i + 1][2] } } };
				stats.source_tris++;
				if (TriangleArea2(tri) < kAreaEpsilon)
				{
					stats.degenerate_tris++;
					continue;
				}
				int32_t min_idx[3] = {}, max_idx[3] = {};
				double tmin[3] = { tri.p[0][0], tri.p[0][1], tri.p[0][2] };
				double tmax[3] = { tri.p[0][0], tri.p[0][1], tri.p[0][2] };
				for (int v = 1; v < 3; ++v)
					for (int a = 0; a < 3; ++a)
					{
						tmin[a] = std::min(tmin[a], tri.p[v][a]);
						tmax[a] = std::max(tmax[a], tri.p[v][a]);
					}
				if (!grid.IndexForPoint(tmin, min_idx) || !grid.IndexForPoint(tmax, max_idx))
					continue;
				for (int32_t gx = min_idx[0]; gx <= max_idx[0]; ++gx)
				for (int32_t gy = min_idx[1]; gy <= max_idx[1]; ++gy)
				for (int32_t gz = min_idx[2]; gz <= max_idx[2]; ++gz)
				{
					uint64_t cid = 0;
					int64_t origin[3] = {};
					if (!grid.IdForIndex(gx, gy, gz, cid) || !grid.OriginForIndex(gx, gy, gz, origin))
						continue;
					std::vector<std::array<std::array<double, 3>, 3>> clipped;
					if (!pxwm::ClipTriangleToCell(tri.p, grid, gx, gy, gz, clipped, 1e-4))
						continue;
					if (clipped.empty())
						continue;
					ensureCell(cid, origin);
					for (const auto &ct : clipped)
					{
						Tri out = { { { ct[0][0], ct[0][1], ct[0][2] },
							{ ct[1][0], ct[1][1], ct[1][2] },
							{ ct[2][0], ct[2][1], ct[2][2] } } };
						if (TriangleArea2(out) < kAreaEpsilon)
							continue;
						appendTri(cid, owner_id, origin, material_id, out.p, normal, face.texinfo);
					}
				}
			}
		}

		// Tighten each cell's local bounds to the clipped geometry it owns.
		for (auto &kv : builders)
		{
			const uint64_t cid = std::get<0>(kv.first);
			pxwm::Cell &cell = cells[cid];
			for (const pxwm::Vertex &v : kv.second.mesh.vertices)
			{
				for (int a = 0; a < 3; ++a)
				{
					cell.local_min[a] = std::min(cell.local_min[a], v.position[a]);
					cell.local_max[a] = std::max(cell.local_max[a], v.position[a]);
				}
			}
		}
		for (auto &kv : cells)
		{
			pxwm::Cell &cell = kv.second;
			if (cell.local_min[0] > cell.local_max[0] || cell.local_min[1] > cell.local_max[1] || cell.local_min[2] > cell.local_max[2])
				continue;
			world.cells.push_back(cell);
		}
		// Build explicit adjacency for face-adjacent loaded cells. Neighbor links
		// are symmetric and only reference cells present in the CELLS chunk.
		for (pxwm::Cell &cell : world.cells)
		{
			int32_t idx[3] = {};
			const double cell_point[3] = { double(cell.origin[0]), double(cell.origin[1]), double(cell.origin[2]) };
			if (!grid.IndexForPoint(cell_point, idx))
				continue;
			static const int offsets[6][3] = {
				{ 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 },
				{ 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
			};
			for (const auto &off : offsets)
			{
				uint64_t nid = 0;
				if (!grid.IdForIndex(idx[0] + off[0], idx[1] + off[1], idx[2] + off[2], nid))
					continue;
				if (cells.find(nid) != cells.end())
					cell.neighbors.push_back(nid);
			}
			std::sort(cell.neighbors.begin(), cell.neighbors.end());
			cell.neighbors.erase(std::unique(cell.neighbors.begin(), cell.neighbors.end()), cell.neighbors.end());
		}
		for (auto &kv : builders)
		{
			CellBuilder &builder = kv.second;
			OptimizeCellBuilder(builder, stats);
			pxwm::Submesh sub;
			sub.material_id = std::get<2>(kv.first);
			sub.first_index = 0;
			sub.index_count = uint32_t(builder.mesh.indices.size());
			for (int a = 0; a < 3; ++a)
			{
				sub.bounds_min[a] = 1e30f;
				sub.bounds_max[a] = -1e30f;
			}
			for (const pxwm::Vertex &v : builder.mesh.vertices)
				UpdateBounds(v.position, sub.bounds_min, sub.bounds_max);
			builder.mesh.submeshes.push_back(sub);
			world.meshes.push_back(std::move(builder.mesh));
			world.collision_shapes.push_back(std::move(builder.collision));
		}
		// Preserve patchDef2 source curves from the .map side as PATC chunks.
		// The CSG-derived GEOM remains the canonical V1 render mesh.
		std::vector<ParsedPatch> map_patches;
		ParseMapPatches(map_path, map_patches);
		for (const ParsedPatch &pp : map_patches)
		{
			if (pp.points.empty()) continue;
			double centroid[3] = { 0, 0, 0 };
			const size_t count = pp.points.size() / 3;
			for (size_t i = 0; i < count; ++i)
				for (int a = 0; a < 3; ++a) centroid[a] += pp.points[i * 3 + a];
			for (int a = 0; a < 3; ++a) centroid[a] /= double(count);
			uint64_t anchor = 0;
			int32_t idx[3] = {};
			if (grid.IndexForPoint(centroid, idx))
			{
				uint64_t cid = 0;
				if (grid.IdForIndex(idx[0], idx[1], idx[2], cid) && cells.find(cid) != cells.end())
					anchor = cid;
			}
			if (anchor == 0)
			{
				const double first[3] = { pp.points[0], pp.points[1], pp.points[2] };
				if (grid.IndexForPoint(first, idx))
				{
					uint64_t cid = 0;
					if (grid.IdForIndex(idx[0], idx[1], idx[2], cid) && cells.find(cid) != cells.end())
						anchor = cid;
				}
			}
			if (anchor == 0) continue;
			pxwm::Patch patch;
			patch.cell_id = anchor;
			patch.owner_id = 0;
			patch.kind = 1;
			patch.u_count = pp.width;
			patch.v_count = pp.height;
			patch.material_id = materialForTexture(pp.texture);
			patch.tolerance = 1.0f;
			patch.has_control_uvs = true;
			patch.control_points = pp.points;
			patch.control_uvs = pp.uvs;
			world.patches.push_back(std::move(patch));
			stats.patches++;
		}

		// Cells are known now; bind point entities and derive light records.
		BindEntityCells(world, grid, cells);
		CollectEntityLights(world, stats);
		{
			std::set<std::string> seen_assets;
			for (const pxwm::Material &mat : world.materials)
			{
				if (mat.base_texture.empty() || !seen_assets.insert(mat.base_texture).second)
					continue;
				pxwm::Asset asset;
				asset.path = mat.base_texture;
				world.assets.push_back(std::move(asset));
				stats.assets++;
			}
		}
		stats.cells = int(world.cells.size());
		stats.materials = int(world.materials.size());

		if (world.cells.empty() || world.meshes.empty())
		{
			error = "PXWM backend: no static world geometry produced";
			return false;
		}
		if (!pxwm::ValidateWorld(world, error))
			return false;
		return true;
	}
}

bool WritePXWMFile(const char *source, std::string &error)
{
	if (!g_dentdata[0] && g_entdatasize <= 0)
	{
		error = "PXWM backend: missing entity data";
		return false;
	}
	std::vector<std::array<double, 3>> bounds = {
		{ 1e30, 1e30, 1e30 },
		{ -1e30, -1e30, -1e30 }
	};
	for (int i = 0; i < g_numvertexes; ++i)
	{
		const float *p = g_dvertexes[i].point;
		for (int a = 0; a < 3; ++a)
		{
			bounds[0][a] = std::min(bounds[0][a], double(p[a]));
			bounds[1][a] = std::max(bounds[1][a], double(p[a]));
		}
	}
	if (g_numvertexes == 0 || bounds[0][0] > bounds[1][0] || bounds[0][1] > bounds[1][1] || bounds[0][2] > bounds[1][2])
	{
		error = "PXWM backend: invalid world bounds";
		return false;
	}
	if (g_nummodels > 0)
	{
		for (int a = 0; a < 3; ++a)
		{
			bounds[0][a] = std::min(bounds[0][a], double(g_dmodels[0].mins[a]));
			bounds[1][a] = std::max(bounds[1][a], double(g_dmodels[0].maxs[a]));
		}
	}
	std::string map_path = source;
	{
		const size_t dot = map_path.find_last_of('.');
		const size_t slash = map_path.find_last_of("/\\");
		if (dot != std::string::npos && (slash == std::string::npos || dot > slash))
			map_path.erase(dot);
	}
	map_path += ".map";
	pxwm::World world;
	Stats stats;
	if (!BuildWorld(bounds, map_path, world, stats, error))
		return false;
	world.cubemaps.clear();
	for (int i = 0; i < g_numcubemaps && i < MAX_MAP_CUBEMAPS; ++i)
	{
		pxwm::Cubemap cube;
		for (int a = 0; a < 3; ++a)
			cube.origin[a] = g_dcubemaps[i].origin[a];
		cube.size = g_dcubemaps[i].size > 0 ? uint32_t(g_dcubemaps[i].size) : 256u;
		world.cubemaps.push_back(cube);
	}
	std::string output = source;
	const size_t dot = output.find_last_of('.');
	const size_t slash = output.find_last_of("/\\");
	if (dot != std::string::npos && (slash == std::string::npos || dot > slash))
		output.erase(dot);
	output += ".pxwm";
	pxwm::WriteOptions options;
	options.compress = true;
	if (!pxwm::WriteFile(world, output, error, &options))
	{
		error = "PXWM backend: write failed: " + error;
		return false;
	}
	Msg("PXWM: wrote %s (faces=%d source_tris=%d clipped_tris=%d cells=%d materials=%d assets=%d entities=%d patches=%d lights=%d welded_render=%d welded_collision=%d duplicate_collision_tris=%d)\n",
		output.c_str(), stats.faces, stats.source_tris, stats.clipped_tris,
		stats.cells, stats.materials, stats.assets, stats.entities, stats.patches, stats.lights,
		stats.welded_render_vertices, stats.welded_collision_vertices, stats.duplicate_collision_tris);
	error.clear();
	return true;
}
