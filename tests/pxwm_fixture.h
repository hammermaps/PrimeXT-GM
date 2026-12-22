/*
 * Shared PXWM test fixture builder (Phase 2 runtime/format tests).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "worldformat/pxwm.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace pxwm_test_fixture
{
	inline void AddTriangleGeometry(const pxwm::CellGrid &grid, pxwm::World &world,
		int32_t gx, int32_t gy, int32_t gz,
		const std::vector<std::array<std::array<double, 3>, 3>> &world_tris,
		uint32_t material, uint64_t cell_id)
	{
		pxwm::Mesh mesh;
		mesh.cell_id = cell_id;
		mesh.owner_id = 0;
		pxwm::CollisionShape shape;
		shape.cell_id = cell_id;
		shape.owner_id = 0;
		shape.kind = pxwm::kCollisionTriangleMesh;
		shape.content_flags = 1;
		shape.material_id = material;
		int64_t origin[3] = {};
		if (!grid.OriginForIndex(gx, gy, gz, origin))
			return;
		for (const auto &tri : world_tris)
		{
			uint32_t base = uint32_t(mesh.vertices.size());
			for (int i = 0; i < 3; ++i)
			{
				pxwm::Vertex v;
				for (int a = 0; a < 3; ++a)
				{
					const double local = tri[i][a] - double(origin[a]);
					v.position[a] = float(local);
					shape.vertices.push_back(float(local));
				}
				v.normal[0] = 0; v.normal[1] = 0; v.normal[2] = 1;
				v.uv[0] = float(tri[i][0] / 256.0);
				v.uv[1] = float(tri[i][1] / 256.0);
				mesh.vertices.push_back(v);
			}
			mesh.indices.push_back(base);
			mesh.indices.push_back(base + 1);
			mesh.indices.push_back(base + 2);
			shape.indices.push_back(base);
			shape.indices.push_back(base + 1);
			shape.indices.push_back(base + 2);
		}
		if (!mesh.vertices.empty())
		{
			pxwm::Submesh sm;
			sm.material_id = material;
			sm.first_index = 0;
			sm.index_count = uint32_t(mesh.indices.size());
			for (int a = 0; a < 3; ++a)
			{
				sm.bounds_min[a] = 1e30f;
				sm.bounds_max[a] = -1e30f;
			}
			for (const pxwm::Vertex &v : mesh.vertices)
			{
				for (int a = 0; a < 3; ++a)
				{
					sm.bounds_min[a] = std::min(sm.bounds_min[a], v.position[a]);
					sm.bounds_max[a] = std::max(sm.bounds_max[a], v.position[a]);
				}
			}
			mesh.submeshes.push_back(sm);
			world.meshes.push_back(mesh);
			world.collision_shapes.push_back(shape);
		}
	}

	inline pxwm::World MakeWorld()
	{
		pxwm::World w;
		w.info.cell_size = 4096;
		w.info.grid_origin[0] = w.info.grid_origin[1] = w.info.grid_origin[2] = 0;
		w.info.world_min[0] = 0; w.info.world_min[1] = 0; w.info.world_min[2] = 0;
		w.info.world_max[0] = 8192; w.info.world_max[1] = 4096; w.info.world_max[2] = 4096;
		pxwm::CellGrid grid;
		grid.cell_size = w.info.cell_size;
		grid.origin[0] = grid.origin[1] = grid.origin[2] = 0;

		uint64_t left_id = 0, right_id = 0;
		grid.IdForIndex(0, 0, 0, left_id);
		grid.IdForIndex(1, 0, 0, right_id);
		pxwm::Cell left, right;
		left.id = left_id;
		right.id = right_id;
		int64_t left_origin[3] = {}, right_origin[3] = {};
		grid.OriginForIndex(0, 0, 0, left_origin);
		grid.OriginForIndex(1, 0, 0, right_origin);
		for (int a = 0; a < 3; ++a)
		{
			left.origin[a] = left_origin[a];
			right.origin[a] = right_origin[a];
			left.local_min[a] = 0;
			left.local_max[a] = 4096;
			right.local_min[a] = 0;
			right.local_max[a] = 4096;
		}
		left.neighbors.push_back(right_id);
		right.neighbors.push_back(left_id);
		w.cells.push_back(left);
		w.cells.push_back(right);

		pxwm::Material concrete;
		concrete.id = 1;
		concrete.name = "CONCRETE";
		concrete.base_texture = "dev_concrete";
		concrete.shader = 1;
		concrete.flags = 24;
		concrete.surface_flags = 0;
		w.materials.push_back(concrete);
		pxwm::Material accent = concrete;
		accent.id = 2;
		accent.name = "ACCENT";
		accent.base_texture = "dev_accent";
		accent.flags = 8;
		w.materials.push_back(accent);

		pxwm::Entity light;
		light.id = 100;
		light.classname = "light";
		light.origin[0] = 4608; light.origin[1] = 2048; light.origin[2] = 512;
		light.cell_id = right_id;
		light.keyvalues.emplace_back("_light", "255 220 180");
		light.keyvalues.emplace_back("radius", "512");
		light.keyvalues.emplace_back("intensity", "2.0");
		w.entities.push_back(light);

		// Floor quad crossing the x=4096 cell boundary.
		const double floor_quad[4][3] = {
			{ 3072, 1024, 0 },
			{ 5120, 1024, 0 },
			{ 5120, 3072, 0 },
			{ 3072, 3072, 0 },
		};
		const double floor_tris[2][3][3] = {
			{ { floor_quad[0][0], floor_quad[0][1], floor_quad[0][2] },
			  { floor_quad[1][0], floor_quad[1][1], floor_quad[1][2] },
			  { floor_quad[2][0], floor_quad[2][1], floor_quad[2][2] } },
			{ { floor_quad[0][0], floor_quad[0][1], floor_quad[0][2] },
			  { floor_quad[2][0], floor_quad[2][1], floor_quad[2][2] },
			  { floor_quad[3][0], floor_quad[3][1], floor_quad[3][2] } },
		};
		std::vector<std::array<std::array<double, 3>, 3>> clipped_left, clipped_right;
		for (int i = 0; i < 2; ++i)
		{
			std::vector<std::array<std::array<double, 3>, 3>> part;
			pxwm::ClipTriangleToCell(floor_tris[i], grid, 0, 0, 0, part);
			for (const auto &tri : part) clipped_left.push_back(tri);
			pxwm::ClipTriangleToCell(floor_tris[i], grid, 1, 0, 0, part);
			for (const auto &tri : part) clipped_right.push_back(tri);
		}
		AddTriangleGeometry(grid, w, 0, 0, 0, clipped_left, 1, left_id);
		AddTriangleGeometry(grid, w, 1, 0, 0, clipped_right, 1, right_id);

		// Curved wall as a 4x4 Bezier patch anchored to the right cell.
		pxwm::Patch patch;
		patch.cell_id = right_id;
		patch.owner_id = 0;
		patch.kind = 1;
		patch.u_count = 4;
		patch.v_count = 4;
		patch.material_id = 2;
		patch.tolerance = 2.0f;
		patch.has_control_uvs = true;
		for (int j = 0; j < 4; ++j)
		{
			for (int i = 0; i < 4; ++i)
			{
				const double u = double(i) / 3.0;
				const double v = double(j) / 3.0;
				const double x = 4608.0 + 120.0 * std::sin((u - 0.5) * 2.0) * (0.35 + 0.65 * v);
				const double y = 512.0 + u * 1024.0;
				const double z = 128.0 + v * 256.0;
				patch.control_points.push_back(x);
				patch.control_points.push_back(y);
				patch.control_points.push_back(z);
				patch.control_uvs.push_back(float(u * 2.0));
				patch.control_uvs.push_back(float(v * 2.0));
			}
		}
		std::vector<pxwm::Vertex> patch_verts;
		std::vector<uint32_t> patch_indices;
		std::string error;
		pxwm::TessellateBezierPatch(patch, patch_verts, patch_indices, error);
		pxwm::Mesh patch_mesh;
		patch_mesh.cell_id = right_id;
		patch_mesh.owner_id = 0;
		pxwm::CollisionShape patch_col;
		patch_col.cell_id = right_id;
		patch_col.owner_id = 0;
		patch_col.kind = pxwm::kCollisionTriangleMesh;
		patch_col.content_flags = 1;
		patch_col.material_id = 2;
		for (const pxwm::Vertex &pv : patch_verts)
		{
			pxwm::Vertex v = pv;
			v.position[0] -= float(right_origin[0]);
			v.position[1] -= float(right_origin[1]);
			v.position[2] -= float(right_origin[2]);
			patch_mesh.vertices.push_back(v);
			patch_col.vertices.push_back(v.position[0]);
			patch_col.vertices.push_back(v.position[1]);
			patch_col.vertices.push_back(v.position[2]);
		}
		patch_mesh.indices = patch_indices;
		patch_col.indices = patch_indices;
		pxwm::Submesh psm;
		psm.material_id = 2;
		psm.first_index = 0;
		psm.index_count = uint32_t(patch_indices.size());
		for (int a = 0; a < 3; ++a)
		{
			psm.bounds_min[a] = 1e30f;
			psm.bounds_max[a] = -1e30f;
		}
		for (const pxwm::Vertex &v : patch_mesh.vertices)
		{
			for (int a = 0; a < 3; ++a)
			{
				psm.bounds_min[a] = std::min(psm.bounds_min[a], v.position[a]);
				psm.bounds_max[a] = std::max(psm.bounds_max[a], v.position[a]);
			}
		}
		patch_mesh.submeshes.push_back(psm);
		w.meshes.push_back(patch_mesh);
		w.patches.push_back(patch);
		w.collision_shapes.push_back(patch_col);

		pxwm::Light world_light;
		world_light.id = 200;
		world_light.type = 0;
		world_light.origin[0] = 4608; world_light.origin[1] = 2048; world_light.origin[2] = 1024;
		world_light.color[0] = 1.0f; world_light.color[1] = 0.9f; world_light.color[2] = 0.8f;
		world_light.intensity = 1.5f;
		world_light.radius = 800.0f;
		world_light.cell_id = right_id;
		w.lights.push_back(world_light);

		pxwm::RawChunk unknown;
		unknown.info.type = pxwm::FourCC('T', 'E', 'S', 'T');
		unknown.info.flags = 0;
		unknown.info.version_major = 1;
		unknown.info.version_minor = 0;
		unknown.info.cell_id = pxwm::kGlobalCellId;
		unknown.payload = { 1, 2, 3, 4, 5 };
		w.unknown_chunks.push_back(unknown);
		return w;
	}
}
