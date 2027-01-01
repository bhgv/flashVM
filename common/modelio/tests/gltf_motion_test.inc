/* Copyright (c) 2027 bhgv
 * EN: Two bones, two keys and two independent local channels.
 * RU: Две кости, два ключа и два независимых локальных канала.
 */
#include "modelio/gltf_motion.h"
#include <stdint.h>


static const char animated[] =
    "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":192}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":128},"
    "{\"buffer\":0,\"byteOffset\":128,\"byteLength\":8},"
    "{\"buffer\":0,\"byteOffset\":136,\"byteLength\":24},"
    "{\"buffer\":0,\"byteOffset\":160,\"byteLength\":32}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":2,\"type\":\"MAT4\"},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[0],\"max\":[1]},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"},"
    "{\"bufferView\":3,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":2}}]}],"
    "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"name\":\"body\",\"children\":[2]},"
    "{\"name\":\"ear\",\"translation\":[1,0,0]}],"
    "\"skins\":[{\"joints\":[1,2],\"skeleton\":1,\"inverseBindMatrices\":0}],"
    "\"animations\":[{\"samplers\":[{\"input\":1,\"output\":2},{\"input\":1,\"output\":3,\"interpolation\":\"LINEAR\"}],"
    "\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"translation\"}},"
    "{\"sampler\":1,\"target\":{\"node\":2,\"path\":\"rotation\"}}]}],"
    "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0}";


static const char independent[] =
    "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":200}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":128},"
    "{\"buffer\":0,\"byteOffset\":128,\"byteLength\":8},"
    "{\"buffer\":0,\"byteOffset\":136,\"byteLength\":24},"
    "{\"buffer\":0,\"byteOffset\":160,\"byteLength\":32},"
    "{\"buffer\":0,\"byteOffset\":192,\"byteLength\":8}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":2,\"type\":\"MAT4\"},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[2],\"max\":[4]},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"},"
    "{\"bufferView\":3,\"componentType\":5126,\"count\":2,\"type\":\"VEC4\"},"
    "{\"bufferView\":4,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[1],\"max\":[3]}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":2}}]}],"
    "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"name\":\"body\",\"children\":[2]},"
    "{\"name\":\"ear\",\"translation\":[1,0,0]}],"
    "\"skins\":[{\"joints\":[1,2],\"skeleton\":1,\"inverseBindMatrices\":0}],"
    "\"animations\":[{\"samplers\":[{\"input\":1,\"output\":2,\"interpolation\":\"LINEAR\"},{\"input\":4,\"output\":3,\"interpolation\":\"LINEAR\"}],"
    "\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"translation\"}},"
    "{\"sampler\":1,\"target\":{\"node\":1,\"path\":\"rotation\"}}]}],"
    "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0}";


static const char splines[] =
    "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":312}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":128},"
    "{\"buffer\":0,\"byteOffset\":128,\"byteLength\":8},"
    "{\"buffer\":0,\"byteOffset\":136,\"byteLength\":72},"
    "{\"buffer\":0,\"byteOffset\":208,\"byteLength\":96},"
    "{\"buffer\":0,\"byteOffset\":304,\"byteLength\":8}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":2,\"type\":\"MAT4\"},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[2],\"max\":[4]},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":6,\"type\":\"VEC3\"},"
    "{\"bufferView\":3,\"componentType\":5126,\"count\":6,\"type\":\"VEC4\"},"
    "{\"bufferView\":4,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[1],\"max\":[3]}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":2}}]}],"
    "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"name\":\"body\",\"children\":[2]},"
    "{\"name\":\"ear\",\"translation\":[1,0,0]}],"
    "\"skins\":[{\"joints\":[1,2],\"skeleton\":1,\"inverseBindMatrices\":0}],"
    "\"animations\":[{\"samplers\":[{\"input\":1,\"output\":2,\"interpolation\":\"CUBICSPLINE\"},{\"input\":4,\"output\":3,\"interpolation\":\"CUBICSPLINE\"}],"
    "\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"translation\"}},"
    "{\"sampler\":1,\"target\":{\"node\":1,\"path\":\"rotation\"}}]}],"
    "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0}";


