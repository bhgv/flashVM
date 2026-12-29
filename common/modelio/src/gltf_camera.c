/* Copyright (c) 2026 bhgv
 * EN: Static camera metadata and checked backend-independent projection.
 * RU: Метаданные камеры и проверяемая проекция, независимая от backend.
 */
#include "gltf_private.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define MODELIO_PI 3.14159265358979323846

/* EN: Validate projection data without reading unused fields.
 * RU: Проверить данные проекции без чтения неиспользуемых полей. */
static int valid_camera(const modelio_gltf_camera *c)
{
    if (!isfinite(c->znear) || c->has_zfar > 1 || c->has_aspect_ratio > 1 ||
        (c->has_zfar && (!isfinite(c->zfar) || c->zfar <= c->znear))) {
        return 0;
    }
    if (c->kind == MODELIO_GLTF_PERSPECTIVE) {
        return c->znear > 0 && isfinite(c->yfov) && c->yfov > 0 &&
            (!c->has_aspect_ratio || (isfinite(c->aspect_ratio) && c->aspect_ratio > 0));
    }
    return c->kind == MODELIO_GLTF_ORTHOGRAPHIC && c->znear >= 0 &&
        c->has_zfar && !c->has_aspect_ratio &&
        isfinite(c->xmag) && c->xmag != 0 && isfinite(c->ymag) && c->ymag != 0;
}


/* EN: Copy parsed fields into a plain caller-owned record; no pointers.
 * RU: Скопировать разобранные поля в простую запись вызывающего, без указателей. */
static modelio_glb_status copy_camera(const cgltf_camera *source, modelio_gltf_camera *out)
{
    modelio_gltf_camera result = {0};
    if (source->type == cgltf_camera_type_perspective) {
        const cgltf_camera_perspective *p = &source->data.perspective;
        result.kind = MODELIO_GLTF_PERSPECTIVE;
        result.has_aspect_ratio = p->has_aspect_ratio != 0;
        result.has_zfar = p->has_zfar != 0;
        result.znear = p->znear;
        result.zfar = p->zfar;
        result.aspect_ratio = p->aspect_ratio;
        result.yfov = p->yfov;
    } else if (source->type == cgltf_camera_type_orthographic) {
        const cgltf_camera_orthographic *p = &source->data.orthographic;
        result.kind = MODELIO_GLTF_ORTHOGRAPHIC;
        result.has_zfar = 1;
        result.znear = p->znear;
        result.zfar = p->zfar;
        result.xmag = p->xmag;
        result.ymag = p->ymag;
    } else {
        return MODELIO_GLB_MALFORMED;
    }
    if (!valid_camera(&result)) {
        return MODELIO_GLB_MALFORMED;
    }
    *out = result;
    return MODELIO_GLB_OK;
}


/* EN/RU: See gltf.h / См. gltf.h. */
modelio_glb_status modelio_gltf_decode_camera(const void *data, size_t size,
    size_t camera_index, size_t max_bytes, modelio_gltf_camera *out)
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
        info.json_size,MODELIO_GLTF_CHECK_CAMERA,&doc);
    if (status == MODELIO_GLB_OK) {
        if (!doc->asset.version || strcmp(doc->asset.version,"2.0") ||
            (doc->asset.min_version && strcmp(doc->asset.min_version,"2.0"))) {
            status = MODELIO_GLB_UNSUPPORTED;
        } else if (camera_index >= doc->cameras_count) {
            status = MODELIO_GLB_ARGUMENT;
        } else {
            status = copy_camera(doc->cameras+camera_index,out);
        }
    }
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}


/* EN/RU: See gltf.h / См. gltf.h. */
modelio_glb_status modelio_gltf_camera_projection(const modelio_gltf_camera *camera,
    float viewport_aspect, float out[16])
{
    double m[16] = {0};
    float result[16];
    double n, f, ratio, scale;
    size_t i;
    if (!camera || !out || !valid_camera(camera)) {
        return MODELIO_GLB_ARGUMENT;
    }
    n = camera->znear;
    f = camera->has_zfar ? camera->zfar : 0;
    if (camera->kind == MODELIO_GLTF_PERSPECTIVE) {
        ratio = camera->has_aspect_ratio ? camera->aspect_ratio : viewport_aspect;
        if (!isfinite(ratio) || ratio <= 0 || camera->yfov >= MODELIO_PI) {
            return MODELIO_GLB_ARGUMENT;
        }
        scale = 1.0/tan(camera->yfov*0.5);
        m[0] = scale/ratio;
        m[5] = scale;
        m[11] = -1;
        m[10] = camera->has_zfar ? (f+n)/(n-f) : -1;
        m[14] = camera->has_zfar ? (2*f*n)/(n-f) : -2*n;
    } else {
        m[0] = 1.0/camera->xmag;
        m[5] = 1.0/camera->ymag;
        m[10] = 2.0/(n-f);
        m[14] = (f+n)/(n-f);
        m[15] = 1;
    }
    for (i = 0; i < 16; ++i) {
        if (!isfinite(m[i]) || m[i] > FLT_MAX || m[i] < -FLT_MAX) {
            return MODELIO_GLB_LIMIT;
        }
        result[i] = (float)m[i];
        if (m[i] != 0 && result[i] == 0) {
            return MODELIO_GLB_LIMIT;
        }
    }
    memcpy(out,result,sizeof(result));
    return MODELIO_GLB_OK;
}
