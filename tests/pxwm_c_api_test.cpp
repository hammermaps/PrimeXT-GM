/*
 * PXWM C ABI regression test (engine/game adapter boundary).
 * Build/run:
 *   g++ -std=c++17 -fsanitize=address -Icommon \
 *       -Ibuild/vcpkg_installed/x64-linux/include \
 *       tests/pxwm_c_api_test.cpp common/worldformat/pxwm.cpp \
 *       common/worldformat/pxwm_runtime.cpp common/worldformat/pxwm_c_api.cpp \
 *       build/vcpkg_installed/x64-linux/lib/liblz4.a -o pxwm_c_api_test
 */
#include "worldformat/pxwm.h"
#include "worldformat/pxwm_c_api.h"
#include "pxwm_fixture.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); failures++; } } while (0)

int main()
{
	pxwm::WriteOptions options;
	options.compress = true;
	pxwm::World fixture = pxwm_test_fixture::MakeWorld();
	std::vector<uint8_t> bytes;
	std::string error;
	CHECK(pxwm::WriteBytes(fixture, bytes, error, &options));

	char err[256] = {};
	pxwm_world_t *world = pxwm_world_load_bytes(bytes.data(), bytes.size(), err, sizeof(err));
	CHECK(world != nullptr);
	if (!world)
	{
		std::fprintf(stderr, "load failed: %s\n", err);
		return 1;
	}

	pxwm_world_info_t info{};
	CHECK(pxwm_world_info(world, &info));
	CHECK(info.cells == 2);
	CHECK(info.meshes == 3);

	CHECK(pxwm_world_collision_shape_count(world) == 3);
	uint32_t total_vertices = 0, total_indices = 0, total_planes = 0;
	for (uint32_t i = 0; i < pxwm_world_collision_shape_count(world); ++i)
	{
		pxwm_collision_shape_t shape{};
		CHECK(pxwm_world_collision_shape_info(world, i, &shape));
		CHECK(shape.kind == pxwm::kCollisionTriangleMesh);
		CHECK(shape.vertex_count > 0 && shape.index_count > 0);
		CHECK(shape.vertices != nullptr && shape.indices != nullptr);
		CHECK(shape.index_count % 3 == 0);
		for (uint32_t k = 0; k < shape.index_count; ++k)
			CHECK(shape.indices[k] < shape.vertex_count);
		total_vertices += shape.vertex_count;
		total_indices += shape.index_count;
		total_planes += shape.plane_count;
	}
	CHECK(total_vertices > 0 && total_indices > 0);
	CHECK(total_planes == 0);
	{
		double origin[3] = {};
		pxwm_collision_shape_t shape{};
		CHECK(pxwm_world_collision_shape_info(world, 0, &shape));
		CHECK(pxwm_world_cell_origin(world, shape.cell_id, origin));
		CHECK(!pxwm_world_cell_origin(world, 123456789ULL, origin));
	}
	pxwm_collision_shape_t bad{};
	CHECK(!pxwm_world_collision_shape_info(world, 99, &bad));
	CHECK(!pxwm_world_collision_shape_info(nullptr, 0, &bad));

	pxwm_trace_result_t trace{};
	const double start[3] = { 3500, 2000, 500 };
	const double end[3] = { 3500, 2000, -100 };
	CHECK(pxwm_world_trace(world, start, end, &trace, err, sizeof(err)));
	CHECK(trace.hit == 1u);

	CHECK(pxwm_world_entity_count(world) == 1);
	const char *classname = nullptr;
	double origin[3] = {};
	float angles[3] = {};
	uint64_t cell_id = 0, id = 0;
	CHECK(pxwm_world_entity_info(world, 0, &classname, origin, angles, &cell_id, &id));
	CHECK(classname && classname[0]);
	CHECK(id != 0);
	CHECK(pxwm_world_entity_value(world, 0, "no_such_key") == nullptr);

	pxwm_world_free(world);
	if (failures)
	{
		std::fprintf(stderr, "PXWM C API tests FAILED (%d)\n", failures);
		return 1;
	}
	std::printf("PXWM C API prototype tests passed\n");
	return 0;
}
