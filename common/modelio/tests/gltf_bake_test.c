/* Copyright (c) 2026 bhgv
 * EN: Static GLB instance transforms, normals, reflection and exact budget.
 * RU: Преобразования экземпляров GLB, нормали, отражение и точный бюджет.
 */
#include "modelio/gltf.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"bake:%d: %s\n",__LINE__,#expr); exit(EXIT_FAILURE); } } while (0)

static const float identity[16] = {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
static const float reflected[16] = {-2,0,0,0,0,3,0,0,0,0,4,0,10,5,0,1};
static const float positions[9] = {0,0,0,1,0,0,0,1,-1};
static const float normals[9] = {0,0.70710678f,0.70710678f,0,0.70710678f,0.70710678f,0,0.70710678f,0.70710678f};
static const float texcoords[6] = {0,0,1,0,0,1};
static const char json[] =
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"buffers\":[{\"byteLength\":96}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36},{\"buffer\":0,\"byteOffset\":36,\"byteLength\":36},"
    "{\"buffer\":0,\"byteOffset\":72,\"byteLength\":24}],"
    "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
    "{\"bufferView\":1,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
    "{\"bufferView\":2,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"}],"
    "\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.25,0.5,0,0.75]}}],\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,\"TEXCOORD_0\":2},\"material\":0},{\"attributes\":{\"POSITION\":0}}]}],"
    "\"nodes\":[{\"translation\":[10,5,0],\"children\":[1,2]},"
    "{\"mesh\":0,\"scale\":[-2,3,4]},{\"mesh\":0,\"translation\":[1,0,0]}],"
    "\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";


/* EN: Encode independent IEEE float32 fixture to exact little endian bytes.
 * RU: Записать независимый fixture IEEE float32 в точные LE-байты. */
static void floats(unsigned char *out, const float *values, size_t count)
{
    size_t i, j;
    CHECK(sizeof(float) == 4);
    for (i = 0; i < count; ++i) {
        uint32_t bits;
        memcpy(&bits,values+i,4);
        for (j = 0; j < 4; ++j) {
            out[4*i+j] = (unsigned char)(bits>>(8*j));
        }
    }
}


/* EN: Verify exact geometry and normal direction within float rounding.
 * RU: Проверить точную геометрию и нормаль с допуском округления float. */
static void verify(const modelio_gltf_mesh *mesh, int reflection)
{
    size_t i;
    CHECK(mesh->vertex_count == 3 && mesh->index_count == 3 &&
        mesh->has_normals && mesh->has_texcoords && mesh->has_material && mesh->material_index == 0);
    CHECK(mesh->indices[0] == 0 && mesh->indices[1] == (reflection ? 2u : 1u) &&
        mesh->indices[2] == (reflection ? 1u : 2u));
    for (i = 0; i < 3; ++i) {
        const modelio_gltf_vertex *v = mesh->vertices+i;
        const double x = reflection ? 10-2*positions[3*i] : 11+positions[3*i];
        const double y = 5+(reflection ? 3 : 1)*positions[3*i+1];
        const double z = (reflection ? 4 : 1)*positions[3*i+2];
        CHECK(fabs(v->position[0]-x) < 1e-6 && fabs(v->position[1]-y) < 1e-6 &&
            fabs(v->position[2]-z) < 1e-6);
        CHECK(fabs(v->normal[0]) < 1e-6 && fabs(v->normal[1]-(reflection ? 0.8 : 0.70710678)) < 1e-6 &&
            fabs(v->normal[2]-(reflection ? 0.6 : 0.70710678)) < 1e-6);
        CHECK(v->texcoord[0] == texcoords[2*i] && v->texcoord[1] == texcoords[2*i+1]);
    }
}


/* EN: Decode one actual GLB scene, bake shared primitive twice and destroy
 * source before verifying the results, including exact budget boundary.
 * RU: Декодировать сцену GLB, запечь общий примитив дважды и удалить
 * источник до проверки результатов, включая точную границу бюджета. */