static const char boundary[] =
    "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":4288}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":128},"
    "{\"buffer\":0,\"byteOffset\":128,\"byteLength\":1024},"
    "{\"buffer\":0,\"byteOffset\":1152,\"byteLength\":3072},"
    "{\"buffer\":0,\"byteOffset\":4224,\"byteLength\":16},"
    "{\"buffer\":0,\"byteOffset\":4240,\"byteLength\":4}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":2,\"type\":\"MAT4\"},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":256,\"type\":\"SCALAR\",\"min\":[0],\"max\":[255]},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":256,\"type\":\"VEC3\"},"
    "{\"bufferView\":3,\"componentType\":5126,\"count\":1,\"type\":\"VEC4\"},"
    "{\"bufferView\":4,\"componentType\":5126,\"count\":1,\"type\":\"SCALAR\",\"min\":[1],\"max\":[1]}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":2}}]}],"
    "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"name\":\"body\",\"children\":[2]},"
    "{\"name\":\"ear\",\"translation\":[1,0,0]}],"
    "\"skins\":[{\"joints\":[1,2],\"skeleton\":1,\"inverseBindMatrices\":0}],"
    "\"animations\":[{\"samplers\":[{\"input\":4,\"output\":3},{\"input\":1,\"output\":2}],"
    "\"channels\":[{\"sampler\":1,\"target\":{\"node\":1,\"path\":\"translation\"}},"
    "{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"rotation\"}}]}],"
    "\"scenes\":[{\"nodes\":[0,1]}],\"scene\":0}";


/* EN: A single rotation key inside the translation clock keeps 256 times.
 * Moving it between two keys adds a 257th time and must keep the caller's result.
 * RU: Единственный поворот в ключе переноса сохраняет 256 меток. Перенос
 * поворота между ключами даёт 257 меток и не должен менять результат. */
