/*
 * Standalone C test for the engine-facing PXWM metadata reader.
 * Build (Linux): cc -std=c11 -Wall -Wextra -fsanitize=address \
 *   -Icommon tests/pxwm_meta_test.c common/worldformat/pxwm_meta.c -lm -o pxwm_meta_test
 * Run: ./pxwm_meta_test <file.pxwm>
 */
#include "worldformat/pxwm_meta.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

typedef struct
{
	const unsigned char *data;
	size_t size;
	size_t bytes_read;
	int calls;
} stream_ctx_t;

static int stream_read( void *userdata, uint64_t offset, void *out, size_t size )
{
	stream_ctx_t *ctx = (stream_ctx_t *)userdata;
	if( offset > ctx->size || size > ctx->size - (size_t)offset )
		return 0;
	if( size ) memcpy( out, ctx->data + (size_t)offset, size );
	ctx->bytes_read += size;
	ctx->calls++;
	return 1;
}

int main(int argc, char **argv)
{
	FILE *f;
	long length;
	unsigned char *data;
	pxwm_meta_t meta;
	char error[256];

	if (argc < 2)
	{
		fprintf(stderr, "usage: %s <file.pxwm>\n", argv[0]);
		return 2;
	}
	f = fopen(argv[1], "rb");
	if (!f) { perror("fopen"); return 2; }
	fseek(f, 0, SEEK_END);
	length = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (length <= 0) { fclose(f); return 2; }
	data = (unsigned char *)malloc((size_t)length);
	if (!data) { fclose(f); return 2; }
	if (fread(data, 1, (size_t)length, f) != (size_t)length) { fclose(f); free(data); return 2; }
	fclose(f);

	CHECK(PXWM_MetaLoad(data, (size_t)length, &meta, error, sizeof(error)));
	if (failures)
	{
		fprintf(stderr, "meta load error: %s\n", error);
		free(data);
		return 1;
	}
	CHECK(meta.version_major == 1);
	CHECK(meta.chunk_count > 0);
	CHECK(meta.cell_size == 4096 || meta.cell_size == 1024 || meta.cell_size == 2048
		|| meta.cell_size == 8192 || meta.cell_size == 16384 || meta.cell_size == 32768);
	CHECK(meta.world_max[0] >= meta.world_min[0]);
	CHECK(meta.cell_count > 0);
	CHECK(meta.string_count > 0);
	CHECK(meta.material_count > 0);
	CHECK(meta.entities != NULL);
	CHECK(strstr(meta.entities, "\"classname\"") != NULL);
	CHECK(strstr(meta.entities, "\"pxwm_id\"") != NULL);
	CHECK(strchr(meta.entities, '{') != NULL && strchr(meta.entities, '}') != NULL);
	if (meta.material_count > 0)
		CHECK(meta.material_names != NULL && meta.material_names[0] != NULL && meta.material_names[0][0] != '\0');

	/* Malformed input must fail cleanly. */
	{
		pxwm_meta_t bad;
		CHECK(!PXWM_MetaLoad(data, 16, &bad, error, sizeof(error)));
		CHECK(!PXWM_MetaLoad(NULL, 0, &bad, error, sizeof(error)));
	}

	/* Streaming path must produce equivalent metadata and only fetch chunks
	 * requested by the metadata reader (not unknown optional chunks). */
	{
		stream_ctx_t ctx;
		pxwm_meta_t streamed;
		memset(&ctx, 0, sizeof(ctx));
		ctx.data = data;
		ctx.size = (size_t)length;
		CHECK(PXWM_MetaLoadStream(stream_read, &ctx, (uint64_t)length, &streamed, error, sizeof(error)));
		if(!failures)
		{
			CHECK(streamed.entity_count == meta.entity_count);
			CHECK(streamed.material_count == meta.material_count);
			CHECK(streamed.cell_count == meta.cell_count);
			CHECK(streamed.cell_size == meta.cell_size);
			CHECK(streamed.submodel_count == meta.submodel_count);
			CHECK(ctx.calls > 0 && ctx.bytes_read <= (size_t)length);
			CHECK(strcmp(streamed.entities, meta.entities) == 0);
			PXWM_MetaFree(&streamed);
		}
		CHECK(!PXWM_MetaLoadStream(NULL, NULL, (uint64_t)length, &streamed, error, sizeof(error)));
	}

	/* Lightweight cell/visibility metadata used by server entity culling. */
	{
		pxwm_meta_cells_t cells;
		pxwm_meta_cells_t streamed_cells;
		stream_ctx_t ctx;
		CHECK(PXWM_MetaLoadCells(data, (size_t)length, &cells, error, sizeof(error)));
		if(!failures)
		{
			CHECK(cells.cell_count == meta.cell_count);
			CHECK(cells.cell_size == meta.cell_size);
			CHECK(cells.cells != NULL);
			if(cells.cell_count > 0)
			{
				uint64_t found = 0;
				double center[3];
				for(int a = 0; a < 3; ++a)
					center[a] = (double)cells.cells[0].origin[a] + (double)cells.cell_size * 0.5;
				CHECK(PXWM_MetaPointCell(&cells, center, &found));
				CHECK(found == cells.cells[0].id);
				CHECK(PXWM_MetaCellVisible(&cells, cells.cells[0].id, cells.cells[0].id) == 1);
			}
			memset(&ctx, 0, sizeof(ctx));
			ctx.data = data;
			ctx.size = (size_t)length;
			CHECK(PXWM_MetaLoadCellsStream(stream_read, &ctx, (uint64_t)length, &streamed_cells, error, sizeof(error)));
			if(!failures)
			{
				CHECK(streamed_cells.cell_count == cells.cell_count);
				CHECK(streamed_cells.cell_size == cells.cell_size);
				CHECK(streamed_cells.visibility_count == cells.visibility_count);
				for(uint32_t i = 0; i < cells.cell_count && i < streamed_cells.cell_count; ++i)
					CHECK(streamed_cells.cells[i].id == cells.cells[i].id
						&& streamed_cells.cells[i].origin[0] == cells.cells[i].origin[0]
						&& streamed_cells.cells[i].origin[1] == cells.cells[i].origin[1]
						&& streamed_cells.cells[i].origin[2] == cells.cells[i].origin[2]);
				CHECK(ctx.calls > 0 && ctx.bytes_read <= (size_t)length);
				PXWM_MetaCellsFree(&streamed_cells);
			}
			CHECK(!PXWM_MetaLoadCellsStream(NULL, NULL, (uint64_t)length, &streamed_cells, error, sizeof(error)));
			PXWM_MetaCellsFree(&cells);
		}
		CHECK(!PXWM_MetaLoadCells(data, 16, &cells, error, sizeof(error)));
		CHECK(!PXWM_MetaLoadCells(NULL, 0, &cells, error, sizeof(error)));
	}

	PXWM_MetaFree(&meta);
	free(data);
	if (failures)
	{
		fprintf(stderr, "PXWM meta prototype tests FAILED (%d)\n", failures);
		return 1;
	}
	printf("PXWM meta prototype tests passed\n");
	return 0;
}
