/* Copyright (c) 2026 bhgv
 * EN: Validate a GLB BIN buffer and borrow an encoded image from it.
 * RU: Проверка буфера BIN в GLB и заимствование закодированного изображения.
 */
#include "gltf_private.h"
#include <string.h>

#define GLTF_BIN_MAX_PADDING 3u /* Four-byte chunk alignment / Выравнивание чанка на четыре байта. */


/* EN: Compare buffer zero in doc to the probed bin span of size bytes.
 * RU: Сопоставить буфер ноль из doc с проверенным чанком bin длиной size байт. */
modelio_glb_status modelio_gltf_check_bin(const cgltf_data *doc, const unsigned char *bin, size_t size)
{
    size_t i;
    if (!doc->asset.version || strcmp(doc->asset.version, "2.0") ||
        (doc->asset.min_version && strcmp(doc->asset.min_version, "2.0")) ||
        doc->extensions_required_count || !doc->buffers_count || doc->buffers[0].uri) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    if (!doc->buffers[0].size || doc->buffers[0].size > size ||
        size - doc->buffers[0].size > GLTF_BIN_MAX_PADDING) {
        return MODELIO_GLB_MALFORMED;
    }
    for (i = doc->buffers[0].size; i < size; ++i) {
        if (bin[i]) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return MODELIO_GLB_OK;
}


/* EN: Resolve only the requested image index. Publish a slice into the
 * borrowed bin after checking the declared length, excluding chunk padding.
 * RU: Разрешить только нужный индекс. Выдать срез заимствованного bin после
 * проверки объявленной длины, исключая дополнение чанка. */
modelio_glb_status modelio_gltf_locate_image(const cgltf_data *doc, const unsigned char *bin,
    size_t size, size_t index, modelio_gltf_image_view *out)
{
    const cgltf_image *image;
    const cgltf_buffer_view *view;
    modelio_gltf_image_view result = {0};
    modelio_glb_status status;
    if (index >= doc->images_count) {
        return MODELIO_GLB_ARGUMENT;
    }
    image = doc->images + index;
    if (image->uri) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    view = image->buffer_view;
    if (!view || !view->buffer || !image->mime_type || !view->size || view->stride) {
        return MODELIO_GLB_MALFORMED;
    }
    if (view->buffer != doc->buffers) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    status = modelio_gltf_check_bin(doc, bin, size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (view->offset > view->buffer->size || view->size > view->buffer->size - view->offset) {
        return MODELIO_GLB_MALFORMED;
    }
    if (!strcmp(image->mime_type, "image/png")) {
        result.type = MODELIO_GLTF_IMAGE_PNG;
    } else if (!strcmp(image->mime_type, "image/jpeg")) {
        result.type = MODELIO_GLTF_IMAGE_JPEG;
    } else {
        return MODELIO_GLB_UNSUPPORTED;
    }
    result.data = bin + view->offset;
    result.size = view->size;
    result.buffer_view_index = cgltf_buffer_view_index(doc, view);
    *out = result;
    return MODELIO_GLB_OK;
}


/* EN/RU: See modelio/gltf.h / См. modelio/gltf.h. */
modelio_glb_status modelio_gltf_view_image(const void *data, size_t size,
    size_t image_index, size_t max_bytes, modelio_gltf_image_view *out)
{
    modelio_glb_info info;
    GltfBudget budget = {0};
    cgltf_data *doc = NULL;
    modelio_glb_status status;
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_glb_probe(data, size, &info);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    budget.limit = max_bytes;
    status = modelio_gltf_parse(&budget, (const char *)data + info.json_offset,
        info.json_size, MODELIO_GLTF_CHECK_IMAGE, &doc);
    if (status == MODELIO_GLB_OK) {
        status = modelio_gltf_locate_image(doc, (const unsigned char *)data + info.bin_offset,
            info.bin_size, image_index, out);
    }
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}
