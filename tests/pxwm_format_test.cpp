/*
 * PXWM format prototype regression test (Phase 2).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Build/run:
 *   g++ -std=c++17 -Icommon -Iexternal/vcpkg/installed/x64-linux/include \
 *       tests/pxwm_format_test.cpp common/worldformat/pxwm.cpp \
 *       external/vcpkg/installed/x64-linux/lib/liblz4.a -o pxwm_format_test
 *   ./pxwm_format_test [fixture-output.pxwm]
 */
#include "worldformat/pxwm.h"

#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
	int g_failures = 0;

	void Check(bool condition, const char *expr, int line)
	{
		if (!condition)
		{
			++g_failures;
			std::fprintf(stderr, "FAIL line %d: %s\n", line, expr);
		}
	}

#define CHECK(x) Check((x), #x, __LINE__)

	bool Near(double a, double b, double eps = 1e-3)
	{
		return std::fabs(a - b) <= eps;
	}

	uint64_t CellId(const pxwm::CellGrid &grid, int32_t x, int32_t y, int32_t z)
	{
		uint64_t id = 0;
		CHECK(grid.IdForIndex(x, y, z, id));
		return id;
	}

	void AddTriangleGeometry(const pxwm::CellGrid &grid, pxwm::World &world, pxwm::Cell &cell,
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
		CHECK(grid.OriginForIndex(gx, gy, gz, origin));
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
		(void)cell;
	}

	pxwm::World MakeFixture()
	{
		pxwm::World w;
		w.info.cell_size = 4096;
		w.info.grid_origin[0] = w.info.grid_origin[1] = w.info.grid_origin[2] = 0;
		w.info.world_min[0] = 0; w.info.world_min[1] = 0; w.info.world_min[2] = 0;
		w.info.world_max[0] = 8192; w.info.world_max[1] = 4096; w.info.world_max[2] = 4096;
		pxwm::CellGrid grid;
		grid.cell_size = w.info.cell_size;
		grid.origin[0] = grid.origin[1] = grid.origin[2] = 0;

		const uint64_t left_id = CellId(grid, 0, 0, 0);
		const uint64_t right_id = CellId(grid, 1, 0, 0);
		pxwm::Cell left, right;
		left.id = left_id;
		right.id = right_id;
		int64_t left_origin[3] = {}, right_origin[3] = {};
		CHECK(grid.OriginForIndex(0, 0, 0, left_origin));
		CHECK(grid.OriginForIndex(1, 0, 0, right_origin));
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
			CHECK(pxwm::ClipTriangleToCell(floor_tris[i], grid, 0, 0, 0, part));
			for (const auto &tri : part) clipped_left.push_back(tri);
			CHECK(pxwm::ClipTriangleToCell(floor_tris[i], grid, 1, 0, 0, part));
			for (const auto &tri : part) clipped_right.push_back(tri);
		}
		CHECK(!clipped_left.empty());
		CHECK(!clipped_right.empty());
		for (const auto &tri : clipped_left)
			for (int i = 0; i < 3; ++i)
				CHECK(tri[i][0] <= 4096.001 && tri[i][0] >= -0.001);
		for (const auto &tri : clipped_right)
			for (int i = 0; i < 3; ++i)
				CHECK(tri[i][0] >= 4096.0 - 0.001 && tri[i][0] <= 8192.001);
		AddTriangleGeometry(grid, w, left, 0, 0, 0, clipped_left, 1, left_id);
		AddTriangleGeometry(grid, w, right, 1, 0, 0, clipped_right, 1, right_id);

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
		CHECK(pxwm::TessellateBezierPatch(patch, patch_verts, patch_indices, error));
		CHECK(patch_verts.size() > 100);
		CHECK(patch_indices.size() > 100 && patch_indices.size() % 3 == 0);
		pxwm::Mesh patch_mesh;
		patch_mesh.cell_id = right_id;
		patch_mesh.owner_id = 0;
		for (const pxwm::Vertex &pv : patch_verts)
		{
			pxwm::Vertex v = pv;
			v.position[0] -= float(right_origin[0]);
			v.position[1] -= float(right_origin[1]);
			v.position[2] -= float(right_origin[2]);
			patch_mesh.vertices.push_back(v);
		}
		patch_mesh.indices = patch_indices;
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

	void TestRoundTrip()
	{
		pxwm::World original = MakeFixture();
		std::string error;
		CHECK(pxwm::ValidateWorld(original, error));
		pxwm::WriteOptions options;
		options.compress = true;
		std::vector<uint8_t> bytes;
		CHECK(pxwm::WriteBytes(original, bytes, error, &options));
		CHECK(!bytes.empty());
		CHECK(pxwm::DetectFormat(bytes.data(), bytes.size()) == pxwm::Format::Pxwm);
		pxwm::World parsed;
		if (!pxwm::ParseBytes(bytes.data(), bytes.size(), parsed, error))
		{
			std::fprintf(stderr, "DEBUG parse fixture error: %s\n", error.c_str());
			CHECK(false);
			return;
		}
		CHECK(parsed.cells.size() == original.cells.size());
		CHECK(parsed.materials.size() == original.materials.size());
		CHECK(parsed.entities.size() == original.entities.size());
		CHECK(parsed.meshes.size() == original.meshes.size());
		CHECK(parsed.collision_shapes.size() == original.collision_shapes.size());
		CHECK(parsed.patches.size() == original.patches.size());
		CHECK(parsed.lights.size() == original.lights.size());
		CHECK(parsed.unknown_chunks.size() == 1);
		if (!parsed.unknown_chunks.empty())
		{
			CHECK(parsed.unknown_chunks[0].info.type == original.unknown_chunks[0].info.type);
			CHECK(parsed.unknown_chunks[0].payload == original.unknown_chunks[0].payload);
		}
		CHECK(parsed.materials[0].name == "CONCRETE");
		CHECK(parsed.materials[1].base_texture == "dev_accent");
		CHECK(parsed.entities.size() == 1 && parsed.entities[0].classname == "light");
		CHECK(parsed.entities[0].keyvalues.size() == 3);
		CHECK(parsed.patches.size() == 1 && parsed.patches[0].u_count == 4 && parsed.patches[0].v_count == 4);
		CHECK(parsed.lights.size() == 1 && Near(parsed.lights[0].origin[0], 4608.0));
		bool saw_compressed = false;
		bool saw_required_compression = false;
		for (const pxwm::ChunkRecord &rec : parsed.source_chunks)
		{
			if (rec.info.codec() == pxwm::kChunkCodecLz4) saw_compressed = true;
			if (rec.info.codec() == pxwm::kChunkCodecLz4 && rec.info.required()) saw_required_compression = true;
		}
		CHECK(saw_compressed);
		CHECK(saw_required_compression);
		CHECK((parsed.header.features_required & pxwm::kFeatureCompressionLz4) != 0);

		// Write parsed world again: unknown optional chunk must survive.
		std::vector<uint8_t> bytes2;
		CHECK(pxwm::WriteBytes(parsed, bytes2, error, &options));
		pxwm::World reparsed;
		CHECK(pxwm::ParseBytes(bytes2.data(), bytes2.size(), reparsed, error));
		CHECK(reparsed.unknown_chunks.size() == 1 && reparsed.unknown_chunks[0].payload == original.unknown_chunks[0].payload);

		// Uncompressed write/parse roundtrip and no compression feature.
		pxwm::WriteOptions uncompressed;
		uncompressed.compress = false;
		std::vector<uint8_t> raw_bytes;
		CHECK(pxwm::WriteBytes(original, raw_bytes, error, &uncompressed));
		CHECK((pxwm::ParseBytes(raw_bytes.data(), raw_bytes.size(), reparsed, error)));
		CHECK((reparsed.header.features_required & pxwm::kFeatureCompressionLz4) == 0);
		CHECK((reparsed.header.features_optional & pxwm::kFeatureCompressionLz4) == 0);
		CHECK((reparsed.header.features_optional & pxwm::kFeatureCurveSource) != 0);
		for (const pxwm::ChunkRecord &rec : reparsed.source_chunks)
			CHECK(rec.info.codec() == pxwm::kChunkCodecStored);

		// Corrupt payload CRC, magic, header CRC and truncate.
		std::vector<uint8_t> corrupt = bytes;
		CHECK(corrupt.size() > 128);
		corrupt[100] ^= 0xFF;
		pxwm::World bad;
		CHECK(!pxwm::ParseBytes(corrupt.data(), corrupt.size(), bad, error));
		corrupt = bytes;
		corrupt[0] = 'X';
		CHECK(!pxwm::ParseBytes(corrupt.data(), corrupt.size(), bad, error));
		corrupt = bytes;
		corrupt[59] ^= 0x01; // reserved header byte / header CRC region
		CHECK(!pxwm::ParseBytes(corrupt.data(), corrupt.size(), bad, error));
		CHECK(!pxwm::ParseBytes(bytes.data(), bytes.size() - 1, bad, error));

		// Invalid world data must be rejected by ValidateWorld.
		pxwm::World invalid = original;
		invalid.meshes[0].indices.push_back(999999);
		CHECK(!pxwm::ValidateWorld(invalid, error));
		invalid = original;
		invalid.cells[0].neighbors.push_back(123456789);
		CHECK(!pxwm::ValidateWorld(invalid, error));
		invalid = original;
		invalid.patches[0].control_points.resize(3);
		CHECK(!pxwm::ValidateWorld(invalid, error));

		// Unknown required feature bit must be rejected.
		pxwm::WriteOptions no_compress;
		no_compress.compress = false;
		CHECK(pxwm::WriteBytes(original, raw_bytes, error, &no_compress));
		// Rebuild a header with an unknown required feature and valid CRC.
		std::vector<uint8_t> feature_bytes = raw_bytes;
		feature_bytes[42] |= 0x01; // bit 16 in features_required (offset 40..47) is unknown
		// Recompute via a tiny local CRC helper to keep this test self-contained.
		auto crc32 = [](const uint8_t *data, size_t n) -> uint32_t
		{
			uint32_t table[256];
			for (uint32_t i = 0; i < 256; ++i)
			{
				uint32_t c = i;
				for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
				table[i] = c;
			}
			uint32_t r = 0xffffffffu;
			for (size_t i = 0; i < n; ++i) r = table[(r ^ data[i]) & 0xffu] ^ (r >> 8);
			return r ^ 0xffffffffu;
		};
		uint32_t new_crc = crc32(feature_bytes.data(), 56);
		feature_bytes[56] = uint8_t(new_crc & 0xff);
		feature_bytes[57] = uint8_t((new_crc >> 8) & 0xff);
		feature_bytes[58] = uint8_t((new_crc >> 16) & 0xff);
		feature_bytes[59] = uint8_t((new_crc >> 24) & 0xff);
		CHECK(!pxwm::ParseBytes(feature_bytes.data(), feature_bytes.size(), bad, error));
	}

	void TestCellsAndCurves()
	{
		pxwm::World world = MakeFixture();
		std::string error;
		pxwm::WriteOptions options;
		options.compress = true;
		std::vector<uint8_t> bytes;
		CHECK(pxwm::WriteBytes(world, bytes, error, &options));
		pxwm::World parsed;
		CHECK(pxwm::ParseBytes(bytes.data(), bytes.size(), parsed, error));

		CHECK(parsed.cells.size() == 2);
		CHECK(!parsed.meshes[0].vertices.empty());
		CHECK(!parsed.meshes[1].vertices.empty());
		CHECK(parsed.collision_shapes.size() == 2);
		CHECK(parsed.patches.size() == 1);
		// Floor meshes must have been clipped into separate cells and stay inside local bounds.
		for (const pxwm::Mesh &mesh : parsed.meshes)
		{
			const pxwm::Cell *cell = nullptr;
			for (const pxwm::Cell &c : parsed.cells)
				if (c.id == mesh.cell_id) cell = &c;
			CHECK(cell != nullptr);
			if (!cell) continue;
			for (const pxwm::Vertex &v : mesh.vertices)
			{
				for (int a = 0; a < 3; ++a)
					CHECK(v.position[a] >= cell->local_min[a] - 0.002f && v.position[a] <= cell->local_max[a] + 0.002f);
			}
		}
		// Bezier tessellation helper is deterministic and produces valid normals/UVs.
		std::vector<pxwm::Vertex> verts;
		std::vector<uint32_t> indices;
		CHECK(pxwm::TessellateBezierPatch(parsed.patches[0], verts, indices, error));
		CHECK(verts.size() > 100 && indices.size() >= 3);
		for (const pxwm::Vertex &v : verts)
		{
			const double len = std::sqrt(double(v.normal[0]) * v.normal[0] + double(v.normal[1]) * v.normal[1] + double(v.normal[2]) * v.normal[2]);
			CHECK(Near(len, 1.0, 1e-3));
		}

		// Collision trace must hit the floor in the correct cell and miss outside.
		pxwm::TraceResult hit;
		const double start[3] = { 3500, 2000, 500 };
		const double end[3] = { 3500, 2000, -100 };
		CHECK(pxwm::TraceWorld(parsed, start, end, hit, error));
		CHECK(hit.hit);
		CHECK(Near(hit.point[2], 0.0, 1e-3));
		CHECK(Near(hit.fraction, 500.0 / 600.0, 1e-4));
		CHECK(hit.cell_id == parsed.cells[0].id);
		const double rstart[3] = { 4500, 2000, 500 };
		const double rend[3] = { 4500, 2000, -100 };
		pxwm::TraceResult rhit;
		CHECK(pxwm::TraceWorld(parsed, rstart, rend, rhit, error));
		CHECK(rhit.hit);
		CHECK(rhit.cell_id == parsed.cells[1].id);
		const double miss_end[3] = { 3500, 2000, 100 };
		pxwm::TraceResult miss;
		CHECK(pxwm::TraceWorld(parsed, start, miss_end, miss, error));
		CHECK(!miss.hit);

		// Network origin quantization: 1/8-unit local around cell center.
		pxwm::CellGrid grid;
		grid.cell_size = 4096;
		const double p[3] = { 4096.0 + 512.375, 1024.25, 512.125 };
		pxwm::NetworkOrigin n;
		CHECK(pxwm::EncodeNetworkOrigin(grid, p, n, error));
		CHECK(n.grid[0] == 1 && n.grid[1] == 0 && n.grid[2] == 0);
		double back[3] = {};
		CHECK(pxwm::DecodeNetworkOrigin(grid, n, back, error));
		for (int a = 0; a < 3; ++a)
			CHECK(Near(back[a], p[a], 1.0 / 16.0 + 1e-9));

		// Large-world entity coordinates beyond the legacy +/-32767 range.
		const double far_point[3] = { -1000000.0 + 123.375, 1000000.0 - 456.25, -524288.0 + 64.125 };
		pxwm::NetworkOrigin far_net;
		CHECK(pxwm::EncodeNetworkOrigin(grid, far_point, far_net, error));
		double far_back[3] = {};
		CHECK(pxwm::DecodeNetworkOrigin(grid, far_net, far_back, error));
		for (int a = 0; a < 3; ++a)
			CHECK(Near(far_back[a], far_point[a], 1.0 / 16.0 + 1e-9));
		// Point outside the explicit V1 world limit must still encode if grid indices fit,
		// but zero cell id is reserved and must never be produced for the origin.
		const double origin_point[3] = { 0.0, 0.0, 0.0 };
		pxwm::NetworkOrigin origin_net;
		CHECK(pxwm::EncodeNetworkOrigin(grid, origin_point, origin_net, error));
		uint64_t origin_id = 0;
		CHECK(grid.IdForIndex(origin_net.grid[0], origin_net.grid[1], origin_net.grid[2], origin_id));
		CHECK(origin_id != 0 && origin_id != pxwm::kGlobalCellId);
	}

	void TestFormatProbeAndDump()
	{
		const uint8_t bsp30[4] = { 30, 0, 0, 0 };
		const uint8_t bsp29[4] = { 29, 0, 0, 0 };
		const uint8_t bsp2[4] = { 'B', 'S', 'P', '2' };
		CHECK(pxwm::DetectFormat(bsp30, 4) == pxwm::Format::Bsp30);
		CHECK(pxwm::DetectFormat(bsp29, 4) == pxwm::Format::Bsp29);
		CHECK(pxwm::DetectFormat(bsp2, 4) == pxwm::Format::Bsp2);
		pxwm::World w;
		std::string error;
		CHECK(!pxwm::ParseBytes(bsp30, sizeof(bsp30), w, error));

		pxwm::World world = MakeFixture();
		pxwm::WriteOptions opt;
		opt.compress = true;
		std::vector<uint8_t> bytes;
		CHECK(pxwm::WriteBytes(world, bytes, error, &opt));
		pxwm::World parsed;
		CHECK(pxwm::ParseBytes(bytes.data(), bytes.size(), parsed, error));
		std::string summary;
		CHECK(pxwm::DumpWorld(parsed, parsed.source_chunks.data(), parsed.source_chunks.size(), summary, error));
		CHECK(summary.find("PXWM 1.0") != std::string::npos);
		CHECK(summary.find("cells=2") != std::string::npos);
		CHECK(summary.find("patches=1") != std::string::npos);
		CHECK(summary.find("TEST") != std::string::npos);
	}
}

int main(int argc, char **argv)
{
	TestRoundTrip();
	TestCellsAndCurves();
	TestFormatProbeAndDump();

	// Write a fixture for pxwmdump / manual inspection when a path is supplied.
	if (argc > 1 && std::strcmp(argv[1], "--no-write") != 0)
	{
		pxwm::World world = MakeFixture();
		pxwm::WriteOptions opt;
		opt.compress = true;
		std::string error;
		if (!pxwm::WriteFile(world, argv[1], error, &opt))
		{
			++g_failures;
			std::fprintf(stderr, "FAIL writing fixture %s: %s\n", argv[1], error.c_str());
		}
		else
		{
			std::printf("fixture written: %s\n", argv[1]);
		}
	}
	if (g_failures != 0)
	{
		std::fprintf(stderr, "%d PXWM test assertion(s) failed\n", g_failures);
		return 1;
	}
	std::printf("PXWM format prototype tests passed\n");
	return 0;
}