static void scene(void)
{
    unsigned char bin[96];
    void *bytes = NULL;
    size_t size = 0;
    const size_t budget = sizeof(modelio_gltf_mesh)+3*sizeof(modelio_gltf_vertex)+3*sizeof(size_t);
    modelio_gltf_scene *hierarchy = NULL;
    modelio_gltf_mesh *source = NULL, *first = NULL, *second = NULL;
    floats(bin,positions,9);
    floats(bin+36,normals,9);
    floats(bin+72,texcoords,6);
    CHECK(modelio_glb_encode(json,strlen(json),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_scene(bytes,size,MODELIO_GLTF_NO_INDEX,65536,&hierarchy) == MODELIO_GLB_OK);
    CHECK(hierarchy->node_count == 3 && hierarchy->nodes[1].mesh_index == 0 && hierarchy->nodes[2].mesh_index == 0);
    CHECK(modelio_gltf_decode_primitive(bytes,size,0,0,65536,&source) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_bake_mesh(source,hierarchy->nodes[1].world,budget-1,&first) == MODELIO_GLB_LIMIT && !first);
    CHECK(modelio_gltf_bake_mesh(source,hierarchy->nodes[1].world,budget,&first) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_bake_mesh(source,hierarchy->nodes[2].world,budget,&second) == MODELIO_GLB_OK);
    CHECK(first->vertices != source->vertices && first->vertices != second->vertices && first->indices != second->indices);
    CHECK(!memcmp(source->vertices[1].position,positions+3,3*sizeof(float)) && source->indices[1] == 1);
    modelio_gltf_free(source);
    modelio_gltf_scene_free(hierarchy);
    modelio_glb_free_bytes(bytes);
    verify(first,1);
    verify(second,0);
    modelio_gltf_free(first);
    modelio_gltf_free(second);
}


/* EN: Verify one aggregated geometry, distinct draw ranges for two
 * instances with two primitives, index rebasing and optional attribute flags.
 * RU: Проверить общую геометрию, диапазоны двух экземпляров с двумя
 * примитивами, новые индексы и необязательные атрибуты. */
static void merged(void)
{
    unsigned char bin[96];
    void *bytes = NULL;
    size_t size = 0, i, j, lo = 0, hi = 65536;
    modelio_gltf_scene_geometry *geometry = NULL;
    modelio_gltf_scene_geometry sentinel;
    floats(bin,positions,9);
    floats(bin+36,normals,9);
    floats(bin+72,texcoords,6);
    CHECK(modelio_glb_encode(json,strlen(json),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_scene_geometry(bytes,size,MODELIO_GLTF_NO_INDEX,hi,&geometry) == MODELIO_GLB_OK);
    CHECK(geometry && geometry->scene_index == 0 && geometry->range_count == 4 &&
        geometry->vertex_count == 12 && geometry->index_count == 12);
    /* Find the minimum whole-call budget. Every insufficient budget must
     * preserve the caller's output, including failure during temporary bake. */
    while (lo+1 < hi) {
        size_t mid = lo+(hi-lo)/2;
        modelio_gltf_scene_geometry *probe = &sentinel;
        modelio_glb_status status = modelio_gltf_decode_scene_geometry(bytes,size,0,mid,&probe);
        if (status == MODELIO_GLB_OK) {
            CHECK(probe != &sentinel);
            modelio_gltf_scene_geometry_free(probe);
            hi = mid;
        } else {
            CHECK(status == MODELIO_GLB_LIMIT && probe == &sentinel);
            lo = mid;
        }
    }
    {
        modelio_gltf_scene_geometry *probe = &sentinel;
        CHECK(modelio_gltf_decode_scene_geometry(bytes,size,0,hi-1,&probe) == MODELIO_GLB_LIMIT &&
            probe == &sentinel);
        CHECK(modelio_gltf_decode_scene_geometry(bytes,size,0,hi,&probe) == MODELIO_GLB_OK);
        modelio_gltf_scene_geometry_free(probe);
        probe = &sentinel;
        CHECK(modelio_gltf_decode_scene_geometry(bytes,size,1,hi,&probe) == MODELIO_GLB_ARGUMENT &&
            probe == &sentinel);
    }
    {
        modelio_gltf_colored_scene colored = {&sentinel,NULL};
        size_t lower = 0, upper = 65536;
        CHECK(modelio_gltf_decode_scene_colors(bytes,size,0,upper,NULL) == MODELIO_GLB_ARGUMENT);
        while (lower+1 < upper) {
            size_t mid = lower+(upper-lower)/2;
            modelio_glb_status status = modelio_gltf_decode_scene_colors(bytes,size,0,mid,&colored);
            if (status == MODELIO_GLB_OK) {
                modelio_gltf_colored_scene_free(&colored);
                CHECK(!colored.geometry && !colored.colors);
                colored.geometry = &sentinel;
                upper = mid;
            } else {
                CHECK(status == MODELIO_GLB_LIMIT && colored.geometry == &sentinel && !colored.colors);
                lower = mid;
            }
        }
        CHECK(upper >= hi && modelio_gltf_decode_scene_colors(bytes,size,0,lower,&colored) == MODELIO_GLB_LIMIT);
        CHECK(colored.geometry == &sentinel && !colored.colors);
        CHECK(modelio_gltf_decode_scene_colors(bytes,size,0,upper,&colored) == MODELIO_GLB_OK);
        modelio_glb_free_bytes(bytes);
        CHECK(colored.colors && colored.geometry->range_count == 4);
        for (i = 0; i < 4; ++i) {
            const float *rgba = colored.colors[i].rgba;
            CHECK(i % 2 ? (rgba[0] == 1 && rgba[1] == 1 && rgba[2] == 1 && rgba[3] == 1) :
                (rgba[0] == 0.25f && rgba[1] == 0.5f && rgba[2] == 0 && rgba[3] == 0.75f));
        }
        modelio_gltf_colored_scene_free(&colored);
        modelio_gltf_colored_scene_free(&colored);
    }
    for (i = 0; i < 4; ++i) {
        const modelio_gltf_draw_range *r = geometry->ranges+i;
        const int mirror = i < 2;
        const unsigned int present = (i % 2) == 0;
        CHECK(r->node_index == 1+i/2 && r->mesh_index == 0 && r->primitive_index == i%2);
        CHECK(r->first_vertex == 3*i && r->first_index == 3*i && r->vertex_count == 3 && r->index_count == 3);
        CHECK(r->has_normals == present && r->has_texcoords == present && r->has_material == present && !r->material_index);
        CHECK(geometry->indices[3*i] == 3*i && geometry->indices[3*i+1] == 3*i+(mirror ? 2 : 1) &&
            geometry->indices[3*i+2] == 3*i+(mirror ? 1 : 2));
        for (j = 0; j < 3; ++j) {
            const modelio_gltf_vertex *v = geometry->vertices+3*i+j;
            CHECK(fabs(v->position[0]-(mirror ? 10-2*positions[3*j] : 11+positions[3*j])) < 1e-6);
            CHECK(fabs(v->position[1]-(5+(mirror ? 3 : 1)*positions[3*j+1])) < 1e-6);
            CHECK(fabs(v->position[2]-(mirror ? 4 : 1)*positions[3*j+2]) < 1e-6);
            CHECK(fabs(v->normal[1]-(present ? (mirror ? 0.8 : 0.70710678) : 0)) < 1e-6);
            CHECK(v->texcoord[0] == (present ? texcoords[2*j] : 0));
        }
    }
    modelio_gltf_scene_geometry_free(geometry);
    printf("Static scene: 4 draw ranges, exact call budget %lu bytes\n",(unsigned long)hi);
}


/* EN: Refuse a late malformed primitive atomically and allow empty scenes.
 * RU: Атомарно отклонить поздний неверный примитив, разрешить пустую сцену. */
static void merged_errors(void)
{
    const char empty[] = "{\"asset\":{\"version\":\"2.0\"},\"scenes\":[{}],\"scene\":0}";
    char invalid[sizeof(json)];
    char *scale;
    unsigned char bin[96];
    void *bytes = NULL;
    size_t size = 0;
    modelio_gltf_scene_geometry sentinel, *geometry = &sentinel;
    CHECK(modelio_glb_encode(empty,strlen(empty),NULL,0,65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_scene_geometry(bytes,size,0,65536,&geometry) == MODELIO_GLB_OK);
    CHECK(!geometry->vertex_count && !geometry->index_count && !geometry->range_count &&
        !geometry->vertices && !geometry->indices && !geometry->ranges);
    modelio_gltf_scene_geometry_free(geometry);
    modelio_glb_free_bytes(bytes);
    geometry = &sentinel;
    memcpy(invalid,json,sizeof(json));
    /* Reverse the scene child order: first translate the valid instance,
     * then encounter a singular scale on the reflected instance. */
    scale = strstr(invalid,"[1,2]");
    CHECK(scale);
    memcpy(scale,"[2,1]",5);
    scale = strstr(invalid,"[-2,3,4]");
    CHECK(scale);
    scale[2] = '0';
    floats(bin,positions,9);
    floats(bin+36,normals,9);
    floats(bin+72,texcoords,6);
    CHECK(modelio_glb_encode(invalid,strlen(invalid),bin,sizeof(bin),65536,&bytes,&size) == MODELIO_GLB_OK);
    CHECK(modelio_gltf_decode_scene_geometry(bytes,size,0,65536,&geometry) == MODELIO_GLB_UNSUPPORTED &&
        geometry == &sentinel);
    modelio_glb_free_bytes(bytes);
}


/* EN: Refuse malformed and singular/projective transforms without modifying
 * sentinel output, including numerically overflowing coordinates.
 * RU: Отклонить неверные, вырожденные и проективные матрицы, переполнение
 * координат; выходной указатель не менять. */
static void negative(void)
{
    modelio_gltf_vertex vertices[3] = {{{0,0,0},{0,1,0},{0,0}},{{1,0,0},{0,1,0},{1,0}},{{0,0,1},{0,1,0},{0,1}}};
    size_t indices[3] = {0,1,2};
    modelio_gltf_mesh mesh = {vertices,indices,3,3,1,1,0,0};
    modelio_gltf_mesh *out = &mesh;
    float matrix[16];
    memcpy(matrix,identity,sizeof(matrix));
    matrix[0] = 0;
    CHECK(modelio_gltf_bake_mesh(&mesh,matrix,65536,&out) == MODELIO_GLB_UNSUPPORTED && out == &mesh);
    memcpy(matrix,identity,sizeof(matrix));
    matrix[3] = 0.5f;
    CHECK(modelio_gltf_bake_mesh(&mesh,matrix,65536,&out) == MODELIO_GLB_UNSUPPORTED && out == &mesh);
    matrix[3] = NAN;
    CHECK(modelio_gltf_bake_mesh(&mesh,matrix,65536,&out) == MODELIO_GLB_MALFORMED && out == &mesh);
    indices[2] = 3;
    CHECK(modelio_gltf_bake_mesh(&mesh,identity,65536,&out) == MODELIO_GLB_MALFORMED && out == &mesh);
    indices[2] = 2;
    mesh.vertex_count = (size_t)-1;
    CHECK(modelio_gltf_bake_mesh(&mesh,identity,65536,&out) == MODELIO_GLB_LIMIT && out == &mesh);
    mesh.vertex_count = 3;
    vertices[0].normal[1] = 0;
    CHECK(modelio_gltf_bake_mesh(&mesh,identity,65536,&out) == MODELIO_GLB_MALFORMED && out == &mesh);
    vertices[0].normal[1] = 1;
    vertices[1].position[0] = FLT_MAX;
    CHECK(modelio_gltf_bake_mesh(&mesh,reflected,65536,&out) == MODELIO_GLB_MALFORMED && out == &mesh);
    vertices[1].position[0] = 1;
    vertices[0].texcoord[0] = NAN;
    CHECK(modelio_gltf_bake_mesh(&mesh,identity,65536,&out) == MODELIO_GLB_MALFORMED && out == &mesh);
    /* EN: Absent attributes are zeroed, never read. RU: Отсутствующие атрибуты обнулить, не читать. */
    mesh.has_normals = mesh.has_texcoords = 0;
    vertices[0].normal[0] = NAN;
    CHECK(modelio_gltf_bake_mesh(&mesh,identity,65536,&out) == MODELIO_GLB_OK);
    CHECK(!out->has_normals && !out->has_texcoords && out->vertices[0].normal[0] == 0 &&
        out->vertices[0].texcoord[0] == 0 && out->vertices[1].position[0] == 1);
    modelio_gltf_free(out);
}


/* EN: Shear transforms a normal by inverse-transpose rather than the
 * position basis. Test a tiny nonzero scale without determinant division.
 * RU: Сдвиг преобразует нормаль обратной транспонированной, не базисом
 * позиций. Проверить малый ненулевой масштаб без деления на определитель. */
static void shear(void)
{
    modelio_gltf_vertex vertices[3] = {{{0,0,0},{1,0,0},{0,0}},{{0,1,0},{1,0,0},{0,0}},{{0,0,1},{1,0,0},{0,0}}};
    size_t indices[3] = {0,1,2};
    modelio_gltf_mesh source = {vertices,indices,3,3,1,0,0,0};
    modelio_gltf_mesh *out = NULL;
    float matrix[16];
    memcpy(matrix,identity,sizeof(matrix));
    matrix[4] = 2;
    CHECK(modelio_gltf_bake_mesh(&source,matrix,65536,&out) == MODELIO_GLB_OK);
    CHECK(out->vertices[1].position[0] == 2 && out->vertices[1].position[1] == 1 &&
        fabs(out->vertices[0].normal[0]-1/sqrt(5.0)) < 1e-6 &&
        fabs(out->vertices[0].normal[1]+2/sqrt(5.0)) < 1e-6 &&
        out->vertices[0].normal[2] == 0 && out->indices[1] == 1);
    modelio_gltf_free(out);
    memcpy(matrix,identity,sizeof(matrix));
    matrix[0] = matrix[5] = matrix[10] = FLT_MIN;
    CHECK(modelio_gltf_bake_mesh(&source,matrix,65536,&out) == MODELIO_GLB_OK);
    CHECK(out->vertices[0].normal[0] == 1 && out->vertices[1].position[1] == FLT_MIN);
    modelio_gltf_free(out);
}


/* EN: Run source-authored checks without external models. RU: Проверки из исходников без внешних моделей. */
int main(void)
{
    scene();
    merged();
    merged_errors();
    negative();
    shear();
    puts("PASS static GLB instance bake, reflections, normals and bounds");
    return EXIT_SUCCESS;
}
