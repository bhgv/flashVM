/* Copyright (c) 2026 bhgv
 * EN: Static GLB scene metadata, checked transform composition and rollback.
 * RU: Метаданные статической GLB-сцены, композиция преобразований и откат.
 */
#include "modelio/gltf.h"
#include <math.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"scene:%d: %s\n",__LINE__,#expr); exit(EXIT_FAILURE); } } while (0)

static const char scene_json[] = /* Original two-scene fixture / Исходные две сцены. */
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"buffers\":[{\"byteLength\":36}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"}],"
    "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}},{\"attributes\":{\"POSITION\":0}}]}],"
    "\"cameras\":[{\"type\":\"perspective\",\"perspective\":{\"yfov\":1,\"znear\":0.1}}],"
    "\"nodes\":["
    "{\"children\":[1,2],\"translation\":[10,0,0],\"rotation\":[0,0,0.707106781,0.707106781],\"scale\":[2,3,4]},"
    "{\"children\":[3],\"mesh\":0,\"translation\":[1,2,3]},"
    "{\"mesh\":0,\"matrix\":[1,0,0,0,0,1,0,0,0,0,1,0,0,1,0,1]},"
    "{\"scale\":[-1,2,0],\"translation\":[0,0,1]},"
    "{\"camera\":0},"
    "{}],"
    "\"scenes\":[{\"nodes\":[5]},{\"nodes\":[4,0]}],\"scene\":1}";


/* EN: Construct GLB with original zero-valued BIN; no external resource.
 * RU: Собрать GLB с исходным нулевым BIN без внешнего ресурса. */
static void fixture(const char *json, void **bytes, size_t *size)
{
    static const unsigned char bin[36] = {0};
    CHECK(modelio_glb_encode(json,strlen(json),bin,sizeof(bin),65536,bytes,size) == MODELIO_GLB_OK);
}


/* EN: Decode temporary GLB, destroy bytes before result inspection.
 * RU: Декодировать временный GLB, удалить байты до проверки результата. */
static modelio_glb_status decode(const char *json, size_t selector,
    size_t cap, modelio_gltf_scene **out)
{
    void *bytes;
    size_t size;
    modelio_glb_status status;
    fixture(json,&bytes,&size);
    status = modelio_gltf_decode_scene(bytes,size,selector,cap,out);
    modelio_glb_free_bytes(bytes);
    return status;
}


/* EN: Compare independent expected matrix components at float tolerance.
 * RU: Сравнить независимые ожидаемые компоненты с допуском float. */
static void matrix(const float actual[16], const float expected[16])
{
    size_t i;
    for (i = 0; i < 16; ++i) {
        CHECK(fabs((double)actual[i]-expected[i]) < 0.00001);
    }
}


/* EN: Select default and explicit scene, BFS order, parent composition,
 * camera and shared mesh reference with real primitive decode.
 * RU: Default и явная сцены, порядок BFS, композиция parent, камера
 * и общий меш с реальным декодированием примитива. */
