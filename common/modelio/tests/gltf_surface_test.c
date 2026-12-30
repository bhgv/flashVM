/* Copyright (c) 2026 bhgv
 * EN: Single-document geometry and PBR map resolution with atomic failure.
 * RU: Разрешение геометрии и карт PBR в одном документе с атомарным отказом.
 */
#include "modelio/gltf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUDGET 65536u /* Per-call fixture budget / Бюджет вызова в тесте. */
#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "surface:%d: %s\n", __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0) /* Preserve checks in release builds / Проверять и в release. */

static const char fixture[] = /* Original two-mesh source / Собственный пример из двух сеток. */
    "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":67}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36},"
    "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":24},"
    "{\"buffer\":0,\"byteOffset\":60,\"byteLength\":4},"
    "{\"buffer\":0,\"byteOffset\":64,\"byteLength\":3}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\","
    "\"min\":[0,0,0],\"max\":[1,1,0]},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"}],"
    "\"images\":[{\"bufferView\":2,\"mimeType\":\"image/png\"},"
    "{\"bufferView\":3,\"mimeType\":\"image/jpeg\"}],"
    "\"textures\":[{\"source\":1},{\"source\":0,\"sampler\":0}],"
    "\"samplers\":[{\"wrapS\":33071,\"magFilter\":9728}],"
    "\"materials\":[{},{\"pbrMetallicRoughness\":{\"metallicFactor\":0.25,"
    "\"baseColorTexture\":{\"index\":1},\"metallicRoughnessTexture\":{\"index\":0}},"
    "\"normalTexture\":{\"index\":1,\"scale\":2},\"occlusionTexture\":{\"index\":0,\"strength\":0.5},"
    "\"emissiveTexture\":{\"index\":1}}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]},"
    "{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"material\":0},"
    "{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1},\"material\":1}]}],"
    "\"extras\":{\"material\":-1,\"primitives\":false}}";


/* EN: Build an original GLB from json with two opaque image labels. Return the
 * owned buffer and its exact wire size through size, or fail the test.
 * RU: Создать собственный GLB из json с двумя метками изображений. Вернуть
 * владеющий буфер и его точную длину через size либо завершить тест с ошибкой. */
static void *build(const char *json, size_t *size)
{
    unsigned char bin[67] = {0};
    void *bytes = NULL;
    bin[14] = 128;
    bin[15] = 63;
    bin[30] = 128;
    bin[31] = 63;
    bin[46] = 128;
    bin[47] = 63;
    bin[58] = 128;
    bin[59] = 63;
    memcpy(bin + 60, "BASEAUX", 7);
    CHECK(modelio_glb_encode(json, strlen(json), bin, sizeof(bin), BUDGET, &bytes, size) == MODELIO_GLB_OK);
    return bytes;
}


/* EN: Check that the selected call fails with expected status and does not
 * overwrite any byte of out, including the mesh pointer.
 * RU: Проверить ожидаемую ошибку и сохранение каждого байта выхода,
 * включая указатель на сетку. */
static void rejected(const void *bytes, size_t size, size_t mesh, size_t primitive,
    size_t limit, modelio_glb_status expected)
{
    modelio_gltf_surface out;
    unsigned char saved[sizeof(out)];
    memset(&out, 0x5a, sizeof(out));
    memcpy(saved, &out, sizeof(out));
    CHECK(modelio_gltf_decode_surface(bytes, size, mesh, primitive, limit, &out) == expected);
    CHECK(!memcmp(saved, &out, sizeof(out)));
}


/* EN: Replace one field of the original fixture, verify rejection, release
 * GLB storage. expected distinguishes malformed and unsupported records.
 * RU: Заменить поле исходного примера, проверить отказ, освободить GLB.
 * expected различает ошибочные и неподдерживаемые записи. */
static void changed(const char *before, const char *after, modelio_glb_status expected)
{
    char json[sizeof(fixture) + 128];
    const char *at = strstr(fixture, before);
    size_t size;
    void *bytes;
    int count;
    CHECK(at != NULL);
    count = snprintf(json, sizeof(json), "%.*s%s%s", (int)(at - fixture), fixture, after, at + strlen(before));
    CHECK(count > 0 && (size_t)count < sizeof(json));
    bytes = build(json, &size);
    rejected(bytes, size, 1, 1, BUDGET, expected);
    modelio_glb_free_bytes(bytes);
}


/* EN: Check the lowest successful budget for this GLB on the current ABI.
 * RU: Найти и проверить минимальный проходящий бюджет GLB для текущего ABI. */
static void boundary(const void *bytes, size_t size)
{
    size_t low = 0;
    size_t high = BUDGET;
    modelio_gltf_surface out;
    while (high - low > 1) {
        size_t mid = low + (high - low) / 2;
        modelio_glb_status status = modelio_gltf_decode_surface(bytes, size, 1, 1, mid, &out);
        if (status == MODELIO_GLB_OK) {
            modelio_gltf_free(out.mesh);
            high = mid;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT);
            low = mid;
        }
    }
    rejected(bytes, size, 1, 1, low, MODELIO_GLB_LIMIT);
    CHECK(modelio_gltf_decode_surface(bytes, size, 1, 1, high, &out) == MODELIO_GLB_OK);
    modelio_gltf_free(out.mesh);
}


/* EN: Compare absent and explicit empty materials, including missing maps.
 * RU: Сопоставить отсутствующий и явно пустой материал, включая пустые карты. */
