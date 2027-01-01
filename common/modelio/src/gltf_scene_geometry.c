/* Copyright (c) 2026 bhgv
 * EN: Assemble an independently owned, renderer-neutral static GLB scene.
 * RU: Объединить независимую статическую сцену GLB без привязки к рендереру.
 */
#include "gltf_private.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Contract/Договор — modelio/gltf.h. */
void modelio_gltf_scene_geometry_free(modelio_gltf_scene_geometry *geometry)
{
    if (geometry) {
        free(geometry->vertices);
        free(geometry->indices);
        free(geometry->ranges);
        free(geometry);
    }
}


/* EN: Subtract one checked array allocation, before performing multiplication.
 * RU: Вычесть проверенный размер массива до выполнения умножения. */
static int charge(size_t *remaining, size_t count, size_t unit)
{
    if (count > *remaining/unit) {
        return 0;
    }
    *remaining -= count*unit;
    return 1;
}


/* EN: Check output size using already checked accessor spans. Each instance
 * contributes its own vertices, indices and range, including shared meshes.
 * RU: Проверить размер выхода по диапазонам accessor. Каждый экземпляр
 * добавляет собственные вершины, индексы и диапазон, включая общий меш. */
static modelio_glb_status layout(const cgltf_data *doc, const unsigned char *bin, size_t bin_size,
    const modelio_gltf_scene *scene, size_t *remaining, modelio_gltf_scene_geometry *geometry)
{
    size_t i, p;
    for (i = 0; i < scene->node_count; ++i) {
        const modelio_gltf_scene_node *node = scene->nodes+i;
        for (p = 0; p < node->primitive_count; ++p) {
            size_t nv, ni;
            modelio_glb_status status = modelio_gltf_primitive_layout(doc,bin,bin_size,
                node->mesh_index,p,&nv,&ni);
            if (status != MODELIO_GLB_OK) {
                return status;
            }
            if (!charge(remaining,nv,sizeof(*geometry->vertices)) ||
                !charge(remaining,ni,sizeof(*geometry->indices)) ||
                !charge(remaining,1,sizeof(*geometry->ranges))) {
                return MODELIO_GLB_LIMIT;
            }
            geometry->vertex_count += nv;
            geometry->index_count += ni;
            ++geometry->range_count;
        }
    }
    return MODELIO_GLB_OK;
}


/* EN: Extract one bounded temporary primitive, bake via the common transform,
 * and append it to the unpublished aggregate. Account for both copies while
 * live; they are freed before processing the next primitive.
 * RU: Извлечь один ограниченный примитив, преобразовать общим методом,
 * добавить к неопубликованному результату. Учесть обе временные копии,
 * освободить их до следующего примитива. */
static modelio_glb_status append(const cgltf_data *doc, const unsigned char *bin, size_t bin_size,
    const modelio_gltf_scene_node *node, size_t primitive, size_t remaining,
    modelio_gltf_scene_geometry *geometry, modelio_gltf_draw_range *range, size_t v, size_t k)
{
    modelio_gltf_mesh *local = NULL, *world = NULL;
    modelio_glb_status status = modelio_gltf_extract_primitive(doc,bin,bin_size,node->mesh_index,
        primitive,remaining,&local);
    size_t i;
    if (status == MODELIO_GLB_OK) {
        if (!charge(&remaining,1,sizeof(*local)) ||
            !charge(&remaining,local->vertex_count,sizeof(*local->vertices)) ||
            !charge(&remaining,local->index_count,sizeof(*local->indices))) {
            status = MODELIO_GLB_LIMIT;
        } else {
            status = modelio_gltf_bake_mesh(local,node->world,remaining,&world);
        }
    }
    if (status == MODELIO_GLB_OK) {
        if (v > geometry->vertex_count || k > geometry->index_count ||
            world->vertex_count > geometry->vertex_count-v || world->index_count > geometry->index_count-k) {
            status = MODELIO_GLB_MALFORMED;
        } else {
            memcpy(geometry->vertices+v,world->vertices,world->vertex_count*sizeof(*world->vertices));
            for (i = 0; i < world->index_count; ++i) {
                geometry->indices[k+i] = v+world->indices[i];
            }
            range->node_index = node->node_index;
            range->mesh_index = node->mesh_index;
            range->primitive_index = primitive;
            range->first_vertex = v;
            range->vertex_count = world->vertex_count;
            range->first_index = k;
            range->index_count = world->index_count;
            range->has_normals = world->has_normals;
            range->has_texcoords = world->has_texcoords;
            range->has_material = world->has_material;
            range->material_index = world->material_index;
        }
    }
    modelio_gltf_free(local);
    modelio_gltf_free(world);
    return status;
}


/* EN: Resolve a preflighted range in doc into one independent linear color.
 * RU: Скопировать линейный цвет проверенного диапазона range из doc. */
static modelio_glb_status range_color(const cgltf_data *doc,
    const modelio_gltf_draw_range *range, modelio_gltf_base_color *color)
{
    size_t i;
    if (!range->has_material) {
        for (i = 0; i < 4; ++i) {
            color->rgba[i] = 1.0f;
        }
    } else {
        const cgltf_material *material;
        if (range->material_index >= doc->materials_count) {
            return MODELIO_GLB_MALFORMED;
        }
        material = doc->materials+range->material_index;
        memcpy(color->rgba,material->pbr_metallic_roughness.base_color_factor,sizeof(color->rgba));
    }
    return MODELIO_GLB_OK;
}