static void positive(void)
{
    static const float root[] = {0,2,0,0,-3,0,0,0,0,0,4,0,10,0,0,1};
    static const float child[] = {0,2,0,0,-3,0,0,0,0,0,4,0,4,2,12,1};
    static const float sibling[] = {0,2,0,0,-3,0,0,0,0,0,4,0,7,0,0,1};
    static const float grandchild[] = {0,-2,0,0,-6,0,0,0,0,0,0,0,4,2,16,1};
    static const float identity[] = {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    static const float local_child[] = {1,0,0,0,0,1,0,0,0,0,1,0,1,2,3,1};
    modelio_gltf_scene *scene = NULL;
    modelio_gltf_mesh *mesh = NULL;
    void *bytes;
    size_t size;
    fixture(scene_json,&bytes,&size);
    CHECK(modelio_gltf_decode_scene(bytes,size,MODELIO_GLTF_NO_INDEX,65536,&scene) == MODELIO_GLB_OK);
    CHECK(scene->scene_index == 1 && scene->node_count == 5);
    CHECK(scene->nodes[0].node_index == 4 && scene->nodes[0].parent == MODELIO_GLTF_NO_INDEX &&
        scene->nodes[0].camera_index == 0 && scene->nodes[0].mesh_index == MODELIO_GLTF_NO_INDEX);
    CHECK(scene->nodes[1].node_index == 0 && scene->nodes[1].parent == MODELIO_GLTF_NO_INDEX);
    CHECK(scene->nodes[2].node_index == 1 && scene->nodes[2].parent == 1 &&
        scene->nodes[2].mesh_index == 0 && scene->nodes[2].primitive_count == 2);
    CHECK(scene->nodes[3].node_index == 2 && scene->nodes[3].parent == 1 &&
        scene->nodes[3].mesh_index == 0 && scene->nodes[3].primitive_count == 2);
    CHECK(scene->nodes[4].node_index == 3 && scene->nodes[4].parent == 2 &&
        scene->nodes[4].camera_index == MODELIO_GLTF_NO_INDEX);
    CHECK(modelio_gltf_decode_primitive(bytes,size,scene->nodes[2].mesh_index,1,65536,&mesh) == MODELIO_GLB_OK);
    CHECK(mesh->vertex_count == 3 && mesh->index_count == 3);
    modelio_gltf_free(mesh);
    modelio_glb_free_bytes(bytes);
    matrix(scene->nodes[0].world,identity);
    matrix(scene->nodes[1].local,root);
    matrix(scene->nodes[2].local,local_child);
    matrix(scene->nodes[2].world,child);
    matrix(scene->nodes[3].world,sibling);
    matrix(scene->nodes[4].world,grandchild);
    modelio_gltf_scene_free(scene);
    scene = NULL;
    CHECK(decode(scene_json,0,65536,&scene) == MODELIO_GLB_OK);
    CHECK(scene->scene_index == 0 && scene->node_count == 1 && scene->nodes[0].node_index == 5);
    matrix(scene->nodes[0].world,identity);
    modelio_gltf_scene_free(scene);
    modelio_gltf_scene_free(NULL);
}


/* EN: Require selected error and unchanged output sentinel.
 * RU: Проверить точный статус ошибки и неизменный выход. */
static void reject(const char *json, size_t selector, modelio_glb_status expected)
{
    modelio_gltf_scene sentinel;
    modelio_gltf_scene *out = &sentinel;
    modelio_glb_status status = decode(json,selector,65536,&out);
    if (status != expected) {
        fprintf(stderr,"expected %d, got %d: %s\n",expected,status,json);
        exit(EXIT_FAILURE);
    }
    CHECK(out == &sentinel);
}


/* EN: Build a minimal original scene with supplied node/root arrays.
 * RU: Собрать минимальную сцену с заданными массивами узлов и корней. */
static void minimal(char *json, size_t capacity, const char *nodes, const char *roots)
{
    int n = snprintf(json,capacity,"{\"asset\":{\"version\":\"2.0\"},\"nodes\":%s,\"scenes\":[{\"nodes\":%s}],\"scene\":0}",nodes,roots);
    CHECK(n >= 0 && (size_t)n < capacity);
}


/* EN: Invalid static syntax/links, checked quaternion and world overflow.
 * RU: Неверный синтаксис/связи, проверка кватерниона и переполнения world. */
static void negative(void)
{
    static const char *const malformed[][2] = {
        {"[{}]","[0,0]"}, {"[{}]","[true]"}, {"[{}]","[-1]"},
        {"[{}]","[0.0]"}, {"[{}]","[1]"}, {"[{\"children\":[0]}]","[0]"},
        {"[{\"children\":[1]},{}]","[1]"},
        {"[{\"children\":[2]},{\"children\":[2]},{}]","[0,1]"},
        {"[{\"children\":[true]},{}]","[0]"},
        {"[{\"mesh\":-1}]","[0]"}, {"[{\"translation\":[true,0,0]}]","[0]"},
        {"[{\"translation\":[1e1000,0,0]}]","[0]"}, {"[{\"translation\":[0,0]}]","[0]"},
        {"[{\"translation\":[0,0,0],\"translation\":[1,2,3]}]","[0]"},
        {"[{\"rotation\":[0,0,0,0]}]","[0]"}, {"[{\"rotation\":[1,1,1,1]}]","[0]"},
        {"[{\"matrix\":[1,0,0,2,0,1,0,0,0,0,1,0,0,0,0,1]}]","[0]"},
        {"[{\"matrix\":[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1],\"scale\":[1,1,1]}]","[0]"},
        {"[{\"children\":[1],\"scale\":[1e38,1,1]},{\"scale\":[10,1,1]}]","[0]"}
    };
    char json[512];
    size_t i;
    for (i = 0; i < sizeof(malformed)/sizeof(malformed[0]); ++i) {
        minimal(json,sizeof(json),malformed[i][0],malformed[i][1]);
        reject(json,0,MODELIO_GLB_MALFORMED);
    }
    minimal(json,sizeof(json),"[{\"translatio\\u006e\":[1,2,3]}]","[0]");
    reject(json,0,MODELIO_GLB_UNSUPPORTED);
    minimal(json,sizeof(json),"[{\"weights\":[1]}]","[0]");
    reject(json,0,MODELIO_GLB_UNSUPPORTED);
    reject(scene_json,2,MODELIO_GLB_ARGUMENT);
    reject("{\"asset\":{\"version\":\"2.0\"},\"nodes\":[{}],\"scenes\":[{\"nodes\":[0]}]}",MODELIO_GLTF_NO_INDEX,MODELIO_GLB_ARGUMENT);
    reject("{\"asset\":{\"version\":\"2.0\"},\"nodes\":[{}],\"scenes\":[{\"nodes\":[0]}],\"scene\":true}",0,MODELIO_GLB_MALFORMED);
}


/* EN: Exact caller cap boundary by binary search of live parser/work/result
 * allocations, empty scene and metadata-only GLB (no BIN required).
 * RU: Точная граница бюджета поиском, пустая сцена и GLB только с JSON. */
static void budgets(void)
{
    modelio_gltf_scene sentinel;
    modelio_gltf_scene *out = &sentinel;
    size_t lo = 0, hi = 65536, size;
    void *bytes;
    static const char empty[] = "{\"asset\":{\"version\":\"2.0\"},\"scenes\":[{}],\"scene\":0}";
    while (lo < hi) {
        size_t mid = lo + (hi-lo)/2;
        modelio_glb_status status = decode(scene_json,1,mid,&out);
        if (status == MODELIO_GLB_OK) {
            modelio_gltf_scene_free(out);
            out = &sentinel;
            hi = mid;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT && out == &sentinel);
            lo = mid+1;
        }
    }
    CHECK(lo > 0 && decode(scene_json,1,lo-1,&out) == MODELIO_GLB_LIMIT && out == &sentinel);
    CHECK(decode(scene_json,1,lo,&out) == MODELIO_GLB_OK);
    modelio_gltf_scene_free(out);
    CHECK(modelio_glb_encode(empty,strlen(empty),NULL,0,65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_scene(bytes,size,MODELIO_GLTF_NO_INDEX,65536,&out) == MODELIO_GLB_OK);
    CHECK(out->node_count == 0 && out->nodes == NULL);
    modelio_gltf_scene_free(out);
    modelio_glb_free_bytes(bytes);
}


/* EN: A flat JSON array encodes a deep hierarchy without recursive C
 * traversal. Root-to-leaf translation must accumulate exactly.
 * RU: Плоский массив JSON описывает глубокую иерархию без рекурсии C;
 * перенос от корня до листа точно накапливается. */
static void deep(void)
{
    const size_t count = 2048;
    const size_t cap = count*80;
    char *json = (char *)malloc(cap);
    size_t i, n;
    int written;
    void *bytes;
    size_t size;
    modelio_gltf_scene *scene = NULL;
    CHECK(json != NULL);
    written = snprintf(json,cap,"{\"asset\":{\"version\":\"2.0\"},\"nodes\":[");
    CHECK(written >= 0);
    n = (size_t)written;
    for (i = 0; i+1 < count; ++i) {
        written = snprintf(json+n,cap-n,"{\"children\":[%lu],\"translation\":[1,0,0]},",
            (unsigned long)(i+1));
        CHECK(written >= 0 && (size_t)written < cap-n);
        n += (size_t)written;
    }
    written = snprintf(json+n,cap-n,"{\"translation\":[1,0,0]}],\"scenes\":[{\"nodes\":[0]}]}");
    CHECK(written >= 0 && (size_t)written < cap-n);
    n += (size_t)written;
    CHECK(modelio_glb_encode(json,n,NULL,0,cap,&bytes,&size) == MODELIO_GLB_OK);
    free(json);
    CHECK(modelio_gltf_decode_scene(bytes,size,0,8u*1024u*1024u,&scene) == MODELIO_GLB_OK);
    modelio_glb_free_bytes(bytes);
    CHECK(scene->node_count == count && scene->nodes[0].parent == MODELIO_GLTF_NO_INDEX);
    for (i = 1; i < count; ++i) {
        CHECK(scene->nodes[i].parent == i-1 && scene->nodes[i].node_index == i &&
            scene->nodes[i].world[12] == (float)(i+1));
    }
    modelio_gltf_scene_free(scene);
}


/* EN: Execute all static scene regressions. RU: Все регрессии статической сцены. */
int main(void)
{
    (void)setlocale(LC_NUMERIC,""); /* Exercise caller locale / Локаль вызывающего. */
    positive();
    negative();
    budgets();
    deep();
    puts("ModelIO glTF scene: BFS, shared meshes, TRS, matrices, cap and rejection PASS");
    return EXIT_SUCCESS;
}
