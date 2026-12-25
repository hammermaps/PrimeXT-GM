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
#include "stringlib.h"
#include "worldformat/pxwm.h"
#include "bsp_extdata.h"
#include "hdr_vertexlight.h"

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
		int smooth_vertices = 0;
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

	// Same rule as the engine's Mod_LooksLikeWaterTexture().
	bool IsLiquidTexture(const std::string &name)
	{
		return name[0] == '!' || name[0] == '*'
			|| !Q_strnicmp(name.c_str(), "water", 5) || !Q_strnicmp(name.c_str(), "laser", 5);
	}

	// Same names as in the renderer, these surfaces show another view on one plane.
	bool IsPlanarTexture(const std::string &name)
	{
		static const char *const prefixes[] = { "movie", "mirror", "reflect", "portal", "monitor" };
		for (const char *prefix : prefixes)
			if (!Q_strnicmp(name.c_str(), prefix, int(std::strlen(prefix))))
				return true;
		return false;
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

	bool FaceVertices(const dface32_t &face, std::vector<std::array<double, 3>> &out)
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

	// Vertex normals of pxrad, blended across the edges of round shapes. Before the
	// lighting pass there are none and every face is flat.
	class SmoothNormals
	{
	public:
		SmoothNormals()
		{
			if (!g_dnormaldata || g_normaldatasize < int(sizeof(dnormallump_t)))
				return;
			dnormallump_t header;
			std::memcpy(&header, g_dnormaldata, sizeof(header));
			if (header.ident != NORMIDENT || header.numnormals <= 0)
				return;
			const int64_t size = int64_t(sizeof(header)) + int64_t(g_numsurfedges) * sizeof(dvertnorm_t)
				+ int64_t(header.numnormals) * sizeof(dnormal_t);
			if (size != g_normaldatasize)
				return;
			m_count = header.numnormals;
			m_indices = g_dnormaldata + sizeof(header);
			m_normals = m_indices + size_t(g_numsurfedges) * sizeof(dvertnorm_t);
		}

		// flat: normal of the face, used when nothing was blended
		void Get(int surfedge, const double flat[3], double out[3]) const
		{
			std::copy_n(flat, 3, out);
			if (!m_count || surfedge < 0 || surfedge >= g_numsurfedges)
				return;
			dvertnorm_t index;
			std::memcpy(&index, m_indices + size_t(surfedge) * sizeof(index), sizeof(index));
			if (index <= 0 || index >= m_count)
				return;
			dnormal_t stored;
			std::memcpy(&stored, m_normals + size_t(index) * sizeof(stored), sizeof(stored));
			const double dot = stored.normal[0] * flat[0] + stored.normal[1] * flat[1] + stored.normal[2] * flat[2];
			// pxrad shares normals within two degrees, flat faces have to stay exact
			if (!std::isfinite(dot) || dot <= 0.0 || dot > 0.9993)
				return;
			for (int a = 0; a < 3; ++a)
				out[a] = stored.normal[a];
		}

	private:
		int m_count = 0;
		const byte *m_indices = nullptr;
		const byte *m_normals = nullptr;
	};

	// blends the normals of the corners at a point of the triangle
	void InterpolateNormal(const Tri &tri, const double corners[3][3], const double p[3], double out[3])
	{
		double e0[3], e1[3], d[3];
		for (int a = 0; a < 3; ++a)
		{
			e0[a] = tri.p[1][a] - tri.p[0][a];
			e1[a] = tri.p[2][a] - tri.p[0][a];
			d[a] = p[a] - tri.p[0][a];
		}
		auto dot = [](const double *x, const double *y) { return x[0] * y[0] + x[1] * y[1] + x[2] * y[2]; };
		const double d00 = dot(e0, e0), d01 = dot(e0, e1), d11 = dot(e1, e1);
		const double det = d00 * d11 - d01 * d01;
		double v = 0.0, w = 0.0;
		if (std::fabs(det) > 1e-12)
		{
			v = (d11 * dot(d, e0) - d01 * dot(d, e1)) / det;
			w = (d00 * dot(d, e1) - d01 * dot(d, e0)) / det;
		}
		for (int a = 0; a < 3; ++a)
			out[a] = corners[0][a] * (1.0 - v - w) + corners[1][a] * v + corners[2][a] * w;
		const double length = std::sqrt(dot(out, out));
		for (int a = 0; a < 3; ++a)
			out[a] = length > 1e-6 ? out[a] / length : corners[0][a];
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
			std::map<std::array<float, 16>, uint32_t> lookup;
			std::vector<float> &lm = builder.mesh.baked.uvs;
			std::vector<float> welded_lm;
			std::vector<uint32_t> remap(builder.mesh.vertices.size(), 0);
			for (size_t i = 0; i < builder.mesh.vertices.size(); ++i)
			{
				const pxwm::Vertex &v = builder.mesh.vertices[i];
				std::array<float, 16> key = {
					v.position[0], v.position[1], v.position[2],
					v.normal[0], v.normal[1], v.normal[2],
					v.uv[0], v.uv[1]
				};
				if (!lm.empty())
					std::copy_n(lm.begin() + i * 8, 8, key.begin() + 8);
				auto it = lookup.find(key);
				if (it != lookup.end())
				{
					remap[i] = it->second;
					continue;
				}
				uint32_t index = uint32_t(welded.size());
				welded.push_back(v);
				if (!lm.empty())
					welded_lm.insert(welded_lm.end(), lm.begin() + i * 8, lm.begin() + i * 8 + 8);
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
			lm.swap(welded_lm);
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

	// Lightmap of one BSP face, using the same luxel grid as pxrad and the
	// BSP30 renderer (CalcFaceExtents, R_LightmapCoords).
	struct FaceLight
	{
		bool lit = false;
		int width = 0;
		int height = 0;
		int styles = 0;
		double step = 16.0;
		double mins[2] = { 0, 0 };
		float vecs[2][4] = {};
		const byte *color = nullptr;
		const byte *deluxe = nullptr;
		const uint8_t *hdr = nullptr; // little-endian RGB16F
		float hdr_scale = 1.0f;
	};

	class LightmapBuilder
	{
	public:
		LightmapBuilder()
		{
			m_baked = g_lightdatasize > 0 && g_dlightdata != nullptr;
			std::vector<BspExtData::ChunkView> chunks;
			if (m_baked && !g_primextdata.empty()
				&& BspExtData::Parse(g_primextdata.data(), g_primextdata.size(), chunks))
			{
				for (const BspExtData::ChunkView &chunk : chunks)
					if (chunk.type == BspExtData::HdrLightmaps && BspExtData::ParseHdr(chunk, m_hdr)
						&& m_hdr.faceCount == uint32_t(g_numfaces))
						m_has_hdr = true;
			}
		}

		bool Baked() const { return m_baked; }

		FaceLight Describe(int face_index, const std::vector<std::array<double, 3>> &points) const
		{
			FaceLight out;
			const dface32_t &face = g_dfaces[face_index];
			if (!m_baked || face.lightofs < 0 || face.texinfo < 0 || face.texinfo >= g_numtexinfo)
				return out;
			const dtexinfo_t &tex = g_texinfo[face.texinfo];
			if (tex.flags & TEX_SPECIAL)
				return out;
			while (out.styles < MAXLIGHTMAPS && face.styles[out.styles] != 255)
				out.styles++;
			if (!out.styles)
				return out;
			LightMatrixFromTexMatrix(&tex, out.vecs);
			out.step = GetTextureStep(&tex);
			int size[2];
			for (int j = 0; j < 2; ++j)
			{
				double lo = 1e30, hi = -1e30;
				for (const auto &p : points)
				{
					// float like in the light compiler, the size has to match exactly
					const float val = float(p[0] * out.vecs[j][0] + p[1] * out.vecs[j][1] + p[2] * out.vecs[j][2] + out.vecs[j][3]);
					lo = std::min(lo, double(val));
					hi = std::max(hi, double(val));
				}
				out.mins[j] = std::floor(lo / out.step);
				size[j] = int(std::ceil(hi / out.step) - out.mins[j]) + 1;
			}
			out.width = size[0];
			out.height = size[1];
			const int64_t bytes = int64_t(out.width) * out.height * out.styles * 3;
			if (out.width <= 0 || out.height <= 0 || int64_t(face.lightofs) + bytes > g_lightdatasize)
				return out;
			out.color = g_dlightdata + face.lightofs;
			if (g_ddeluxdata && int64_t(face.lightofs) + bytes <= g_deluxdatasize)
				out.deluxe = g_ddeluxdata + face.lightofs;
			if (m_has_hdr)
			{
				const BspExtData::HdrFace hdr = m_hdr.Face(uint32_t(face_index));
				if (hdr.firstSample != BspExtData::NoSamples && hdr.width == uint32_t(out.width) && hdr.height == uint32_t(out.height))
				{
					out.hdr = m_hdr.samples + size_t(hdr.firstSample) * 6;
					out.hdr_scale = m_hdr.decodeScale;
				}
			}
			out.lit = true;
			return out;
		}

		struct Placement
		{
			uint32_t atlas = 0;
			int x[MAXLIGHTMAPS] = {};
			int y[MAXLIGHTMAPS] = {};
		};

		// All styles of a face share one atlas, the shader samples them together.
		Placement Place(uint64_t cell_id, const FaceLight &face)
		{
			std::vector<Atlas> &cell = m_cells[cell_id];
			Placement out;
			if (cell.empty() || !TryPlace(cell.back(), face, out))
			{
				Atlas atlas;
				atlas.width = std::max(kAtlasSize, face.width);
				atlas.max_height = std::max(kAtlasSize, face.height * face.styles);
				atlas.skyline.assign(size_t(atlas.width), 0);
				cell.push_back(std::move(atlas));
				TryPlace(cell.back(), face, out);
			}
			out.atlas = uint32_t(cell.size() - 1);
			Atlas &atlas = cell.back();
			for (int s = 0; s < face.styles; ++s)
				Copy(atlas, face, s, out.x[s], out.y[s]);
			return out;
		}

		void Coords(const FaceLight &face, const Placement &place, const double p[3], float uv[8]) const
		{
			for (int s = 0; s < MAXLIGHTMAPS; ++s)
			{
				uv[s * 2] = uv[s * 2 + 1] = 0.0f;
				if (s >= face.styles)
					continue;
				const int offset[2] = { place.x[s], place.y[s] };
				for (int j = 0; j < 2; ++j)
				{
					const double luxel = (p[0] * face.vecs[j][0] + p[1] * face.vecs[j][1] + p[2] * face.vecs[j][2]
						+ face.vecs[j][3]) / face.step - face.mins[j];
					uv[s * 2 + j] = float(luxel + offset[j] + 0.5); // scaled in Finish
				}
			}
		}

		// Writes the pages and converts luxel positions to normalized UVs.
		void Finish(pxwm::World &world)
		{
			for (pxwm::Mesh &mesh : world.meshes)
			{
				pxwm::BakedLighting &b = mesh.baked;
				if (b.page == pxwm::kNoLightmapPage)
					continue;
				const Atlas &atlas = m_cells[mesh.cell_id][b.page];
				for (size_t i = 0; i < b.uvs.size(); i += 2)
				{
					b.uvs[i] /= float(atlas.width);
					b.uvs[i + 1] /= float(atlas.height);
				}
				const uint32_t base = FirstPage(mesh.cell_id, b.page);
				b.page = base;
				b.deluxe_page = atlas.has_deluxe ? base + 1 : pxwm::kNoLightmapPage;
				b.hdr_page = atlas.has_hdr ? base + 1 + (atlas.has_deluxe ? 1 : 0) : pxwm::kNoLightmapPage;
			}
			for (auto &kv : m_cells)
			{
				uint32_t index = 0;
				for (Atlas &atlas : kv.second)
				{
					const size_t pixels = size_t(atlas.width) * atlas.height;
					atlas.color.resize(pixels * 3);
					AddPage(world, kv.first, index++, atlas, pxwm::kLightmapFormatLdrRgb8, std::move(atlas.color));
					if (atlas.has_deluxe)
					{
						atlas.deluxe.resize(pixels * 3);
						AddPage(world, kv.first, index++, atlas, pxwm::kLightmapFormatLdrRgb8, std::move(atlas.deluxe));
					}
					if (atlas.has_hdr)
					{
						atlas.hdr.resize(pixels * 6);
						AddPage(world, kv.first, index++, atlas, pxwm::kLightmapFormatHdrRgb16f, std::move(atlas.hdr));
					}
				}
			}
		}

	private:
		static constexpr int kAtlasSize = 1024;

		struct Atlas
		{
			int width = 0;
			int height = 0; // used rows
			int max_height = 0;
			bool has_deluxe = false;
			bool has_hdr = false;
			std::vector<int> skyline;
			std::vector<uint8_t> color, deluxe, hdr;
		};

		uint32_t FirstPage(uint64_t cell_id, uint32_t index) const
		{
			uint32_t page = 0;
			const std::vector<Atlas> &cell = m_cells.at(cell_id);
			for (uint32_t i = 0; i < index; ++i)
				page += 1 + (cell[i].has_deluxe ? 1 : 0) + (cell[i].has_hdr ? 1 : 0);
			return page;
		}

		static bool TryPlace(Atlas &atlas, const FaceLight &face, Placement &out)
		{
			const std::vector<int> saved = atlas.skyline;
			for (int s = 0; s < face.styles; ++s)
			{
				int best = atlas.max_height, best_x = -1;
				for (int x = 0; x + face.width <= atlas.width; ++x)
				{
					int top = 0, i = 0;
					for (; i < face.width && atlas.skyline[x + i] < best; ++i)
						top = std::max(top, atlas.skyline[x + i]);
					if (i == face.width)
					{
						best = top;
						best_x = x;
					}
					else x += i; // the blocking column rules out every start before it
				}
				if (best_x < 0 || best + face.height > atlas.max_height)
				{
					atlas.skyline = saved;
					return false;
				}
				std::fill_n(atlas.skyline.begin() + best_x, face.width, best + face.height);
				out.x[s] = best_x;
				out.y[s] = best;
			}
			return true;
		}

		static void Copy(Atlas &atlas, const FaceLight &face, int style, int x0, int y0)
		{
			atlas.height = std::max(atlas.height, y0 + face.height);
			const size_t pixels = size_t(atlas.width) * atlas.height;
			if (atlas.color.size() < pixels * 3) atlas.color.resize(pixels * 3, 0);
			if (face.deluxe)
			{
				atlas.has_deluxe = true;
				if (atlas.deluxe.size() < pixels * 3) atlas.deluxe.resize(pixels * 3, 128);
			}
			if (face.hdr)
			{
				atlas.has_hdr = true;
				if (atlas.hdr.size() < pixels * 6) atlas.hdr.resize(pixels * 6, 0);
			}
			const size_t block = size_t(face.width) * face.height * style;
			for (int y = 0; y < face.height; ++y)
			{
				const size_t src = block + size_t(y) * face.width;
				const size_t dst = size_t(y0 + y) * atlas.width + x0;
				std::memcpy(&atlas.color[dst * 3], face.color + src * 3, size_t(face.width) * 3);
				if (face.deluxe)
					std::memcpy(&atlas.deluxe[dst * 3], face.deluxe + src * 3, size_t(face.width) * 3);
				if (face.hdr)
				{
					for (int i = 0; i < face.width * 3; ++i)
					{
						const uint16_t half = BspExtData::Read16(face.hdr + src * 6 + i * 2);
						const uint16_t radiance = pxwm::EncodeLightmapHalf(pxwm::DecodeLightmapHalf(half) * face.hdr_scale);
						atlas.hdr[dst * 6 + i * 2] = uint8_t(radiance & 0xff);
						atlas.hdr[dst * 6 + i * 2 + 1] = uint8_t(radiance >> 8);
					}
				}
			}
		}

		static void AddPage(pxwm::World &world, uint64_t cell_id, uint32_t index, const Atlas &atlas,
			uint32_t format, std::vector<uint8_t> data)
		{
			pxwm::LightmapPage page;
			page.cell_id = cell_id;
			page.local_index = index;
			page.width = uint32_t(atlas.width);
			page.height = uint32_t(atlas.height);
			page.format = format;
			page.data = std::move(data);
			world.lightmap_pages.push_back(std::move(page));
		}

		bool m_baked = false;
		bool m_has_hdr = false;
		BspExtData::HdrView m_hdr = {};
		std::map<uint64_t, std::vector<Atlas>> m_cells;
	};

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
		// Render meshes are split by lightmap atlas and lightstyles, too: both are
		// per-draw state. Collision only depends on cell, owner and material.
		using MeshKey = std::tuple<uint64_t, uint64_t, uint32_t, uint32_t, std::array<uint16_t, MAXLIGHTMAPS>>;
		using CollisionKey = std::tuple<uint64_t, uint64_t, uint32_t>;
		std::map<MeshKey, CellBuilder> builders;
		std::map<CollisionKey, CellBuilder> collision_builders;
		LightmapBuilder lightmaps;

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
			const double tri[3][3], const double normals[3][3], const dface32_t &face, const FaceLight &light,
			const LightmapBuilder::Placement *place)
		{
			std::array<uint16_t, MAXLIGHTMAPS> styles;
			for (int i = 0; i < MAXLIGHTMAPS; ++i) // last slot first, it is the major sort key
				styles[i] = lightmaps.Baked() ? face.styles[MAXLIGHTMAPS - 1 - i] : pxwm::kNoLightStyle;
			CellBuilder &builder = builders[{ cid, owner_id, material_id, place ? place->atlas : pxwm::kNoLightmapPage, styles }];
			CellBuilder &solid = collision_builders[{ cid, owner_id, material_id }];
			pxwm::BakedLighting &baked = builder.mesh.baked;
			if (lightmaps.Baked())
			{
				baked.present = true;
				if (place) baked.page = place->atlas; // page numbers are assigned in Finish
				std::memcpy(baked.styles, face.styles, sizeof(baked.styles));
			}
			if (builder.mesh.submeshes.empty())
			{
				builder.mesh.cell_id = cid;
				builder.mesh.owner_id = owner_id;
				solid.collision.cell_id = cid;
				solid.collision.owner_id = owner_id;
				solid.collision.kind = pxwm::kCollisionTriangleMesh;
				solid.collision.content_flags = 0;
				solid.collision.material_id = material_id;
			}
			const uint32_t base = uint32_t(builder.mesh.vertices.size());
			const uint32_t solid_base = uint32_t(solid.collision.vertices.size() / 3);
			for (int i = 0; i < 3; ++i)
			{
				pxwm::Vertex v;
				float local[3];
				for (int a = 0; a < 3; ++a)
				{
					local[a] = float(tri[i][a] - double(origin[a]));
					v.position[a] = local[a];
				}
				v.normal[0] = float(normals[i][0]);
				v.normal[1] = float(normals[i][1]);
				v.normal[2] = float(normals[i][2]);
				TextureCoords(face.texinfo, tri[i], v.uv);
				builder.mesh.vertices.push_back(v);
				if (place)
				{
					float uv[8];
					lightmaps.Coords(light, *place, tri[i], uv);
					baked.uvs.insert(baked.uvs.end(), uv, uv + 8);
				}
				solid.collision.vertices.push_back(local[0]);
				solid.collision.vertices.push_back(local[1]);
				solid.collision.vertices.push_back(local[2]);
			}
			builder.mesh.indices.push_back(base);
			builder.mesh.indices.push_back(base + 1);
			builder.mesh.indices.push_back(base + 2);
			// GoldSrc face edge order is clockwise when viewed from the front;
			// flip collision triangles so PhysX/trace normals point outward.
			solid.collision.indices.push_back(solid_base);
			solid.collision.indices.push_back(solid_base + 2);
			solid.collision.indices.push_back(solid_base + 1);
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
		std::set<uint32_t> collision_is_liquid;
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

		// Brush entities move as a whole, so they are not cut at the cell borders.
		// The cell of their center only provides the origin of the vertices.
		std::map<uint64_t, std::array<int32_t, 3>> owner_cell;
		for (const auto &kv : submodel_owner)
		{
			const dmodel_t &bm = g_dmodels[kv.first];
			double center[3];
			for (int a = 0; a < 3; ++a)
				center[a] = (double(bm.mins[a]) + double(bm.maxs[a])) * 0.5;
			std::array<int32_t, 3> index = {};
			if (grid.IndexForPoint(center, index.data()))
				owner_cell[kv.second] = index;
		}

		const SmoothNormals smooth_normals;
		for (int fi = 0; fi < g_numfaces; ++fi)
		{
			const dface32_t &face = g_dfaces[fi];
			const uint64_t owner_id = (fi < int(face_owner.size())) ? face_owner[fi] : 0;
			std::vector<std::array<double, 3>> points;
			if (!FaceVertices(face, points))
				continue;
			std::string texture;
			TextureName(face.texinfo, texture);
			const uint32_t material_id = materialForTexture(texture);
			if (IsLiquidTexture(texture))
				collision_is_liquid.insert(material_id);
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
			// mirrors and screens are grouped by their plane
			const bool keep_flat = IsLiquidTexture(texture) || IsPlanarTexture(texture);
			std::vector<std::array<double, 3>> normals(points.size());
			for (size_t i = 0; i < points.size(); ++i)
				smooth_normals.Get(keep_flat ? -1 : face.firstedge + int(i), normal, normals[i].data());
			for (const auto &n : normals)
				stats.smooth_vertices += n[0] != normal[0] || n[1] != normal[1] || n[2] != normal[2];
			stats.faces++;
			const FaceLight light = lightmaps.Describe(fi, points);
			std::map<uint64_t, LightmapBuilder::Placement> placements; // per cell
			for (size_t i = 1; i + 1 < points.size(); ++i)
			{
				Tri tri = { { { points[0][0], points[0][1], points[0][2] },
					{ points[i][0], points[i][1], points[i][2] },
					{ points[i + 1][0], points[i + 1][1], points[i + 1][2] } } };
				double corners[3][3];
				const size_t corner_index[3] = { 0, i, i + 1 };
				for (int v = 0; v < 3; ++v)
					std::copy_n(normals[corner_index[v]].data(), 3, corners[v]);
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
				const auto anchor = owner_id ? owner_cell.find(owner_id) : owner_cell.end();
				if (anchor != owner_cell.end())
				{
					for (int a = 0; a < 3; ++a)
						min_idx[a] = max_idx[a] = anchor->second[a];
				}
				for (int32_t gx = min_idx[0]; gx <= max_idx[0]; ++gx)
				for (int32_t gy = min_idx[1]; gy <= max_idx[1]; ++gy)
				for (int32_t gz = min_idx[2]; gz <= max_idx[2]; ++gz)
				{
					uint64_t cid = 0;
					int64_t origin[3] = {};
					if (!grid.IdForIndex(gx, gy, gz, cid) || !grid.OriginForIndex(gx, gy, gz, origin))
						continue;
					std::vector<std::array<std::array<double, 3>, 3>> clipped;
					if (anchor != owner_cell.end())
						clipped.push_back({ { { tri.p[0][0], tri.p[0][1], tri.p[0][2] },
							{ tri.p[1][0], tri.p[1][1], tri.p[1][2] },
							{ tri.p[2][0], tri.p[2][1], tri.p[2][2] } } });
					else if (!pxwm::ClipTriangleToCell(tri.p, grid, gx, gy, gz, clipped, 1e-4))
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
						const LightmapBuilder::Placement *place = nullptr;
						if (light.lit)
						{
							auto it = placements.find(cid);
							if (it == placements.end())
								it = placements.emplace(cid, lightmaps.Place(cid, light)).first;
							place = &it->second;
						}
						double out_normals[3][3];
						for (int v = 0; v < 3; ++v)
							InterpolateNormal(tri, corners, out.p[v], out_normals[v]);
						appendTri(cid, owner_id, origin, material_id, out.p, out_normals, face, light, place);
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
					// uncut entities can reach into the neighbors
					const float local = std::min(std::max(v.position[a], 0.0f), float(kDefaultCellSize));
					cell.local_min[a] = std::min(cell.local_min[a], local);
					cell.local_max[a] = std::max(cell.local_max[a], local);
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
		}
		for (auto &kv : collision_builders)
		{
			// liquids are volumes, not solid surfaces
			if (collision_is_liquid.count(std::get<2>(kv.first)))
				continue;
			OptimizeCellBuilder(kv.second, stats);
			world.collision_shapes.push_back(std::move(kv.second.collision));
		}
		lightmaps.Finish(world);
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

namespace
{
	// Store the BSP clipping hulls so the engine can run exactly the same hull
	// traces as for the BSP30 build of a map. The direct pxcsg backend has no
	// BSP tree; its maps keep the triangle collision path.
	void ExportClipHulls(pxwm::World &world)
	{
		pxwm::ClipHulls &hulls = world.clip_hulls;
		hulls = pxwm::ClipHulls();
		if (g_nummodels <= 0 || g_numnodes <= 0 || g_numclipnodes <= 0 || g_numplanes <= 0)
			return;

		hulls.planes.resize(g_numplanes);
		for (int i = 0; i < g_numplanes; ++i)
		{
			for (int a = 0; a < 3; ++a)
				hulls.planes[i].normal[a] = g_dplanes[i].normal[a];
			hulls.planes[i].dist = g_dplanes[i].dist;
			hulls.planes[i].type = g_dplanes[i].type;
		}

		// hull 0 is the draw tree with leafs replaced by their contents,
		// followed by the clipnodes of the expanded hulls
		hulls.nodes.resize(size_t(g_numnodes) + size_t(g_numclipnodes));
		for (int i = 0; i < g_numnodes; ++i)
		{
			pxwm::ClipNode &node = hulls.nodes[i];
			node.plane = g_dnodes[i].planenum;
			for (int c = 0; c < 2; ++c)
			{
				const int child = g_dnodes[i].children[c];
				node.children[c] = child >= 0 ? child : g_dleafs[-1 - child].contents;
			}
		}
		for (int i = 0; i < g_numclipnodes; ++i)
		{
			pxwm::ClipNode &node = hulls.nodes[size_t(g_numnodes) + i];
			node.plane = g_dclipnodes32[i].planenum;
			for (int c = 0; c < 2; ++c)
			{
				const int child = g_dclipnodes32[i].children[c];
				node.children[c] = child >= 0 ? child + g_numnodes : child;
			}
		}

		hulls.models.resize(g_nummodels);
		for (int i = 0; i < g_nummodels; ++i)
		{
			const dmodel_t &bm = g_dmodels[i];
			pxwm::ClipModel &model = hulls.models[i];
			for (int a = 0; a < 3; ++a)
			{
				if (bm.mins[a] > bm.maxs[a])
					continue; // empty bounds
				model.mins[a] = bm.mins[a];
				model.maxs[a] = bm.maxs[a];
			}
			for (int h = 0; h < 4; ++h)
			{
				const int count = h ? g_numclipnodes : g_numnodes;
				const int head = bm.headnode[h];
				if (head >= count)
					model.headnode[h] = CONTENTS_EMPTY; // empty hull
				else
					model.headnode[h] = (head >= 0 && h) ? head + g_numnodes : head;
			}
			for (int f = bm.firstface; f < bm.firstface + bm.numfaces && f < g_numfaces; ++f)
			{
				std::string name;
				if (!TextureName(g_dfaces[f].texinfo, name))
					continue;
				if (IsLiquidTexture(name))
					model.flags |= pxwm::kClipModelLiquid;
				if (!Q_strnicmp(name.c_str(), "scroll", 6))
					model.flags |= pxwm::kClipModelConveyor;
				if (name[0] == '{')
				{
					model.flags |= pxwm::kClipModelTransparent;
					if (!Q_strnicmp(name.c_str(), "{scroll", 7))
						model.flags |= pxwm::kClipModelConveyor;
				}
			}
		}
	}
}

namespace
{
	const uint8_t *LeafVisibility(int leaf, std::vector<byte> &row)
	{
		row.assign((size_t(g_numvisleafs) + 7) / 8 + 1, 0xff);
		if (leaf > 0 && leaf <= g_numvisleafs && g_dleafs[leaf].visofs >= 0 && g_dleafs[leaf].visofs < g_visdatasize)
			DecompressVis(&g_dvisdata[g_dleafs[leaf].visofs], row.data());
		return row.data();
	}

	// A cell sees another one when any leaf inside of it sees a leaf of the other.
	void ExportVisibility(pxwm::World &world)
	{
		if (g_visdatasize <= 0 || g_numvisleafs <= 0)
			return;
		pxwm::CellGrid grid;
		grid.cell_size = world.info.cell_size;
		for (int a = 0; a < 3; ++a) grid.origin[a] = world.info.grid_origin[a];
		std::map<uint64_t, std::set<uint64_t>> visible;
		for (const pxwm::Cell &cell : world.cells)
			visible[cell.id].insert(cell.id);
		std::vector<std::vector<uint64_t>> leaf_cells(size_t(g_numvisleafs) + 1);
		for (int i = 1; i <= g_numvisleafs; ++i)
		{
			double mins[3], maxs[3];
			int32_t lo[3], hi[3];
			for (int a = 0; a < 3; ++a)
			{
				mins[a] = double(g_dleafs[i].mins[a]) - 1.0;
				maxs[a] = double(g_dleafs[i].maxs[a]) + 1.0;
			}
			if (!grid.IndexForPoint(mins, lo) || !grid.IndexForPoint(maxs, hi))
				continue;
			for (int32_t x = lo[0]; x <= hi[0]; ++x)
			for (int32_t y = lo[1]; y <= hi[1]; ++y)
			for (int32_t z = lo[2]; z <= hi[2]; ++z)
			{
				uint64_t cid = 0;
				if (grid.IdForIndex(x, y, z, cid) && visible.count(cid))
					leaf_cells[i].push_back(cid);
			}
		}
		std::vector<byte> row;
		for (int i = 1; i <= g_numvisleafs; ++i)
		{
			if (leaf_cells[i].empty())
				continue;
			const uint8_t *pvs = LeafVisibility(i, row);
			std::set<uint64_t> seen;
			for (int j = 1; j <= g_numvisleafs; ++j)
				if (pvs[(j - 1) >> 3] & (1 << ((j - 1) & 7)))
					seen.insert(leaf_cells[j].begin(), leaf_cells[j].end());
			for (uint64_t cid : leaf_cells[i])
				visible[cid].insert(seen.begin(), seen.end());
		}
		for (const auto &kv : visible)
		{
			pxwm::CellVisibility cv;
			cv.cell_id = kv.first;
			cv.visible_cells.assign(kv.second.begin(), kv.second.end());
			world.visibility.push_back(std::move(cv));
		}
	}

	void ExportModelLighting(pxwm::World &world)
	{
		std::map<int, std::vector<const dleafsample32_t *>> leafs;
		for (int i = 0; i < g_numleaflights; ++i)
			if (g_dleaflights[i].leafnum >= 0 && g_dleaflights[i].leafnum < g_numleafs)
				leafs[g_dleaflights[i].leafnum].push_back(&g_dleaflights[i]);
		for (const auto &kv : leafs)
		{
			pxwm::AmbientGroup group;
			for (int a = 0; a < 3; ++a)
			{
				group.mins[a] = float(g_dleafs[kv.first].mins[a]);
				group.maxs[a] = float(g_dleafs[kv.first].maxs[a]);
			}
			group.first_probe = uint32_t(world.ambient_probes.size());
			group.probe_count = uint32_t(kv.second.size());
			for (const dleafsample32_t *sample : kv.second)
			{
				pxwm::AmbientProbe probe;
				for (int a = 0; a < 3; ++a) probe.origin[a] = float(sample->origin[a]);
				std::memcpy(probe.color, sample->ambient.color, sizeof(probe.color));
				world.ambient_probes.push_back(probe);
			}
			world.ambient_groups.push_back(group);
		}

		std::map<std::string, pxwm::Material *> materials;
		for (pxwm::Material &mat : world.materials) materials[mat.name] = &mat;
		for (int i = 0; i < g_numworldlights; ++i)
		{
			const dworldlight32_t &in = g_dworldlights[i];
			if (in.emittype > emit_skylight)
				continue;
			pxwm::LightSource light;
			light.emit_type = in.emittype;
			light.style = in.style;
			light.falloff = in.falloff;
			light.submodel = in.modelnumber;
			for (int a = 0; a < 3; ++a)
			{
				light.origin[a] = float(in.origin[a]);
				light.intensity[a] = in.intensity[a];
				light.normal[a] = in.normal[a];
			}
			light.stopdot = in.stopdot;
			light.stopdot2 = in.stopdot2;
			light.fade = in.fade;
			light.radius = in.radius;
			world.light_sources.push_back(light);

			std::string texture;
			if (in.emittype == emit_surface && in.facenum < g_numfaces && TextureName(g_dfaces[in.facenum].texinfo, texture)
				&& (in.intensity[0] || in.intensity[1] || in.intensity[2]) && materials.count(texture))
				materials[texture]->flags |= pxwm::kMaterialFullbright;
		}
	}

	// Source faces for surface lookups, sorted by the draw node they lie on.
	// light at the vertices of env_static, the entities refer to it with "vlight_cache"
	void ExportStaticModelLight(pxwm::World &world)
	{
		if (g_vlightdatasize <= 0 || !g_dvlightdata)
			return;
		world.model_light.push_back({ pxwm::kModelLightVlit, std::vector<uint8_t>(g_dvlightdata, g_dvlightdata + g_vlightdatasize) });

		std::vector<BspExtData::ChunkView> chunks;
		if (g_primextdata.empty() || !BspExtData::Parse(g_primextdata.data(), g_primextdata.size(), chunks))
			return;
		for (const BspExtData::ChunkView &chunk : chunks)
			if (chunk.type == HdrVertexLighting::Chunk && chunk.version == HdrVertexLighting::Version)
				world.model_light.push_back({ pxwm::kModelLightHvlt, std::vector<uint8_t>(chunk.data, chunk.data + chunk.size) });
	}

	void ExportSurfaceFaces(pxwm::World &world)
	{
		pxwm::SurfaceFaces &out = world.surface_faces;
		out = pxwm::SurfaceFaces();
		if (world.clip_hulls.models.empty() || !g_dtexdata)
			return;
		const dmiptexlump_t *lump = reinterpret_cast<const dmiptexlump_t *>(g_dtexdata);
		std::map<int, uint32_t> textures;
		std::vector<std::array<double, 3>> points;
		for (int n = 0; n < g_numnodes; ++n)
		{
			const int first = int(g_dnodes[n].firstface);
			for (int f = first; f < first + int(g_dnodes[n].numfaces) && f < g_numfaces; ++f)
			{
				std::string name;
				if (!TextureName(g_dfaces[f].texinfo, name) || !FaceVertices(g_dfaces[f], points))
					continue;
				const int miptex = g_texinfo[g_dfaces[f].texinfo].miptex;
				const auto added = textures.emplace(miptex, uint32_t(out.textures.size()));
				if (added.second)
				{
					const miptex_t *mip = reinterpret_cast<const miptex_t *>(g_dtexdata + lump->dataofs[miptex]);
					pxwm::SurfaceTexture tex;
					tex.name = name;
					tex.width = mip->width;
					tex.height = mip->height;
					out.textures.push_back(tex);
				}
				pxwm::SurfaceFace face;
				face.node = uint32_t(n);
				face.texture = added.first->second;
				face.first_vertex = uint32_t(out.vertices.size() / 3);
				face.vertex_count = uint32_t(points.size());
				out.faces.push_back(face);
				for (const auto &p : points)
					for (int a = 0; a < 3; ++a) out.vertices.push_back(float(p[a]));
			}
		}
	}

	// Textures compiled into the map have no WAD to load them from.
	void ExportTextures(pxwm::World &world)
	{
		if (g_texdatasize < int(sizeof(int32_t)) || !g_dtexdata)
			return;
		const dmiptexlump_t *lump = reinterpret_cast<const dmiptexlump_t *>(g_dtexdata);
		std::set<std::string> seen;
		for (int i = 0; i < lump->nummiptex; ++i)
		{
			const int64_t ofs = lump->dataofs[i];
			if (ofs < 0 || ofs + int64_t(sizeof(miptex_t)) > g_texdatasize)
				continue;
			const miptex_t *mip = reinterpret_cast<const miptex_t *>(g_dtexdata + ofs);
			const int64_t pixels = int64_t(mip->width) * mip->height;
			const int64_t size = int64_t(mip->offsets[0]) + pixels + pixels / 4 + pixels / 16 + pixels / 64 + 2 + 768;
			if (!mip->offsets[0] || pixels <= 0 || ofs + size > g_texdatasize || !mip->name[0])
				continue;
			pxwm::EmbeddedTexture tex;
			tex.name = mip->name;
			if (!seen.insert(tex.name).second)
				continue;
			tex.miptex.assign(g_dtexdata + ofs, g_dtexdata + ofs + size);
			world.textures.push_back(std::move(tex));
		}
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
	ExportClipHulls(world);
	ExportVisibility(world);
	ExportModelLighting(world);
	ExportStaticModelLight(world);
	ExportSurfaceFaces(world);
	ExportTextures(world);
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
	Msg("PXWM: wrote %s (faces=%d source_tris=%d clipped_tris=%d cells=%d materials=%d assets=%d entities=%d patches=%d lights=%d smooth_vertices=%d welded_render=%d welded_collision=%d duplicate_collision_tris=%d lightmap_pages=%zu ambient_probes=%zu light_sources=%zu textures=%zu vis_cells=%zu)\n",
		output.c_str(), stats.faces, stats.source_tris, stats.clipped_tris,
		stats.cells, stats.materials, stats.assets, stats.entities, stats.patches, stats.lights,
		stats.smooth_vertices, stats.welded_render_vertices, stats.welded_collision_vertices, stats.duplicate_collision_tris,
		world.lightmap_pages.size(), world.ambient_probes.size(), world.light_sources.size(),
		world.textures.size(), world.visibility.size());
	error.clear();
	return true;
}