/* EN: Allocate exact merged arrays and fill in traversal order. On any
 * refusal caller still owns only the old output, not partially filled arrays.
 * RU: Выделить точные массивы и заполнить по обходу. При отказе старый
 * выход вызывающего не меняется, частичные массивы удаляются. */
static modelio_glb_status assemble(const cgltf_data *doc, const unsigned char *bin, size_t bin_size,
    const modelio_gltf_scene *scene, size_t remaining, modelio_gltf_scene_geometry **out,
    modelio_gltf_base_color **colors)
{
    modelio_gltf_scene_geometry *geometry;
    modelio_gltf_base_color *palette = NULL;
    modelio_glb_status status;
    size_t i, p, v = 0, k = 0, r = 0;
    if (!charge(&remaining,1,sizeof(*scene)) ||
        !charge(&remaining,scene->node_count,sizeof(*scene->nodes)) ||
        !charge(&remaining,1,sizeof(*geometry))) {
        return MODELIO_GLB_LIMIT;
    }
    geometry = (modelio_gltf_scene_geometry *)calloc(1,sizeof(*geometry));
    if (!geometry) {
        return MODELIO_GLB_MEMORY;
    }
    geometry->scene_index = scene->scene_index;
    status = layout(doc,bin,bin_size,scene,&remaining,geometry);
    if (status == MODELIO_GLB_OK && colors && geometry->range_count) {
        if (!charge(&remaining,geometry->range_count,sizeof(*palette))) {
            status = MODELIO_GLB_LIMIT;
        } else {
            palette = (modelio_gltf_base_color *)malloc(geometry->range_count*sizeof(*palette));
            if (!palette) {
                status = MODELIO_GLB_MEMORY;
            }
        }
    }
    if (status == MODELIO_GLB_OK && geometry->range_count) {
        geometry->vertices = (modelio_gltf_vertex *)malloc(geometry->vertex_count*sizeof(*geometry->vertices));
        geometry->indices = (size_t *)malloc(geometry->index_count*sizeof(*geometry->indices));
        geometry->ranges = (modelio_gltf_draw_range *)malloc(geometry->range_count*sizeof(*geometry->ranges));
        if (!geometry->vertices || !geometry->indices || !geometry->ranges) {
            status = MODELIO_GLB_MEMORY;
        }
    }
    for (i = 0; status == MODELIO_GLB_OK && i < scene->node_count; ++i) {
        const modelio_gltf_scene_node *node = scene->nodes+i;
        for (p = 0; status == MODELIO_GLB_OK && p < node->primitive_count; ++p) {
            modelio_gltf_draw_range *range;
            if (r >= geometry->range_count) {
                status = MODELIO_GLB_MALFORMED;
                break;
            }
            range = geometry->ranges+r;
            status = append(doc,bin,bin_size,node,p,remaining,geometry,range,v,k);
            if (status == MODELIO_GLB_OK && palette) {
                status = range_color(doc,range,palette+r);
            }
            if (status == MODELIO_GLB_OK) {
                v += range->vertex_count;
                k += range->index_count;
                ++r;
            }
        }
    }
    if (status == MODELIO_GLB_OK && (v != geometry->vertex_count ||
        k != geometry->index_count || r != geometry->range_count)) {
        status = MODELIO_GLB_MALFORMED;
    }
    if (status == MODELIO_GLB_OK) {
        *out = geometry;
        if (colors) {
            *colors = palette;
        }
    } else {
        free(palette);
        modelio_gltf_scene_geometry_free(geometry);
    }
    return status;
}


/* EN: Decode data/size once for scene_index under max_bytes. Publish out and
 * optional colors together. RU: Разобрать data/size один раз для scene_index
 * в пределах max_bytes. Вместе вернуть out и необязательные colors. */
static modelio_glb_status decode(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_scene_geometry **out,
    modelio_gltf_base_color **colors)
{
    modelio_glb_info info;
    GltfBudget budget;
    cgltf_data *doc = NULL;
    modelio_gltf_scene *scene = NULL;
    modelio_glb_status status;
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_gltf_parse_scene(data,size,max_bytes,colors != NULL,&info,&budget,&doc);
    if (status == MODELIO_GLB_OK) {
        status = modelio_gltf_extract_scene(doc,scene_index,budget.limit-budget.used,&scene);
    }
    if (status == MODELIO_GLB_OK) {
        const unsigned char *bin = info.has_bin ? (const unsigned char *)data+info.bin_offset : NULL;
        status = assemble(doc,bin,info.bin_size,scene,budget.limit-budget.used,out,colors);
    }
    modelio_gltf_scene_free(scene);
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}



/* EN/RU: Contract/Договор — modelio/gltf.h. */
modelio_glb_status modelio_gltf_decode_scene_geometry(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_scene_geometry **out)
{
    return decode(data,size,scene_index,max_bytes,out,NULL);
}


/* EN/RU: Contract/Договор — modelio/gltf.h. */
modelio_glb_status modelio_gltf_decode_scene_colors(const void *data, size_t size,
    size_t scene_index, size_t max_bytes, modelio_gltf_colored_scene *out)
{
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    return decode(data,size,scene_index,max_bytes,&out->geometry,&out->colors);
}


/* EN/RU: Contract/Договор — modelio/gltf.h. */
void modelio_gltf_colored_scene_free(modelio_gltf_colored_scene *scene)
{
    if (scene) {
        modelio_gltf_scene_geometry_free(scene->geometry);
        free(scene->colors);
        scene->geometry = NULL;
        scene->colors = NULL;
    }
}