static void defaults(const void *bytes, size_t size)
{
    size_t i;
    for (i = 0; i < 2; ++i) {
        modelio_gltf_surface s;
        CHECK(modelio_gltf_decode_surface(bytes, size, i, 0, BUDGET, &s) == MODELIO_GLB_OK);
        CHECK(s.mesh->has_material == i && !s.mesh->has_texcoords);
        CHECK(s.material.base_color[0] == 1 && s.material.base_color[3] == 1);
        CHECK(s.material.metallic == 1 && s.material.roughness == 1 && s.material.alpha_cutoff == 0.5f);
        CHECK(s.material.normal_scale == 1 && s.material.occlusion_strength == 1);
        CHECK(s.material.alpha_mode == MODELIO_GLTF_OPAQUE && !s.material.double_sided);
        CHECK(!s.base_color.image.data && !s.metallic_roughness.image.data && !s.normal.image.data);
        CHECK(!s.emissive.image.data && !s.occlusion.image.data);
        CHECK(s.occlusion.texture.image_index == MODELIO_GLTF_NO_INDEX);
        CHECK(s.normal.image.buffer_view_index == MODELIO_GLTF_NO_INDEX);
        CHECK(s.material.emissive_texture.texture_index == MODELIO_GLTF_NO_INDEX);
        modelio_gltf_free(s.mesh);
    }
}


/* EN: Verify complete binding, borrowed offsets, selectors, atomic rejection
 * and resource lifetime. Return zero only after every check succeeds.
 * RU: Проверить связи, смещения срезов, индексы, атомарные отказы и время
 * жизни ресурсов. Вернуть ноль только после всех успешных проверок. */
int main(void)
{
    size_t size;
    void *bytes = build(fixture, &size);
    modelio_glb_info info;
    modelio_gltf_surface s;
    CHECK(modelio_glb_probe(bytes, size, &info) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_surface(bytes, size, 1, 1, BUDGET, &s) == MODELIO_GLB_OK);
    CHECK(s.mesh->has_material && s.mesh->material_index == 1 && s.mesh->has_texcoords);
    CHECK(s.mesh->vertices[1].position[0] == 1 && s.mesh->vertices[2].texcoord[1] == 1);
    CHECK(s.material.metallic == 0.25f && s.material.normal_scale == 2);
    CHECK(s.material.occlusion_strength == 0.5f && s.material.base_color_texture.texture_index == 1);
    CHECK(s.base_color.image.data == (const unsigned char *)bytes + info.bin_offset + 60);
    CHECK(s.base_color.image.type == MODELIO_GLTF_IMAGE_PNG && s.base_color.image.size == 4);
    CHECK(s.base_color.texture.wrap_s == MODELIO_GLTF_WRAP_CLAMP_TO_EDGE);
    CHECK(s.base_color.texture.mag_filter == MODELIO_GLTF_FILTER_NEAREST);
    CHECK(s.normal.image.data == s.base_color.image.data && s.emissive.image.data == s.base_color.image.data);
    CHECK(s.occlusion.image.data == s.metallic_roughness.image.data);
    CHECK(s.occlusion.image.type == MODELIO_GLTF_IMAGE_JPEG && s.occlusion.image.size == 3);
    CHECK(s.occlusion.texture.wrap_s == MODELIO_GLTF_WRAP_REPEAT);
    CHECK(s.occlusion.texture.sampler_index == MODELIO_GLTF_NO_INDEX);
    modelio_gltf_free(s.mesh);
    CHECK(!memcmp(s.base_color.image.data, "BASE", 4) && !memcmp(s.occlusion.image.data, "AUX", 3));
    CHECK(modelio_gltf_decode_surface(bytes, size, 1, 1, BUDGET, NULL) == MODELIO_GLB_ARGUMENT);
    rejected(bytes, size, 2, 0, BUDGET, MODELIO_GLB_MALFORMED);
    rejected(bytes, size, 1, 2, BUDGET, MODELIO_GLB_MALFORMED);
    rejected(bytes, size - 1, 1, 1, BUDGET, MODELIO_GLB_MALFORMED);
    defaults(bytes, size);
    boundary(bytes, size);
    modelio_glb_free_bytes(bytes);
    changed("\"material\":1", "\"material\":1,\"material\":0", MODELIO_GLB_MALFORMED);
    changed("\"material\":1", "\"material\":2", MODELIO_GLB_MALFORMED);
    changed("\"count\":3", "\"count\":3,\"count\":3", MODELIO_GLB_MALFORMED);
    changed("\"index\":1", "\"index\":false", MODELIO_GLB_MALFORMED);
    changed("\"index\":1", "\"index\":2", MODELIO_GLB_MALFORMED);
    changed(",\"TEXCOORD_0\":1", "", MODELIO_GLB_MALFORMED);
    changed("\"index\":1", "\"index\":1,\"texCoord\":1", MODELIO_GLB_UNSUPPORTED);
    changed("\"wrapS\":33071", "\"wrapS\":33072", MODELIO_GLB_MALFORMED);
    changed("\"source\":1", "\"source\":2", MODELIO_GLB_MALFORMED);
    changed("\"source\":1", "", MODELIO_GLB_UNSUPPORTED);
    changed("\"bufferView\":3", "\"uri\":\"remote.jpg\"", MODELIO_GLB_UNSUPPORTED);
    changed("\"byteOffset\":64", "\"byteOffset\":65", MODELIO_GLB_MALFORMED);
    changed("\"mimeType\":\"image/jpeg\"", "\"mimeType\":\"image/webp\"", MODELIO_GLB_UNSUPPORTED);
    changed("\"emissiveTexture\":{\"index\":1}", "\"emissiveTexture\":{\"index\":1,\"texCoord\":2}",
        MODELIO_GLB_UNSUPPORTED);
    return 0;
}
