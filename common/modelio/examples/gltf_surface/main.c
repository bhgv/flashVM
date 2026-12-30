/* Copyright (c) 2026 bhgv
 * EN: Assemble and read one textured triangle in memory. An opaque text label
 * represents an encoded image so the example needs no separate resources.
 * RU: Сформировать и прочитать текстурированный треугольник в памяти. Текстовая
 * метка вместо закодированного изображения позволяет обойтись без файлов.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <string.h>

#define BUDGET 65536u /* Per-call allocation budget in bytes / Бюджет одного вызова в байтах. */


/* EN: Set one zero-initialized binary32 component at p to little-endian 1.0.
 * RU: Записать в обнулённый компонент binary32 по адресу p число 1,0 little-endian. */
static void set_one(unsigned char *p)
{
    p[2] = 128;
    p[3] = 63;
}


/* EN: Build a GLB in memory, read one mesh and its base color map, then
 * release both owners. Return nonzero on any failure.
 * RU: Создать GLB в памяти, прочитать сетку и карту цвета, освободить оба
 * владеющих объекта. При ошибке вернуть ненулевой код. */
int main(void)
{
    const char json[] =
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":64}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36},"
        "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":24},"
        "{\"buffer\":0,\"byteOffset\":60,\"byteLength\":4}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
        "\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]},"
        "{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"}],"
        "\"images\":[{\"bufferView\":2,\"mimeType\":\"image/png\"}],"
        "\"textures\":[{\"source\":0}],"
        "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1},\"material\":0}]}]}";
    unsigned char bin[64] = {0};
    void *bytes = NULL;
    size_t size = 0;
    modelio_gltf_surface surface;
    set_one(bin + 12);       /* Vertex 1, X / Вершина 1, X. */
    set_one(bin + 28);       /* Vertex 2, Y / Вершина 2, Y. */
    set_one(bin + 44);       /* Vertex 1, U / Вершина 1, U. */
    set_one(bin + 56);       /* Vertex 2, V / Вершина 2, V. */
    memcpy(bin + 60, "demo", 4);
    if (modelio_glb_encode(json, sizeof(json) - 1, bin, sizeof(bin), BUDGET, &bytes, &size) != MODELIO_GLB_OK) {
        return 1;
    }
    if (modelio_gltf_decode_surface(bytes, size, 0, 0, BUDGET, &surface) != MODELIO_GLB_OK) {
        modelio_glb_free_bytes(bytes);
        return 1;
    }
    printf("vertices=%lu baseColor=", (unsigned long)surface.mesh->vertex_count);
    fwrite(surface.base_color.image.data, 1, surface.base_color.image.size, stdout);
    puts("");
    modelio_gltf_free(surface.mesh);
    modelio_glb_free_bytes(bytes);
    return 0;
}
