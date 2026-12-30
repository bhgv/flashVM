/* Copyright (c) 2026 bhgv
 * EN: Renderer-independent texture and sampler metadata without image access.
 * RU: Метаданные текстуры и sampler без привязки к рендереру и доступа к изображению.
 */
#include "gltf_private.h"
#include <string.h>

/* EN: Copy fixed-up indices and exact sampling values after strict preflight.
 * RU: Скопировать проверенные индексы и точные параметры выборки. */
void modelio_gltf_copy_texture(const cgltf_data *doc, size_t index, modelio_gltf_texture *out)
{
    const cgltf_texture *texture = doc->textures + index;
    const cgltf_sampler *sampler = texture->sampler;
    modelio_gltf_texture result = {0};
    result.image_index = texture->image ? cgltf_image_index(doc,texture->image) : MODELIO_GLTF_NO_INDEX;
    result.sampler_index = sampler ? cgltf_sampler_index(doc,sampler) : MODELIO_GLTF_NO_INDEX;
    result.mag_filter = sampler ? (modelio_gltf_filter)sampler->mag_filter : MODELIO_GLTF_FILTER_AUTO;
    result.min_filter = sampler ? (modelio_gltf_filter)sampler->min_filter : MODELIO_GLTF_FILTER_AUTO;
    result.wrap_s = sampler ? (modelio_gltf_wrap)sampler->wrap_s : MODELIO_GLTF_WRAP_REPEAT;
    result.wrap_t = sampler ? (modelio_gltf_wrap)sampler->wrap_t : MODELIO_GLTF_WRAP_REPEAT;
    *out = result;
}

/* EN/RU: See gltf.h / См. gltf.h. */
modelio_glb_status modelio_gltf_decode_texture(const void *data, size_t size,
    size_t texture_index, size_t max_bytes, modelio_gltf_texture *out)
{
    modelio_glb_info info;
    GltfBudget budget = {0};
    cgltf_data *doc = NULL;
    modelio_glb_status status;
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_glb_probe(data,size,&info);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    budget.limit = max_bytes;
    status = modelio_gltf_parse(&budget,(const char *)data+info.json_offset,
        info.json_size,MODELIO_GLTF_CHECK_TEXTURE,&doc);
    if (status == MODELIO_GLB_OK) {
        if (!doc->asset.version || strcmp(doc->asset.version,"2.0") ||
            (doc->asset.min_version && strcmp(doc->asset.min_version,"2.0"))) {
            status = MODELIO_GLB_UNSUPPORTED;
        } else if (texture_index >= doc->textures_count) {
            status = MODELIO_GLB_ARGUMENT;
        } else {
            modelio_gltf_copy_texture(doc,texture_index,out);
        }
    }
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}
