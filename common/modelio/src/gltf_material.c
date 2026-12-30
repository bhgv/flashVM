/* Copyright (c) 2026 bhgv
 * EN: Renderer-independent core PBR metadata, with no loaded resources.
 * RU: Метаданные PBR без привязки к рендереру и загрузки ресурсов.
 */
#include "gltf_private.h"
#include <float.h>
#include <stdint.h>
#include <string.h>

/* EN: Convert vendor's fixed-up texture pointer to reference, not a loaded
 * image. RU: Преобразовать ссылку библиотеки, не загружать изображение. */
static modelio_gltf_texture_ref copy_texture(const cgltf_data *doc, const cgltf_texture_view *view)
{
    modelio_gltf_texture_ref result = {MODELIO_GLTF_NO_INDEX,0};
    if (view->texture) {
        result.texture_index = cgltf_texture_index(doc,view->texture);
        result.texcoord = (unsigned)view->texcoord;
    }
    return result;
}

/* EN: Copy only core fields. Vendor initializes default factors even when the
 * PBR object is absent. RU: Только поля ядра; defaults и без объекта PBR. */
modelio_glb_status modelio_gltf_copy_material(const cgltf_data *doc, size_t index,
    modelio_gltf_material *out)
{
    const cgltf_material *source = doc->materials+index;
    const cgltf_pbr_metallic_roughness *p = &source->pbr_metallic_roughness;
    modelio_gltf_material result = {0};
    switch (source->alpha_mode) {
    case cgltf_alpha_mode_opaque: result.alpha_mode = MODELIO_GLTF_OPAQUE; break;
    case cgltf_alpha_mode_mask: result.alpha_mode = MODELIO_GLTF_MASK; break;
    case cgltf_alpha_mode_blend: result.alpha_mode = MODELIO_GLTF_BLEND; break;
    default: return MODELIO_GLB_MALFORMED;
    }
    memcpy(result.base_color,p->base_color_factor,sizeof(result.base_color));
    memcpy(result.emissive,source->emissive_factor,sizeof(result.emissive));
    result.metallic = p->metallic_factor;
    result.roughness = p->roughness_factor;
    result.alpha_cutoff = source->alpha_cutoff;
    result.double_sided = source->double_sided != 0;
    result.normal_scale = source->normal_texture.texture ? source->normal_texture.scale : 1;
    result.occlusion_strength = source->occlusion_texture.texture ? source->occlusion_texture.scale : 1;
    result.base_color_texture = copy_texture(doc,&p->base_color_texture);
    result.metallic_roughness_texture = copy_texture(doc,&p->metallic_roughness_texture);
    result.normal_texture = copy_texture(doc,&source->normal_texture);
    result.occlusion_texture = copy_texture(doc,&source->occlusion_texture);
    result.emissive_texture = copy_texture(doc,&source->emissive_texture);
    *out = result;
    return MODELIO_GLB_OK;
}

/* EN/RU: See gltf.h / См. gltf.h. */
modelio_glb_status modelio_gltf_decode_material(const void *data, size_t size,
    size_t material_index, size_t max_bytes, modelio_gltf_material *out)
{
    modelio_glb_info info;
    GltfBudget budget = {0};
    cgltf_data *doc = NULL;
    modelio_glb_status status;
    const float one = 1.0f;
    uint32_t bits = 0;
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_glb_probe(data,size,&info);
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
    budget.limit = max_bytes;
    status = modelio_gltf_parse(&budget,(const char *)data+info.json_offset,
        info.json_size,MODELIO_GLTF_CHECK_MATERIAL,&doc);
    if (status == MODELIO_GLB_OK) {
        if (!doc->asset.version || strcmp(doc->asset.version,"2.0") ||
            (doc->asset.min_version && strcmp(doc->asset.min_version,"2.0"))) {
            status = MODELIO_GLB_UNSUPPORTED;
        } else if (material_index >= doc->materials_count) {
            status = MODELIO_GLB_ARGUMENT;
        } else {
            status = modelio_gltf_copy_material(doc,material_index,out);
        }
    }
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}
