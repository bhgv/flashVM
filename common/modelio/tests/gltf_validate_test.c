/* Copyright (c) 2026 bhgv
 * EN/RU: Independent upstream GLB parser/validator path for our writer /
 * Отдельный путь разбора/проверки upstream для нашего writer.
 */
#include "modelio/gltf.h"
#define CGLTF_IMPLEMENTATION /* Unmodified upstream, no bridge / Upstream без моста. */
#include "../vendor/cgltf/cgltf.h"
#include <stdio.h>
#include <string.h>


/* EN/RU: Validate the authored triangle through cgltf's own GLB decoder,
 * buffer loader and accessor implementation (embedded data only).
 * Проверить исходный треугольник через собственные функции cgltf
 * для GLB, буфера и accessor (только встроенные данные).
 * No parameters; return process status, 77 for unsupported endianness /
 * Без параметров; статус процесса, 77 при неподдерживаемом порядке байтов.
 */
int main(void)
{
    modelio_gltf_vertex v[3] = {
        {{0,0,0},{0,0,1},{0,0}},{{1,0,0},{0,0,1},{1,0}},{{0,1,0},{0,0,1},{0,1}}
    };
    size_t i[3] = {0,1,2};
    size_t n;
    modelio_gltf_mesh m = {v,i,3,3,1,1,0,0};
    void *bytes;
    cgltf_options opt;
    cgltf_data *d = NULL;
    cgltf_result result;
    uint32_t one = 1;
    int success;
    /* Upstream GLB header parsing uses native endian; our bridge does not. */
    if (*(const unsigned char *)&one != 1) {
        puts("Upstream GLB oracle requires little endian");
        return 77;
    }
    memset(&opt, 0, sizeof(opt));
    if (modelio_gltf_encode_mesh(&m, 4096, &bytes, &n) != MODELIO_GLB_OK) {
        return 1;
    }
    result = cgltf_parse(&opt, bytes, n, &d);
    if (result == cgltf_result_success) {
        /* Only the writer's single embedded buffer; no external resource. */
        if (d->buffers_count != 1 || d->buffers[0].uri) {
            result = cgltf_result_invalid_gltf;
        } else {
            result = cgltf_load_buffers(&opt, d, NULL);
        }
    }
    if (result == cgltf_result_success) {
        result = cgltf_validate(d);
    }
    success = result == cgltf_result_success && d->meshes_count == 1 &&
        d->nodes_count == 1 && d->scenes_count == 1 && d->accessors_count == 4 &&
        d->accessors[0].has_min && d->accessors[0].has_max && d->accessors[0].max[0] == 1 &&
        d->accessors[0].max[1] == 1 &&
        cgltf_accessor_read_index(d->meshes[0].primitives[0].indices, 2) == 2;
    if (d) {
        cgltf_free(d);
    }
    modelio_glb_free_bytes(bytes);
    if (!success) {
        fprintf(stderr, "glTF upstream validation failed: %d\n", result);
        return 1;
    }
    puts("Separate upstream cgltf GLB parse/load/validate/accessor oracle PASS");
    return 0;
}
