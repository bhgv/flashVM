/* Copyright (c) 2026 bhgv
 * EN: Bounded static scene hierarchy extraction and checked matrix composition.
 * RU: Ограниченное извлечение иерархии статической сцены и композиция матриц.
 */
#include "gltf_private.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>


/* EN: Release owned static metadata including the node array.
 * RU: Освободить метаданные статической сцены вместе с массивом узлов. */
void modelio_gltf_scene_free(modelio_gltf_scene *scene)
{
    if (scene) {
        free(scene->nodes);
        free(scene);
    }
}


/* EN: Convert a finite double to float without overflow; destination belongs
 * to unpublished metadata. RU: Преобразовать конечное double в float без
 * переполнения; выход ещё не опубликован. */
static int component(double value, float *out)
{
    if (!isfinite(value) || value > FLT_MAX || value < -FLT_MAX) {
        return 0;
    }
    *out = (float)value;
    return 1;
}


/* EN: Compose one column-major local matrix from explicit affine matrix or
 * T*R*S. Accept small quaternion rounding drift, normalize before rotation.
 * node: parsed metadata; out: 16 floats, unpublished. No geometry baking.
 * RU: Составить локальную матрицу по столбцам из affine или T*R*S.
 * Допустить малую ошибку округления кватерниона и нормировать перед поворотом.
 * node — метаданные, out — 16 float до публикации. Без преобразования меша. */
static int local_matrix(const cgltf_node *node, float out[16])
{
    double x, y, z, w, norm;
    double r[9];
    size_t i, col, row;
    if (node->has_matrix) {
        if (node->has_translation || node->has_rotation || node->has_scale ||
            node->matrix[3] != 0 || node->matrix[7] != 0 ||
            node->matrix[11] != 0 || node->matrix[15] != 1) {
            return 0;
        }
        for (i = 0; i < 16; ++i) {
            if (!component(node->matrix[i],out+i)) {
                return 0;
            }
        }
        return 1;
    }
    x = node->rotation[0];
    y = node->rotation[1];
    z = node->rotation[2];
    w = node->rotation[3];
    norm = x*x+y*y+z*z+w*w;
    if (!isfinite(norm) || fabs(norm-1.0) > 0.0001) {
        return 0;
    }
    norm = sqrt(norm);
    x /= norm;
    y /= norm;
    z /= norm;
    w /= norm;
    r[0] = 1-2*(y*y+z*z);
    r[1] = 2*(x*y+z*w);
    r[2] = 2*(x*z-y*w);
    r[3] = 2*(x*y-z*w);
    r[4] = 1-2*(x*x+z*z);
    r[5] = 2*(y*z+x*w);
    r[6] = 2*(x*z+y*w);
    r[7] = 2*(y*z-x*w);
    r[8] = 1-2*(x*x+y*y);
    for (col = 0; col < 3; ++col) {
        for (row = 0; row < 3; ++row) {
            if (!component(r[col*3+row]*node->scale[col],out+col*4+row)) {
                return 0;
            }
        }
        out[col*4+3] = 0;
        if (!component(node->translation[col],out+12+col)) {
            return 0;
        }
    }
    out[15] = 1;
    return 1;
}


/* EN: Checked column-major parent * local using double intermediates.
 * RU: Проверенная матрица parent * local по столбцам с промежуточным double. */
static int world_matrix(const float parent[16], const float local[16], float out[16])
{
    size_t col, row, k;
    for (col = 0; col < 4; ++col) {
        for (row = 0; row < 4; ++row) {
            double value = 0;
            for (k = 0; k < 4; ++k) {
                value += (double)parent[k*4+row]*local[col*4+k];
            }
            if (!component(value,out+col*4+row)) {
                return 0;
            }
        }
    }
    return 1;
}


