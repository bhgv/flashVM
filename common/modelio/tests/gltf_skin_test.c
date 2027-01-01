/* Copyright (c) 2027 bhgv
 * EN: Construct one triangle and a translated two-bone palette without binary fixtures.
 * RU: Построить треугольник и две кости с переносом без двоичных примеров.
 */
#include "modelio/gltf_skin.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(test) do { \
    if (!(test)) { \
        fprintf(stderr, "skin line %d failed: %s\n", __LINE__, #test); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* EN/RU: Independent layout oracle / Независимое описание размещения. */
static const char layout[] =
    "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":224}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36},"
    "{\"buffer\":0,\"byteOffset\":36,\"byteLength\":12},"
    "{\"buffer\":0,\"byteOffset\":48,\"byteLength\":48},"
    "{\"buffer\":0,\"byteOffset\":96,\"byteLength\":128}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
    "{\"bufferView\":1,\"componentType\":5121,\"count\":3,\"type\":\"VEC4\"},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":3,\"type\":\"VEC4\"},"
    "{\"bufferView\":3,\"componentType\":5126,\"count\":2,\"type\":\"MAT4\"}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"JOINTS_0\":1,\"WEIGHTS_0\":2}}]}],"
    "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"name\":\"body\",\"children\":[2]},"
    "{\"name\":\"ear\",\"translation\":[1,0,0]}],"
    "\"skins\":[{\"joints\":[1,2],\"skeleton\":1,\"inverseBindMatrices\":3}],"
    "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0}";


/* EN: Write ±1.0 at dst in binary32 little endian for the independent fixture.
 * RU: Записать в dst число ±1.0 в binary32 с младшим байтом первым. */
static void unit(unsigned char *dst, int negative)
{
    dst[2] = 128;
    dst[3] = negative ? 191 : 63;
}


/* EN: Pack json and bin, decode under budget and verify publication or rollback.
 * RU: Упаковать json и bin, проверить выдачу либо отказ при бюджете budget. */
static modelio_glb_status attempt(const char *json, const unsigned char *bin, size_t budget)
{
    void *glb = NULL;
    size_t size;
    modelio_gltf_skin sentinel;
    modelio_gltf_skin *skin = &sentinel;
    modelio_glb_status result;
    CHECK(modelio_glb_encode(json, strlen(json), bin, 224, 65536, &glb, &size) == MODELIO_GLB_OK);
    result = modelio_gltf_decode_skin(glb, size, budget, &skin);
    modelio_glb_free_bytes(glb);
    if (result == MODELIO_GLB_OK) {
        CHECK(skin != &sentinel && skin->joint_count == 2 && !skin->image.data);
        CHECK(!strcmp(skin->joints[1].name, "ear") && skin->joints[1].parent == 0);
        CHECK(skin->mesh->index_count == 3 && skin->mesh->indices[2] == 2);
        CHECK(skin->links[2].joint[0] == 1 && skin->links[2].weight[0] == 1);
        modelio_gltf_skin_free(skin);
    } else {
        CHECK(skin == &sentinel);
    }
    return result;
}


#include "gltf_motion_test.inc"


/* EN: Locate the exact allocation threshold and perturb each independent stream.
 * RU: Найти точную границу памяти и проверить ошибки каждого потока. */
int main(void)
{
    unsigned char bin[224] = {0};
    char changed[sizeof(layout)];
    size_t low = 0, high = 65536, i;
    unit(bin+12, 0);
    unit(bin+28, 0);
    bin[44] = 1;
    for (i = 0; i < 3; ++i) {
        unit(bin+48+16*i, 0);
    }
    for (i = 0; i < 4; ++i) {
        unit(bin+96+20*i, 0);
        unit(bin+160+20*i, 0);
    }
    unit(bin+208, 1);
    motion_cases(bin+96);
    CHECK(attempt(layout, bin, high) == MODELIO_GLB_OK);
    while (high-low > 1) {
        size_t mid = low+(high-low)/2;
        modelio_glb_status result = attempt(layout, bin, mid);
        if (result == MODELIO_GLB_OK) {
            high = mid;
        } else {
            CHECK(result == MODELIO_GLB_LIMIT);
            low = mid;
        }
    }
    CHECK(attempt(layout, bin, high) == MODELIO_GLB_OK);
    CHECK(attempt(layout, bin, high-1) == MODELIO_GLB_LIMIT);
    bin[47] = 2;
    CHECK(attempt(layout, bin, high) == MODELIO_GLB_MALFORMED);
    bin[47] = 0;
    bin[51] = 0;
    CHECK(attempt(layout, bin, high) == MODELIO_GLB_MALFORMED);
    bin[51] = 63;
    bin[211] = 63;
    CHECK(attempt(layout, bin, high) == MODELIO_GLB_MALFORMED);
    bin[211] = 191;
    strcpy(changed, layout);
    strstr(changed, "[1,2]")[3] = '1';
    CHECK(attempt(changed, bin, high) != MODELIO_GLB_OK);
    modelio_gltf_skin_free(NULL);
    puts("GLB skin and exact budget PASS");
    return EXIT_SUCCESS;
}
