/* Copyright (c) 2027 bhgv
 * EN: Two bones, two keys and two independent local channels.
 * RU: Две кости, два ключа и два независимых локальных канала.
 */
#include "modelio/gltf_motion.h"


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