/* EN: One breadth-first queue entry per reachable node, map doubles as
 * visited set. doc/node: fixed-up parser pointers; order/map: caller arrays
 * sized to nodes_count; count: live queue size. Duplicate entry rejected.
 * RU: Одна запись на достижимый узел; map также множество посещённых.
 * doc/node — указатели парсера после fixup, order/map длиной nodes_count,
 * count — размер очереди. Повторный узел отклоняется. */
static int append(const cgltf_data *doc, const cgltf_node *node,
    size_t *order, size_t *map, size_t *count)
{
    size_t index = (size_t)(node-doc->nodes);
    if (index >= doc->nodes_count || *count >= doc->nodes_count ||
        map[index] != MODELIO_GLTF_NO_INDEX) {
        return 0;
    }
    map[index] = *count;
    order[*count] = index;
    ++*count;
    return 1;
}


/* EN: Build BFS in scene root and child order; reject duplicate/invalid roots
 * and links. Parsed parent pointers already reject multiple parents.
 * RU: Обход в ширину в порядке корней и детей, отказ повторных/неверных корней
 * и связей. Указатели parent парсера уже отклоняют нескольких родителей. */
static modelio_glb_status walk(const cgltf_data *doc, const cgltf_scene *source,
    size_t *order, size_t *map, size_t *count)
{
    size_t i, j;
    for (i = 0; i < doc->nodes_count; ++i) {
        map[i] = MODELIO_GLTF_NO_INDEX;
    }
    for (i = 0; i < source->nodes_count; ++i) {
        if (!source->nodes[i] || source->nodes[i]->parent ||
            !append(doc,source->nodes[i],order,map,count)) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    for (i = 0; i < *count; ++i) {
        const cgltf_node *node = doc->nodes + order[i];
        if (node->skin || node->weights_count || node->has_mesh_gpu_instancing ||
            (node->mesh && node->mesh->weights_count)) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        for (j = 0; j < node->children_count; ++j) {
            if (!node->children[j] || node->children[j]->parent != node ||
                !append(doc,node->children[j],order,map,count)) {
                return MODELIO_GLB_MALFORMED;
            }
        }
    }
    return MODELIO_GLB_OK;
}


/* EN: Fill exact result in parent-before-child order; references are original
 * glTF indices, parent is the output slot. doc/scene: parser/result;
 * order,map: validated traversal; failure leaves caller's output unpublished.
 * RU: Заполнить точный результат с родителем перед потомком, ссылки —
 * исходные индексы glTF, parent — выходной слот. doc/scene — парсер/выход;
 * order,map — проверенный обход, при ошибке результат не опубликован. */
static modelio_glb_status fill(const cgltf_data *doc, modelio_gltf_scene *scene,
    const size_t *order, const size_t *map)
{
    size_t i;
    for (i = 0; i < scene->node_count; ++i) {
        const cgltf_node *node = doc->nodes + order[i];
        modelio_gltf_scene_node *out = scene->nodes+i;
        out->node_index = order[i];
        out->parent = node->parent ? map[node->parent-doc->nodes] : MODELIO_GLTF_NO_INDEX;
        out->mesh_index = node->mesh ? (size_t)(node->mesh-doc->meshes) : MODELIO_GLTF_NO_INDEX;
        out->primitive_count = node->mesh ? node->mesh->primitives_count : 0;
        out->camera_index = node->camera ? (size_t)(node->camera-doc->cameras) : MODELIO_GLTF_NO_INDEX;
        if ((node->mesh && !out->primitive_count) || !local_matrix(node,out->local)) {
            return MODELIO_GLB_MALFORMED;
        }
        if (out->parent == MODELIO_GLTF_NO_INDEX) {
            memcpy(out->world,out->local,sizeof(out->world));
        } else if (out->parent >= i ||
            !world_matrix(scene->nodes[out->parent].world,out->local,out->world)) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return MODELIO_GLB_OK;
}


/* EN: Select explicit/default scene and allocate scratch then exact result
 * within the remaining parser budget. No recursive hierarchy traversal.
 * RU: Выбор сцены, scratch и точного результата в остатке бюджета парсера;
 * обход иерархии без рекурсии. */
modelio_glb_status modelio_gltf_extract_scene(const cgltf_data *doc, size_t selector,
    size_t remaining, modelio_gltf_scene **out)
{
    size_t count = 0, bytes;
    size_t *order = NULL, *map = NULL;
    modelio_gltf_scene *scene = NULL;
    modelio_glb_status status;
    const cgltf_scene *source;
    if (!doc->asset.version || strcmp(doc->asset.version,"2.0") ||
        (doc->asset.min_version && strcmp(doc->asset.min_version,"2.0")) ||
        doc->animations_count || doc->skins_count || doc->extensions_required_count) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    if (selector == MODELIO_GLTF_NO_INDEX && doc->scene) {
        selector = (size_t)(doc->scene-doc->scenes);
    }
    if (selector >= doc->scenes_count) {
        return MODELIO_GLB_ARGUMENT;
    }
    source = doc->scenes + selector;
    if (doc->nodes_count > remaining / sizeof(size_t) / 2u) {
        return MODELIO_GLB_LIMIT;
    }
    bytes = doc->nodes_count*sizeof(size_t);
    remaining -= bytes*2u;
    if (bytes) {
        order = (size_t *)malloc(bytes);
        map = (size_t *)malloc(bytes);
        if (!order || !map) {
            status = MODELIO_GLB_MEMORY;
            goto done;
        }
    }
    status = walk(doc,source,order,map,&count);
    if (status != MODELIO_GLB_OK) {
        goto done;
    }
    if (remaining < sizeof(*scene) ||
        count > (remaining-sizeof(*scene))/sizeof(*scene->nodes)) {
        status = MODELIO_GLB_LIMIT;
        goto done;
    }
    scene = (modelio_gltf_scene *)calloc(1,sizeof(*scene));
    if (!scene) {
        status = MODELIO_GLB_MEMORY;
        goto done;
    }
    if (count) {
        scene->nodes = (modelio_gltf_scene_node *)malloc(count*sizeof(*scene->nodes));
        if (!scene->nodes) {
            status = MODELIO_GLB_MEMORY;
            goto done;
        }
    }
    scene->scene_index = selector;
    scene->node_count = count;
    status = fill(doc,scene,order,map);
    if (status == MODELIO_GLB_OK) {
        *out = scene;
        scene = NULL;
    }
done:
    modelio_gltf_scene_free(scene);
    free(order);
    free(map);
    return status;
}


/* EN/RU: Contract/Договор — gltf_private.h. */
modelio_glb_status modelio_gltf_parse_scene(const void *data, size_t size, size_t max_bytes,
    int colors, modelio_glb_info *info, GltfBudget *budget, cgltf_data **doc)
{
    modelio_glb_status status;
    const float one = 1.0f;
    uint32_t bits = 0;
    memset(budget,0,sizeof(*budget));
    budget->limit = max_bytes;
    status = modelio_glb_probe(data,size,info);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (sizeof(float) != 4 || FLT_RADIX != 2 || FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    memcpy(&bits,&one,sizeof(bits));
    if (bits != UINT32_C(0x3f800000)) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    return modelio_gltf_parse(budget,(const char *)data+info->json_offset,
        info->json_size,colors ? MODELIO_GLTF_CHECK_COLORS : MODELIO_GLTF_CHECK_SCENE,doc);
}


/* EN/RU: Public contract / Договор — modelio/gltf.h. */
modelio_glb_status modelio_gltf_decode_scene(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_scene **out)
{
    modelio_glb_info info;
    GltfBudget budget;
    cgltf_data *doc = NULL;
    modelio_glb_status status;
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_gltf_parse_scene(data,size,max_bytes,0,&info,&budget,&doc);
    if (status == MODELIO_GLB_OK) {
        status = modelio_gltf_extract_scene(doc,scene_index,budget.limit-budget.used,out);
    }
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}