static void clock_limit(const unsigned char *original)
{
    char json[sizeof(boundary)+4];
    unsigned char bin[4288] = {0};
    modelio_gltf_motion *clip = NULL, *before;
    void *bytes = NULL;
    size_t i, size;
    memcpy(bin,original,128);
    for (i = 0; i < MODELIO_MOTION_KEYS; ++i) {
        float t = (float)i;
        uint32_t bits;
        size_t k;
        memcpy(&bits,&t,4);
        for (k = 0; k < 4; ++k) {
            bin[128+4*i+k] = (unsigned char)(bits>>(8*k));
        }
    }
    unit(bin+4224,0);
    unit(bin+4240,0);
    CHECK(modelio_glb_encode(boundary,strlen(boundary),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_motion(bytes,size,0,65536,&clip) == MODELIO_GLB_OK);
    modelio_glb_free_bytes(bytes);
    CHECK(clip->key_count == MODELIO_MOTION_KEYS && clip->seconds[255] == 255);
    CHECK(clip->poses[0].rotation[0] == 1 && clip->poses[510].rotation[0] == 1);
    before = clip;
    {
        const char *at = strstr(boundary,"\"min\":[1],\"max\":[1]");
        const size_t prefix = (size_t)(at-boundary);
        memcpy(json,boundary,prefix);
        strcpy(json+prefix,"\"min\":[0.5],\"max\":[0.5]");
        strcat(json,at+strlen("\"min\":[1],\"max\":[1]"));
    }
    bin[4242] = 0;
    CHECK(modelio_glb_encode(json,strlen(json),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_motion(bytes,size,0,65536,&clip) == MODELIO_GLB_LIMIT);
    CHECK(clip == before);
    modelio_glb_free_bytes(bytes);
    modelio_gltf_motion_free(clip);
}


/* EN: Intersect translation keys [2,4] with rotation keys [1,3].
 * End holds must not inherit the endpoint derivatives. Splitting a
 * quaternion curve keeps both the length and the unnormalized slope.
 * RU: Пересечь ключи переноса [2,4] и поворота [1,3]. При удержании
 * обнулить производные. При разделении кривой поворота хранить длину
 * и ненормированную производную. */
static void cubic_clocks(const unsigned char *original)
{
    unsigned char bin[312] = {0};
    modelio_gltf_motion *clip = NULL, *preserved;
    size_t size, low = 0, high = 65536;
    void *bytes = NULL;
    memcpy(bin,original,128);
    bin[131] = 64;
    bin[134] = 128;
    bin[135] = 64;
    unit(bin+304,0);
    bin[310] = 64;
    bin[311] = 64;
    unit(bin+136,0);
    unit(bin+160,0);
    unit(bin+184,0);
    unit(bin+196,0);
    unit(bin+236,0);
    unit(bin+272,0);
    CHECK(modelio_glb_encode(splines,strlen(splines),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_motion(bytes,size,0,65536,&clip) == MODELIO_GLB_OK);
    CHECK(clip->key_count == 5 && clip->curves && clip->cubic[0] == 3 && !clip->cubic[1]);
    CHECK(!clip->step[0] && clip->poses[6].translation[0] == 0.75f);
    CHECK(clip->curves[4].incoming.translation[0] == 0 && clip->curves[4].outgoing.translation[0] == 1);
    CHECK(clip->curves[6].incoming.translation[0] == 0.5f && clip->curves[6].outgoing.translation[0] == 0.5f);
    CHECK(clip->curves[8].outgoing.translation[0] == 0 && clip->poses[8].translation[0] == 1);
    CHECK(clip->curves[4].magnitude > 0.7071f && clip->curves[4].magnitude < 0.7072f);
    CHECK(clip->poses[4].rotation[0] > 0.7071f && clip->poses[4].rotation[0] < 0.7072f);
    CHECK(clip->curves[4].incoming.rotation[0] == 0.75f && clip->curves[4].outgoing.rotation[3] == -0.75f);
    preserved = clip;
    while (high-low > 1) {
        size_t mid = low+(high-low)/2;
        modelio_glb_status status = modelio_gltf_decode_motion(bytes,size,0,mid,&clip);
        if (status == MODELIO_GLB_OK) {
            modelio_gltf_motion_free(clip);
            clip = preserved;
            high = mid;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT && clip == preserved);
            low = mid;
        }
    }
    modelio_glb_free_bytes(bytes);
    bin[139] = 127;
    bin[138] = 128;
    CHECK(modelio_glb_encode(splines,strlen(splines),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_motion(bytes,size,0,65536,&clip) == MODELIO_GLB_MALFORMED && clip == preserved);
    modelio_glb_free_bytes(bytes);
    memset(bin+136,0,4);
    memset(bin+272,0,4);
    unit(bin+284,1);
    CHECK(modelio_glb_encode(splines,strlen(splines),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_motion(bytes,size,0,65536,&clip) == MODELIO_GLB_MALFORMED && clip == preserved);
    modelio_glb_free_bytes(bytes);
    modelio_gltf_motion_free(preserved);
}


/* EN: Merge [2,4] and [1,3]. Confirm independent holds, midpoint SLERP,
 * constant endpoints and exact changes on joint zero. Padding is valid JSON.
 * RU: Слить [2,4] и [1,3]. Проверить удержание, SLERP в середине, границы
 * и переключение каждого канала нулевой кости. Пробелы допустимы в JSON. */
static void mixed_clocks(const unsigned char *original)
{
    char json[sizeof(independent)];
    unsigned char bin[200];
    unsigned mask;
    memcpy(bin,original,192);
    memset(bin+128,0,8);
    bin[131] = 64;
    bin[134] = 128;
    bin[135] = 64;
    memset(bin+192,0,8);
    unit(bin+192,0);
    bin[198] = 64;
    bin[199] = 64;
    for (mask = 0; mask < 4; ++mask) {
        modelio_gltf_motion *clip = NULL;
        void *bytes = NULL;
        size_t size;
        char *first, *second;
        float half = mask & MODELIO_STEP_ROTATION ? 0.0f : 0.70710678f;
        strcpy(json,independent);
        first = strstr(json,"\"LINEAR\"");
        second = strstr(first+1,"\"LINEAR\"");
        if (mask & MODELIO_STEP_TRANSLATION) {
            memcpy(first,"\"STEP\"  ",8);
        }
        if (mask & MODELIO_STEP_ROTATION) {
            memcpy(second,"\"STEP\"  ",8);
        }
        CHECK(modelio_glb_encode(json,strlen(json),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
        CHECK(modelio_gltf_decode_motion(bytes,size,0,65536,&clip) == MODELIO_GLB_OK);
        modelio_glb_free_bytes(bytes);
        CHECK(clip->key_count == 5 && clip->seconds[0] == 0 && clip->seconds[1] == 1);
        CHECK(clip->seconds[2] == 2 && clip->seconds[3] == 3 && clip->seconds[4] == 4);
        CHECK(clip->step[0] == mask && !clip->step[1]);
        CHECK(clip->poses[0].rotation[3] == 1 && clip->poses[2].rotation[3] == 1);
        CHECK(clip->poses[4].rotation[0] >= half-0.00001f && clip->poses[4].rotation[0] <= half+0.00001f);
        CHECK(clip->poses[6].rotation[0] == 1 && clip->poses[8].rotation[0] == 1);
        CHECK(clip->poses[4].translation[1] == 0 && clip->poses[8].translation[1] == 1);
        CHECK(clip->poses[6].translation[1] == (mask & MODELIO_STEP_TRANSLATION ? 0 : 0.5f));
        CHECK(clip->poses[7].translation[0] == 1 && clip->poses[7].rotation[3] == 1);
        modelio_gltf_motion_free(clip);
    }
}


/* EN: Drop input before inspecting the independent pose data.
 * RU: Освободить исходный буфер до проверки независимых поз. */
static modelio_glb_status read_clip(const char *json, const unsigned char *bin, size_t index, size_t limit)
{
    modelio_gltf_motion sentinel;
    modelio_gltf_motion *clip = &sentinel;
    modelio_glb_status status;
    void *bytes = NULL;
    size_t size;
    CHECK(modelio_glb_encode(json,strlen(json),bin,192,65536,&bytes,&size) == MODELIO_GLB_OK);
    status = modelio_gltf_decode_motion(bytes,size,index,limit,&clip);
    modelio_glb_free_bytes(bytes);
    if (status == MODELIO_GLB_OK) {
        CHECK(clip != &sentinel && clip->joint_count == 2 && clip->key_count == 2);
        CHECK(clip->seconds[0] == 0 && clip->seconds[1] == 1 && clip->joints[1].parent == 0);
        CHECK(!strcmp(clip->joints[1].name,"ear") && clip->poses[1].rotation[3] == 1);
        CHECK(clip->poses[2].translation[1] == 1 && clip->poses[2].rotation[3] == 1);
        CHECK(clip->poses[3].translation[0] == 1 && clip->poses[3].rotation[0] == 1);
        modelio_gltf_motion_free(clip);
    } else {
        CHECK(clip == &sentinel);
    }
    return status;
}


/* EN: Exercise index, timeline, interpolation, quaternion and allocation failures.
 * RU: Ошибки индекса, шкалы времени, интерполяции, кватерниона и лимита памяти. */
static void motion_cases(const unsigned char *matrices)
{
    unsigned char bin[192] = {0};
    char changed[sizeof(animated)];
    size_t low = 0, high = 65536;
    memcpy(bin,matrices,128);
    unit(bin+132,0);
    unit(bin+152,0);
    unit(bin+172,0);
    unit(bin+176,0);
    mixed_clocks(bin);
    cubic_clocks(bin);
    clock_limit(bin);
    CHECK(read_clip(animated,bin,0,high) == MODELIO_GLB_OK);
    CHECK(read_clip(animated,bin,1,high) == MODELIO_GLB_ARGUMENT);
    while (high-low > 1) {
        size_t mid = low+(high-low)/2;
        modelio_glb_status status = read_clip(animated,bin,0,mid);
        if (status == MODELIO_GLB_OK) {
            high = mid;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT);
            low = mid;
        }
    }
    CHECK(read_clip(animated,bin,0,high) == MODELIO_GLB_OK);
    CHECK(read_clip(animated,bin,0,high-1) == MODELIO_GLB_LIMIT);
    unit(bin+128,0);
    CHECK(read_clip(animated,bin,0,high) == MODELIO_GLB_MALFORMED);
    memset(bin+128,0,4);
    unit(bin+180,0);
    CHECK(read_clip(animated,bin,0,high) == MODELIO_GLB_MALFORMED);
    memset(bin+180,0,4);
    strcpy(changed,animated);
    memcpy(strstr(changed,"LINEAR"),"SMOOTH",6);
    CHECK(read_clip(changed,bin,0,high) == MODELIO_GLB_MALFORMED);
    strcpy(changed,animated);
    strstr(changed,"\"node\":2")[7] = '0';
    CHECK(read_clip(changed,bin,0,high) == MODELIO_GLB_UNSUPPORTED);
    strcpy(changed,animated);
    strstr(changed,"\"output\":3")[9] = '2';
    CHECK(read_clip(changed,bin,0,high) == MODELIO_GLB_UNSUPPORTED);
    modelio_gltf_motion_free(NULL);
}
