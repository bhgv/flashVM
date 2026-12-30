/* Copyright (c) 2026 bhgv
 * EN: Join one extracted local triangle mesh to core material maps. Each image
 * points into the caller's unchanged GLB. No further allocations or I/O.
 * RU: Связать локальную треугольную сетку с картами материала. Каждое изображение
 * ссылается на исходный GLB вызывающего. Без новых выделений и ввода-вывода.
 */
#include "gltf_private.h"


/* EN: Build the effective empty glTF material when the selected primitive
 * lacks a material index. No references then point to the document.
 * RU: Задать пустой материал glTF по умолчанию для примитива без индекса
 * материала. Ссылок на документ в этом случае нет. */
static modelio_gltf_material default_material(void)
{
    modelio_gltf_material material = {0};
    size_t i;
    for (i = 0; i < 4; ++i) {
        material.base_color[i] = 1;
    }
    material.metallic = 1;
    material.roughness = 1;
    material.alpha_cutoff = 0.5f;
    material.normal_scale = 1;
    material.occlusion_strength = 1;
    material.base_color_texture.texture_index = MODELIO_GLTF_NO_INDEX;
    material.metallic_roughness_texture.texture_index = MODELIO_GLTF_NO_INDEX;
    material.normal_texture.texture_index = MODELIO_GLTF_NO_INDEX;
    material.occlusion_texture.texture_index = MODELIO_GLTF_NO_INDEX;
    material.emissive_texture.texture_index = MODELIO_GLTF_NO_INDEX;
    return material;
}


/* EN: Resolve ref in doc for mesh. Check set zero and embedded image range
 * in bin of size bytes. out is scratch, never published on rejection.
 * RU: Разрешить ref из doc для mesh. Проверить нулевой набор UV и срез bin
 * длиной size байтов. Временный out при ошибке не выдаётся. */
static modelio_glb_status bind_map(const cgltf_data *doc, const unsigned char *bin,
    size_t size, const modelio_gltf_mesh *mesh, modelio_gltf_texture_ref ref,
    modelio_gltf_map *out)
{
    if (ref.texture_index == MODELIO_GLTF_NO_INDEX) {
        out->texture.image_index = MODELIO_GLTF_NO_INDEX;
        out->texture.sampler_index = MODELIO_GLTF_NO_INDEX;
        out->image.buffer_view_index = MODELIO_GLTF_NO_INDEX;
        return MODELIO_GLB_OK;
    }
    if (ref.texcoord != 0) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    if (!mesh->has_texcoords || ref.texture_index >= doc->textures_count) {
        return MODELIO_GLB_MALFORMED;
    }
    modelio_gltf_copy_texture(doc, ref.texture_index, &out->texture);
    if (out->texture.image_index == MODELIO_GLTF_NO_INDEX) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    return modelio_gltf_locate_image(doc, bin, size, out->texture.image_index, &out->image);
}


/* EN: Resolve every selected material input from doc and bin of size bytes.
 * Transfer mesh to out only once all maps succeed. On failure mesh remains
 * owned by the extraction routine. Embedded image bytes always belong to bin.
 * RU: Разрешить все входы выбранного материала из doc и bin длиной size байтов.
 * Передать mesh в out только после успеха всех карт. При отказе сетка остаётся
 * у процедуры извлечения. Байты изображений всегда принадлежат bin. */
modelio_glb_status modelio_gltf_bind_surface(const cgltf_data *doc, const unsigned char *bin,
    size_t size, modelio_gltf_mesh *mesh, modelio_gltf_surface *out)
{
    modelio_gltf_surface result = {0};
    modelio_glb_status status;
    struct {
        const modelio_gltf_texture_ref *ref; /* PBR reference / Ссылка PBR. */
        modelio_gltf_map *map;               /* Matching slot / Соответствующая карта. */
    } bindings[] = {
        {&result.material.base_color_texture, &result.base_color},
        {&result.material.metallic_roughness_texture, &result.metallic_roughness},
        {&result.material.normal_texture, &result.normal},
        {&result.material.occlusion_texture, &result.occlusion},
        {&result.material.emissive_texture, &result.emissive}
    };
    size_t i;
    if (mesh->has_material) {
        status = modelio_gltf_copy_material(doc, mesh->material_index, &result.material);
        if (status != MODELIO_GLB_OK) {
            return status;
        }
    } else {
        result.material = default_material();
    }
    for (i = 0; i < sizeof(bindings) / sizeof(*bindings); ++i) {
        status = bind_map(doc, bin, size, mesh, *bindings[i].ref, bindings[i].map);
        if (status != MODELIO_GLB_OK) {
            return status;
        }
    }
    result.mesh = mesh;
    *out = result;
    return MODELIO_GLB_OK;
}
