/*
 * PXWM format prototype regression test (Phase 2).
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Build/run:
 *   g++ -std=c++17 -Icommon -Iexternal/vcpkg/installed/x64-linux/include \
 *       tests/pxwm_format_test.cpp common/worldformat/pxwm.cpp \
 *       common/worldformat/pxwm_meta.c \
 *       external/vcpkg/installed/x64-linux/lib/liblz4.a -lm -o pxwm_format_test
 *   ./pxwm_format_test [fixture-output.pxwm]
 */
#include "worldformat/pxwm.h"
#include "worldformat/pxwm_meta.h"
#include "pxwm_probe.h"
#include "pxwm_fixture.h"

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

	// optional chunks: HULL, FACE, LMAP + LMUV, AMBP, LSRC and MTEX
	void AddBakedData(pxwm::World &world)
	{
		pxwm::ClipPlane plane;
		plane.normal[2] = 1.0f;
		world.clip_hulls.planes.push_back(plane);
		pxwm::ClipNode node;
		node.plane = 0;
		node.children[0] = -1;
		node.children[1] = 1;
		world.clip_hulls.nodes.push_back(node);
		node.children[1] = -2;
		world.clip_hulls.nodes.push_back(node);
		pxwm::ClipModel model;
		model.headnode[0] = 0;
		world.clip_hulls.models.push_back(model);

		world.surface_faces.textures.push_back({ "CONCRETE", 64, 128 });
		world.surface_faces.faces.push_back({ 1, 0, 0, 3 });
		world.surface_faces.vertices = { 0, 0, 0, 16, 0, 0, 0, 16, 0 };

		pxwm::Mesh &mesh = world.meshes[0];
		uint32_t index = 0;
		for (const pxwm::LightmapPage &p : world.lightmap_pages)
			if (p.cell_id == mesh.cell_id) ++index;
		pxwm::LightmapPage page;
		page.cell_id = mesh.cell_id;
		page.local_index = index;
		page.width = page.height = 2;
		page.format = pxwm::kLightmapFormatLdrRgb8;
		page.data.assign(12, 200);
		world.lightmap_pages.push_back(page);
		mesh.baked.present = true;
		mesh.baked.page = index;
		mesh.baked.styles[0] = 0;
		mesh.baked.styles[1] = 32;
		mesh.baked.uvs.assign(mesh.vertices.size() * 8, 0.25f);

		pxwm::AmbientProbe probe;
		probe.origin[0] = 5.0f;
		probe.color[2][1] = 77;
		world.ambient_probes.push_back(probe);
		pxwm::AmbientGroup group;
		group.probe_count = 1;
		world.ambient_groups.push_back(group);

		pxwm::LightSource light;
		light.emit_type = 1;
		light.intensity[0] = 300.0f;
		world.light_sources.push_back(light);

		pxwm::EmbeddedTexture texture;
		texture.name = "EMBEDDED";
		texture.miptex.assign(48, 3);
		world.textures.push_back(texture);
		world.model_light.push_back({ pxwm::kModelLightVlit, std::vector<uint8_t>(300, 7) });
		world.model_light.push_back({ pxwm::kModelLightHvlt, { 1, 2, 3 } });
	}

	void TestBakedData()
	{
		pxwm::World original = pxwm_test_fixture::MakeWorld();
		AddBakedData(original);
		std::string error;
		pxwm::WriteOptions options;
		options.compress = true;
		std::vector<uint8_t> bytes;
		const bool written = pxwm::WriteBytes(original, bytes, error, &options);
		if (!written) std::fprintf(stderr, "write: %s\n", error.c_str());
		CHECK(written);
		pxwm::World parsed;
		const bool read = pxwm::ParseBytes(bytes.data(), bytes.size(), parsed, error);
		if (!read) std::fprintf(stderr, "parse: %s\n", error.c_str());
		CHECK(read);
		if (!read) return;

		CHECK(parsed.clip_hulls.nodes.size() == 2 && parsed.clip_hulls.nodes[0].children[1] == 1);
		CHECK(parsed.surface_faces.faces.size() == 1 && parsed.surface_faces.faces[0].node == 1);
		CHECK(parsed.surface_faces.textures.size() == 1 && parsed.surface_faces.textures[0].name == "CONCRETE"
			&& parsed.surface_faces.textures[0].height == 128);
		CHECK(parsed.surface_faces.vertices == original.surface_faces.vertices);
		const pxwm::Mesh *lit = nullptr;
		for (const pxwm::Mesh &mesh : parsed.meshes)
			if (mesh.baked.present && !mesh.baked.uvs.empty()) lit = &mesh;
		CHECK(lit != nullptr);
		if (lit)
		{
			CHECK(lit->baked.page == original.meshes[0].baked.page && lit->baked.styles[1] == 32);
			CHECK(lit->baked.uvs == original.meshes[0].baked.uvs);
		}
		CHECK(parsed.ambient_groups.size() == 1 && parsed.ambient_probes.size() == 1 && parsed.ambient_probes[0].color[2][1] == 77);
		CHECK(parsed.light_sources.size() == 1 && Near(parsed.light_sources[0].intensity[0], 300.0));
		CHECK(parsed.model_light.size() == 2 && parsed.model_light[0].data == original.model_light[0].data
			&& parsed.model_light[1].format == pxwm::kModelLightHvlt && parsed.model_light[1].data.size() == 3);
		CHECK(parsed.textures.size() == 1 && parsed.textures[0].miptex == original.textures[0].miptex);

		pxwm_meta_t meta;
		char message[256];
		CHECK(PXWM_MetaLoad(bytes.data(), bytes.size(), &meta, message, sizeof(message)));
		CHECK(meta.clip_node_count == 2 && meta.face_count == 1 && meta.face_vertex_count == 3);
		CHECK(meta.face_textures && std::strcmp(meta.face_textures[0].name, "CONCRETE") == 0);
		PXWM_MetaFree(&meta);

		// malformed references must not get past the validation
		auto rejected = [&](void (*damage)(pxwm::World &)) -> bool
		{
			pxwm::World bad = original;
			damage(bad);
			std::vector<uint8_t> out;
			return !pxwm::WriteBytes(bad, out, error, &options);
		};
		CHECK(rejected([](pxwm::World &w) { w.clip_hulls.nodes[1].children[0] = 0; })); // cycle
		CHECK(rejected([](pxwm::World &w) { w.clip_hulls.nodes[1].plane = 9; }));
		CHECK(rejected([](pxwm::World &w) { w.surface_faces.faces[0].node = 2; }));
		CHECK(rejected([](pxwm::World &w) { w.surface_faces.faces[0].texture = 1; }));
		CHECK(rejected([](pxwm::World &w) { w.surface_faces.faces[0].vertex_count = 4; }));
		CHECK(rejected([](pxwm::World &w) { w.surface_faces.vertices[0] = NAN; }));
		CHECK(rejected([](pxwm::World &w) { w.meshes[0].baked.page = 99; }));
		CHECK(rejected([](pxwm::World &w) { w.meshes[0].baked.uvs.pop_back(); }));
		CHECK(rejected([](pxwm::World &w) { w.ambient_groups[0].probe_count = 2; }));
		CHECK(rejected([](pxwm::World &w) { w.light_sources[0].style = pxwm::kMaxLightStyles; }));
		CHECK(rejected([](pxwm::World &w) { w.meshes[0].baked.styles[0] = pxwm::kMaxLightStyles; }));
		CHECK(rejected([](pxwm::World &w) { w.textures[0].miptex.resize(8); }));
	}

	// Only files that need 16-bit style numbers get the new LMUV version.
	void TestLightStyles()
	{
		for (const uint16_t style : { uint16_t(254), uint16_t(256), uint16_t(pxwm::kMaxLightStyles - 1) })
		{
			pxwm::World world = pxwm_test_fixture::MakeWorld();
			AddBakedData(world);
			world.meshes[0].baked.styles[1] = style;
			world.light_sources[0].style = style;
			std::string error;
			std::vector<uint8_t> bytes;
			CHECK(pxwm::WriteBytes(world, bytes, error));
			pxwm::World parsed;
			CHECK(pxwm::ParseBytes(bytes.data(), bytes.size(), parsed, error));
			CHECK(!parsed.light_sources.empty() && parsed.light_sources[0].style == style);
			const uint16_t expected[4] = { 0, style, pxwm::kNoLightStyle, pxwm::kNoLightStyle };
			bool found = false;
			for (const pxwm::Mesh &mesh : parsed.meshes)
				if (mesh.baked.present && !mesh.baked.uvs.empty())
					found = std::memcmp(mesh.baked.styles, expected, sizeof(expected)) == 0;
			CHECK(found);

			// directory entry: type, flags, version
			int version = 0;
			for (size_t i = 0; i < world.meshes.size() * 8 + 32; ++i)
			{
				const size_t entry = pxwm::kHeaderSize + i * pxwm::kDirectoryEntrySize;
				if (entry + 8 <= bytes.size() && std::memcmp(&bytes[entry], "LMUV", 4) == 0)
					version = bytes[entry + 6];
			}
			CHECK(version == (style > pxwm::kNoLightStyle ? 2 : 1));
		}
	}

	void TestRoundTrip()
	{
		pxwm::World original = pxwm_test_fixture::MakeWorld();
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
		pxwm::World world = pxwm_test_fixture::MakeWorld();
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
		CHECK(parsed.collision_shapes.size() == 3);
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
		// A horizontal trace starting in the left cell must hit the curved wall
		// collision in the right cell (cross-cell collision path).
		const double wall_start[3] = { 3500, 1200, 250 };
		const double wall_end[3] = { 4900, 1200, 250 };
		pxwm::TraceResult wall_hit;
		CHECK(pxwm::TraceWorld(parsed, wall_start, wall_end, wall_hit, error));
		CHECK(wall_hit.hit);
		CHECK(wall_hit.cell_id == parsed.cells[1].id);
		CHECK(wall_hit.material_id == 2);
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

	void TestNetworkRangeValidation()
	{
		pxwm::World world = pxwm_test_fixture::MakeWorld();
		std::string error;
		CHECK(!world.entities.empty());
		world.entities[0].origin[0] = pxwm::kNetworkRangeV1;
		world.entities[0].origin[1] = -pxwm::kNetworkRangeV1;
		world.entities[0].origin[2] = 0.0;
		{
			const double in_range[3] = { world.entities[0].origin[0], world.entities[0].origin[1], world.entities[0].origin[2] };
			const double out_of_range[3] = { pxwm::kNetworkRangeV1 + 0.5, 0.0, 0.0 };
			const double non_finite[3] = { 0.0, std::nan(""), 0.0 };
			CHECK(pxwm::IsWithinNetworkRangeV1(in_range));
			CHECK(!pxwm::IsWithinNetworkRangeV1(out_of_range));
			CHECK(!pxwm::IsWithinNetworkRangeV1(non_finite));
		}
		CHECK(pxwm::ValidateWorld(world, error));

		// One half unit beyond the signed 16-bit protocol range must be rejected
		// by both the canonical validator and the engine-facing metadata reader.
		world.entities[0].origin[0] = pxwm::kNetworkRangeV1 + 0.5;
		CHECK(!pxwm::ValidateWorld(world, error));
		CHECK(error.find("network range") != std::string::npos);
		pxwm::WriteOptions options;
		options.compress = false;
		std::vector<uint8_t> rejected;
		CHECK(!pxwm::WriteBytes(world, rejected, error, &options));

		pxwm::World serial = pxwm_test_fixture::MakeWorld();
		serial.entities[0].origin[0] = 32767.0;
		std::vector<uint8_t> bytes;
		CHECK(pxwm::WriteBytes(serial, bytes, error, &options));
		const double from = 32767.0, to = 40000.0;
		unsigned char from_bytes[sizeof(double)], to_bytes[sizeof(double)];
		std::memcpy(from_bytes, &from, sizeof(double));
		std::memcpy(to_bytes, &to, sizeof(double));
		auto it = std::search(bytes.begin(), bytes.end(), from_bytes, from_bytes + sizeof(double));
		CHECK(it != bytes.end());
		if (it != bytes.end())
		{
			std::copy(to_bytes, to_bytes + sizeof(double), it);
			pxwm_meta_t meta;
			char meta_error[256] = {};
			CHECK(!PXWM_MetaLoad(bytes.data(), bytes.size(), &meta, meta_error, sizeof(meta_error)));
			CHECK(std::strstr(meta_error, "network range") != nullptr);
		}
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

		pxwm::World world = pxwm_test_fixture::MakeWorld();
		pxwm::WriteOptions opt;
		opt.compress = true;
		std::vector<uint8_t> bytes;
		CHECK(pxwm::WriteBytes(world, bytes, error, &opt));
		pxwm::World parsed;
		CHECK(pxwm::ParseBytes(bytes.data(), bytes.size(), parsed, error));
		pxwm_probe_info_t probe_info;
		CHECK(PXWM_ProbeHeader(bytes.data(), bytes.size(), &probe_info) == PXWM_PROBE_OK);
		CHECK(probe_info.version_major == 1 && probe_info.chunk_count > 0);
		CHECK(PXWM_ProbeHeader(bytes.data(), 32, &probe_info) == PXWM_PROBE_TRUNCATED);
		std::vector<uint8_t> bad_probe = bytes;
		bad_probe[0] = 'X';
		CHECK(PXWM_ProbeHeader(bad_probe.data(), bad_probe.size(), &probe_info) == PXWM_PROBE_BAD_MAGIC);
		bad_probe = bytes;
		bad_probe[4] = 2;
		CHECK(PXWM_ProbeHeader(bad_probe.data(), bad_probe.size(), &probe_info) == PXWM_PROBE_BAD_VERSION);
		bad_probe = bytes;
		bad_probe[47] |= 0x80;
		CHECK(PXWM_ProbeHeader(bad_probe.data(), bad_probe.size(), &probe_info) == PXWM_PROBE_UNSUPPORTED_FEATURE);
		std::string summary;
		CHECK(pxwm::DumpWorld(parsed, parsed.source_chunks.data(), parsed.source_chunks.size(), summary, error));
		CHECK(summary.find("PXWM 1.0") != std::string::npos);
		CHECK(summary.find("cells=2") != std::string::npos);
		CHECK(summary.find("patches=1") != std::string::npos);
		CHECK(summary.find("TEST") != std::string::npos);

		// Optional VISI chunk roundtrip and serialization.
		pxwm::World vis_world = pxwm_test_fixture::MakeWorld();
		pxwm::CellVisibility cv;
		cv.cell_id = vis_world.cells[0].id;
		cv.visible_cells.push_back(vis_world.cells[0].id);
		vis_world.visibility.push_back(cv);
		std::vector<uint8_t> vis_bytes;
		CHECK(pxwm::WriteBytes(vis_world, vis_bytes, error, &opt));
		pxwm::World vis_parsed;
		CHECK(pxwm::ParseBytes(vis_bytes.data(), vis_bytes.size(), vis_parsed, error));
		CHECK(vis_parsed.visibility.size() == 1);
		CHECK(vis_parsed.visibility[0].cell_id == cv.cell_id);
		CHECK(vis_parsed.visibility[0].visible_cells.size() == 1);
		CHECK(vis_parsed.visibility[0].visible_cells[0] == cv.cell_id);
		pxwm::World vis_with_bad = vis_world;
		vis_with_bad.visibility[0].visible_cells.push_back(123456789);
		CHECK(!pxwm::ValidateWorld(vis_with_bad, error));
		std::string vis_summary;
		CHECK(pxwm::DumpWorld(vis_parsed, vis_parsed.source_chunks.data(), vis_parsed.source_chunks.size(), vis_summary, error));
		CHECK(vis_summary.find("visibility_cells=1") != std::string::npos);

		// Optional ASET asset manifest roundtrip.
		pxwm::World asset_world = pxwm_test_fixture::MakeWorld();
		pxwm::Asset asset;
		asset.path = "textures/test_asset";
		asset.expected_size = 4096;
		asset.crc32 = 0x12345678u;
		asset.flags = 3;
		asset_world.assets.push_back(asset);
		std::vector<uint8_t> asset_bytes;
		CHECK(pxwm::WriteBytes(asset_world, asset_bytes, error, &opt));
		pxwm::World asset_parsed;
		CHECK(pxwm::ParseBytes(asset_bytes.data(), asset_bytes.size(), asset_parsed, error));
		CHECK(asset_parsed.assets.size() == 1);
		CHECK(asset_parsed.assets[0].path == asset.path);
		CHECK(asset_parsed.assets[0].expected_size == asset.expected_size);
		CHECK(asset_parsed.assets[0].crc32 == asset.crc32);
		CHECK(asset_parsed.assets[0].flags == asset.flags);
		std::string asset_summary;
		CHECK(pxwm::DumpWorld(asset_parsed, asset_parsed.source_chunks.data(), asset_parsed.source_chunks.size(), asset_summary, error));
		CHECK(asset_summary.find("assets=1") != std::string::npos);
		CHECK(asset_summary.find("textures/test_asset") != std::string::npos);
		pxwm::World asset_bad = asset_world;
		asset_bad.assets[0].path.clear();
		CHECK(!pxwm::ValidateWorld(asset_bad, error));

		// Optional LPRB light-probe roundtrip.
		pxwm::World probe_world = pxwm_test_fixture::MakeWorld();
		pxwm::LightProbe probe;
		probe.cell_id = probe_world.cells[0].id;
		for (int a = 0; a < 3; ++a)
			probe.position[a] = (probe_world.cells[0].local_min[a] + probe_world.cells[0].local_max[a]) * 0.5f;
		probe.sh[0][0] = 0.5f;
		probe.sh[4][2] = -0.25f;
		probe_world.light_probes.push_back(probe);
		std::vector<uint8_t> probe_bytes;
		CHECK(pxwm::WriteBytes(probe_world, probe_bytes, error, &opt));
		pxwm::World probe_parsed;
		CHECK(pxwm::ParseBytes(probe_bytes.data(), probe_bytes.size(), probe_parsed, error));
		CHECK(probe_parsed.light_probes.size() == 1);
		CHECK(probe_parsed.light_probes[0].cell_id == probe.cell_id);
		CHECK(Near(probe_parsed.light_probes[0].sh[0][0], 0.5f));
		CHECK(Near(probe_parsed.light_probes[0].sh[4][2], -0.25f));
		std::string probe_summary;
		CHECK(pxwm::DumpWorld(probe_parsed, probe_parsed.source_chunks.data(), probe_parsed.source_chunks.size(), probe_summary, error));
		CHECK(probe_summary.find("light_probes=1") != std::string::npos);
		pxwm::World probe_bad = probe_world;
		probe_bad.light_probes[0].cell_id = 123456789;
		CHECK(!pxwm::ValidateWorld(probe_bad, error));

		// Optional LMAP LDR lightmap page/binding roundtrip.
		pxwm::World lmap_world = pxwm_test_fixture::MakeWorld();
		pxwm::LightmapPage page;
		page.cell_id = lmap_world.cells[0].id;
		page.local_index = 0;
		page.width = 2;
		page.height = 2;
		page.format = 0;
		page.data.assign(12, 128);
		lmap_world.lightmap_pages.push_back(page);
		pxwm::LightmapBinding binding;
		binding.cell_id = page.cell_id;
		binding.material_id = lmap_world.materials[0].id;
		binding.owner_id = 0;
		binding.page_index = 0;
		binding.uv_min[0] = 0; binding.uv_min[1] = 0;
		binding.uv_max[0] = 1; binding.uv_max[1] = 1;
		lmap_world.lightmap_bindings.push_back(binding);
		std::vector<uint8_t> lmap_bytes;
		CHECK(pxwm::WriteBytes(lmap_world, lmap_bytes, error, &opt));
		pxwm::World lmap_parsed;
		CHECK(pxwm::ParseBytes(lmap_bytes.data(), lmap_bytes.size(), lmap_parsed, error));
		CHECK(lmap_parsed.lightmap_pages.size() == 1);
		CHECK(lmap_parsed.lightmap_pages[0].data.size() == 12);
		CHECK(lmap_parsed.lightmap_pages[0].cell_id == page.cell_id);
		CHECK(lmap_parsed.lightmap_bindings.size() == 1);
		std::string lmap_summary;
		CHECK(pxwm::DumpWorld(lmap_parsed, lmap_parsed.source_chunks.data(), lmap_parsed.source_chunks.size(), lmap_summary, error));
		CHECK(lmap_summary.find("lightmap_pages=1") != std::string::npos);
		pxwm::World lmap_bad = lmap_world;
		lmap_bad.lightmap_bindings[0].page_index = 7;
		CHECK(!pxwm::ValidateWorld(lmap_bad, error));

		// Optional LMAP HDR RGB16F page: roundtrip, feature bit, half helpers
		// and rejection of NaN/Inf half-float texels.
		pxwm::World lmap_hdr = pxwm_test_fixture::MakeWorld();
		pxwm::LightmapPage hdr_page;
		hdr_page.cell_id = lmap_hdr.cells[0].id;
		hdr_page.local_index = 0;
		hdr_page.width = 2;
		hdr_page.height = 2;
		hdr_page.format = pxwm::kLightmapFormatHdrRgb16f;
		hdr_page.data.resize(2 * 2 * 6);
		const float test_values[3] = { 0.5f, 2.0f, 8.0f };
		for (size_t p = 0; p < 4; ++p)
		{
			for (int c = 0; c < 3; ++c)
			{
				const uint16_t half = pxwm::EncodeLightmapHalf(test_values[c]);
				hdr_page.data[p * 6 + size_t(c) * 2] = uint8_t(half & 0xff);
				hdr_page.data[p * 6 + size_t(c) * 2 + 1] = uint8_t(half >> 8);
			}
		}
		CHECK(Near(pxwm::DecodeLightmapHalf(pxwm::EncodeLightmapHalf(0.5f)), 0.5f));
		CHECK(Near(pxwm::DecodeLightmapHalf(pxwm::EncodeLightmapHalf(2.0f)), 2.0f));
		CHECK(pxwm::IsValidLightmapHalf(pxwm::EncodeLightmapHalf(65504.0f)));
		CHECK(!pxwm::IsValidLightmapHalf(0x7c00)); // +Inf
		CHECK(!pxwm::IsValidLightmapHalf(0x8000)); // negative zero / sign bit
		lmap_hdr.lightmap_pages.push_back(hdr_page);
		pxwm::LightmapBinding hdr_binding = binding;
		hdr_binding.cell_id = hdr_page.cell_id;
		hdr_binding.material_id = lmap_hdr.materials[0].id;
		hdr_binding.page_index = 0;
		lmap_hdr.lightmap_bindings.push_back(hdr_binding);
		std::vector<uint8_t> hdr_bytes;
		CHECK(pxwm::WriteBytes(lmap_hdr, hdr_bytes, error, &opt));
		pxwm::World hdr_parsed;
		CHECK(pxwm::ParseBytes(hdr_bytes.data(), hdr_bytes.size(), hdr_parsed, error));
		CHECK(hdr_parsed.lightmap_pages.size() == 1);
		CHECK(hdr_parsed.lightmap_pages[0].format == pxwm::kLightmapFormatHdrRgb16f);
		CHECK(hdr_parsed.lightmap_pages[0].data.size() == 24);
		CHECK((hdr_parsed.header.features_optional & pxwm::kFeatureLightmapHdr) != 0);
		CHECK((hdr_parsed.header.features_optional & pxwm::kFeatureLightmapLdr) == 0);
		std::string hdr_summary;
		CHECK(pxwm::DumpWorld(hdr_parsed, hdr_parsed.source_chunks.data(), hdr_parsed.source_chunks.size(), hdr_summary, error));
		CHECK(hdr_summary.find("format=rgb16f") != std::string::npos);
		pxwm::World hdr_bad = lmap_hdr;
		hdr_bad.lightmap_pages[0].data[0] = 0x00;
		hdr_bad.lightmap_pages[0].data[1] = 0x7c; // encode +Inf half
		CHECK(!pxwm::ValidateWorld(hdr_bad, error));
	}
}

int main(int argc, char **argv)
{
	TestRoundTrip();
	TestBakedData();
	TestLightStyles();
	TestNetworkRangeValidation();
	TestCellsAndCurves();
	TestFormatProbeAndDump();

	// Write a fixture for pxwmdump / manual inspection when a path is supplied.
	if (argc > 1 && std::strcmp(argv[1], "--no-write") != 0)
	{
		pxwm::World world = pxwm_test_fixture::MakeWorld();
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
