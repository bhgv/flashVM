/* Copyright (c) 2026 bhgv
 * EN: Checked extraction of mesh-local triangles from embedded GLB.
 * RU: Проверенное извлечение локальных треугольников из встроенного GLB.
 */
#include "gltf_private.h"
#include "modelio/gltf_skin.h"
#include <float.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct GltfSpan {
    const unsigned char *bytes; /* First element / Первый элемент. */
    size_t stride; /* Element spacing / Шаг элемента. */
    size_t count; /* Element count / Число элементов. */
    size_t width; /* Number of bytes per element / Байт в элементе. */
} GltfSpan;

/* EN/RU: Validate accessor storage against embedded BIN / Проверить хранение
 * accessor в BIN. doc: metadata / метаданные; bin: borrowed chunk / чанк;
 * a: accessor / доступ; width, component: byte widths / размеры в байтах;
 * indices: packed index flag / признак индексов; out: validated range / диапазон.
 */
static modelio_glb_status span(const cgltf_data *doc, const unsigned char *bin,
    const cgltf_accessor *a, size_t width, size_t component, int indices, GltfSpan *out)
{
    const cgltf_buffer_view *v = a->buffer_view;
    size_t stride;
    if (a->is_sparse || a->normalized || !v || v->has_meshopt_compression ||
        v->buffer != doc->buffers) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    stride = v->stride ? v->stride : width;
    if (!a->count || v->offset > v->buffer->size ||
        v->size > v->buffer->size - v->offset ||
        a->offset > v->size || width > v->size - a->offset ||
        stride < width || (a->offset % component) ||
        (v->offset % component) ||
        (indices ? v->stride != 0 : (v->stride && (stride > 252 || stride % 4))) ||
        (a->count - 1) > (v->size - a->offset - width) / stride ||
        (indices && v->type == cgltf_buffer_view_type_vertices) ||
        (!indices && v->type == cgltf_buffer_view_type_indices)) {
        return MODELIO_GLB_MALFORMED;
    }
    out->bytes = bin + v->offset + a->offset;
    out->stride = stride;
    out->count = a->count;
    out->width = width;
    return MODELIO_GLB_OK;
}

/* EN/RU: Read little-endian unsigned component / Прочитать беззнаковый
 * компонент LE. p: input / вход; width: 1,2,4 bytes / байта.
 */
static uint32_t read_uint(const unsigned char *p, size_t width)
{
    uint32_t value = 0;
    size_t i;
    for (i = 0; i < width; ++i) {
        value |= (uint32_t)p[i] << (8 * i);
    }
    return value;
}

/* EN/RU: Decode finite binary32 components / Декодировать конечные binary32.
 * src: element / элемент; dest: output / выход; n: components / компоненты.
 */
static int read_floats(const unsigned char *src, float *dest, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i) {
        uint32_t bits = read_uint(src + 4 * i, 4);
        if ((bits & UINT32_C(0x7f800000)) == UINT32_C(0x7f800000)) {
            return 0;
        }
        memcpy(dest + i, &bits, sizeof(bits));
    }
    return 1;
}

/* EN/RU: Admit exactly supported local attribute semantics / Допустить только
 * поддерживаемые локальные атрибуты. doc,bin: metadata/data / метаданные/данные;
 * p: selected primitive / примитив; attrs: three spans / три диапазона.
 * links: optional joint and weight spans / необязательные кости и веса.
 */
static modelio_glb_status attributes(const cgltf_data *doc, const unsigned char *bin,
    const cgltf_primitive *p, GltfSpan attrs[3], GltfSpan *links)
{
    static const char *const names[3] = { "POSITION", "NORMAL", "TEXCOORD_0" };
    size_t i, k;
    for (i = 0; i < p->attributes_count; ++i) {
        const cgltf_attribute *attr = p->attributes + i;
        const cgltf_accessor *a = attr->data;
        modelio_glb_status status;
        for (k = 0; k < 3; ++k) {
            if (attr->name && !strcmp(attr->name, names[k])) {
                break;
            }
        }
        if (links && k == 3 && attr->name &&
            (!strcmp(attr->name, "JOINTS_0") || !strcmp(attr->name, "WEIGHTS_0"))) {
            int weights = !strcmp(attr->name, "WEIGHTS_0");
            size_t width = cgltf_component_size(a->component_type);
            if (links[weights].bytes || a->type != cgltf_type_vec4 ||
                (weights ? a->component_type != cgltf_component_type_r_32f :
                 (a->component_type != cgltf_component_type_r_8u &&
                  a->component_type != cgltf_component_type_r_16u))) {
                return MODELIO_GLB_UNSUPPORTED;
            }
            status = span(doc, bin, a, MODELIO_SKIN_LINKS * width, width, 0, links + weights);
            if (status != MODELIO_GLB_OK) {
                return status;
            }
            continue;
        }
        if (k == 3 || a->component_type != cgltf_component_type_r_32f ||
            a->type != (k == 2 ? cgltf_type_vec2 : cgltf_type_vec3)) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (attrs[k].bytes) {
            return MODELIO_GLB_MALFORMED;
        }
        status = span(doc, bin, a, k == 2 ? 8 : 12, 4, 0, &attrs[k]);
        if (status != MODELIO_GLB_OK) {
            return status;
        }
    }
    if (!attrs[0].bytes ||
        (attrs[1].bytes && attrs[1].count != attrs[0].count) ||
        (attrs[2].bytes && attrs[2].count != attrs[0].count)) {
        return MODELIO_GLB_MALFORMED;
    }
    return MODELIO_GLB_OK;
}

/* EN/RU: Validate and fill index triples / Проверить и заполнить тройки.
 * mesh: allocated output / выход; ind: index span or empty / диапазон или пустой.
 */
static int fill_indices(modelio_gltf_mesh *mesh, const GltfSpan *ind)
{
    size_t i;
    for (i = 0; i < mesh->index_count; ++i) {
        if (ind->bytes) {
            uint32_t value = read_uint(ind->bytes + i * ind->stride, ind->width);
            uint32_t reserved = ind->width == 1 ? UINT32_C(255) :
                (ind->width == 2 ? UINT32_C(65535) : UINT32_MAX);
            if (value == reserved || value >= mesh->vertex_count) {
                return 0;
            }
            mesh->indices[i] = (size_t)value;
        } else {
            mesh->indices[i] = i;
        }
    }
    return 1;
}

/* EN/RU: Release owned arrays and mesh / Освободить массивы и сетку.
 * mesh: result or NULL / результат или NULL. */
void modelio_gltf_free(modelio_gltf_mesh *mesh)
{
    if (mesh) {
        free(mesh->vertices);
        free(mesh->indices);
        free(mesh);
    }
}

/* EN/RU: Allocate result within remaining live budget / Выделить результат
 * в остатке бюджета. attrs,ind: spans / диапазоны; remaining: bytes / байты;
 * out: completed mesh / готовая сетка.
 */
static modelio_glb_status build_mesh(const GltfSpan attrs[3], const GltfSpan *ind,
    size_t remaining, modelio_gltf_mesh **out)
{
    size_t nv = attrs[0].count;
    size_t ni = ind->bytes ? ind->count : nv;
    size_t i;
    modelio_gltf_mesh *mesh;
    if (!ni || ni % 3) {
        return MODELIO_GLB_MALFORMED;
    }
    if (remaining < sizeof(*mesh)) {
        return MODELIO_GLB_LIMIT;
    }
    remaining -= sizeof(*mesh);
    if (nv > remaining / sizeof(modelio_gltf_vertex)) {
        return MODELIO_GLB_LIMIT;
    }
    remaining -= nv * sizeof(modelio_gltf_vertex);
    if (ni > remaining / sizeof(size_t)) {
        return MODELIO_GLB_LIMIT;
    }
    mesh = (modelio_gltf_mesh *)calloc(1, sizeof(*mesh));
    if (!mesh) {
        return MODELIO_GLB_MEMORY;
    }
    mesh->vertices = (modelio_gltf_vertex *)calloc(nv, sizeof(*mesh->vertices));
    mesh->indices = (size_t *)malloc(ni * sizeof(*mesh->indices));
    if (!mesh->vertices || !mesh->indices) {
        modelio_gltf_free(mesh);
        return MODELIO_GLB_MEMORY;
    }
    mesh->vertex_count = nv;
    mesh->index_count = ni;
    mesh->has_normals = attrs[1].bytes != NULL;
    mesh->has_texcoords = attrs[2].bytes != NULL;
    for (i = 0; i < nv; ++i) {
        modelio_gltf_vertex *v = mesh->vertices + i;
        if (!read_floats(attrs[0].bytes + i * attrs[0].stride, v->position, 3) ||
            (mesh->has_normals && !read_floats(attrs[1].bytes + i * attrs[1].stride, v->normal, 3)) ||
            (mesh->has_texcoords && !read_floats(attrs[2].bytes + i * attrs[2].stride, v->texcoord, 2))) {
            modelio_gltf_free(mesh);
            return MODELIO_GLB_MALFORMED;
        }
    }
    if (!fill_indices(mesh, ind)) {
        modelio_gltf_free(mesh);
        return MODELIO_GLB_MALFORMED;
    }
    *out = mesh;
    return MODELIO_GLB_OK;
}

/* EN/RU: Select exact mesh/primitive and checked spans / Выбрать точный
 * примитив и проверенные диапазоны. doc: metadata / метаданные;
 * bin,bin_size: chunk / чанк; mesh_index,primitive_index: selectors / индексы;
 * attrs,ind,links: geometry and optional skin spans / геометрия и веса; primitive: borrowed metadata / диапазоны, метаданные.
 */
static modelio_glb_status primitive_spans(const cgltf_data *doc, const unsigned char *bin,
    size_t bin_size, size_t mesh_index, size_t primitive_index,
    GltfSpan attrs[3], GltfSpan *ind, const cgltf_primitive **primitive, GltfSpan *links)
{
    const cgltf_primitive *p;
    const cgltf_mesh *source;
    modelio_glb_status status;
    status = modelio_gltf_check_bin(doc, bin, bin_size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (mesh_index >= doc->meshes_count) {
        return MODELIO_GLB_MALFORMED;
    }
    source = &doc->meshes[mesh_index];
    if (primitive_index >= source->primitives_count) {
        return MODELIO_GLB_MALFORMED;
    }
    p = &source->primitives[primitive_index];
    if (p->type != cgltf_primitive_type_triangles || p->has_draco_mesh_compression ||
        p->targets_count || source->weights_count) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    memset(attrs, 0, 3*sizeof(*attrs));
    memset(ind, 0, sizeof(*ind));
    status = attributes(doc, bin, p, attrs, links);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (p->indices) {
        size_t width;
        switch (p->indices->component_type) {
        case cgltf_component_type_r_8u:
            width = 1;
            break;
        case cgltf_component_type_r_16u:
            width = 2;
            break;
        case cgltf_component_type_r_32u:
            width = 4;
            break;
        default:
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (p->indices->type != cgltf_type_scalar) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        status = span(doc, bin, p->indices, width, width, 1, ind);
        if (status != MODELIO_GLB_OK) {
            return status;
        }
    }
    *primitive = p;
    return MODELIO_GLB_OK;
}


/* EN/RU: Contract/Договор — gltf_private.h. */
modelio_glb_status modelio_gltf_primitive_layout(const cgltf_data *doc, const unsigned char *bin,
    size_t bin_size, size_t mesh_index, size_t primitive_index, size_t *vertices, size_t *indices)
{
    GltfSpan attrs[3], ind;
    const cgltf_primitive *p = NULL;
    modelio_glb_status status = primitive_spans(doc,bin,bin_size,mesh_index,primitive_index,attrs,&ind,&p,NULL);
    if (status == MODELIO_GLB_OK) {
        size_t ni = ind.bytes ? ind.count : attrs[0].count;
        if (!ni || ni % 3) {
            return MODELIO_GLB_MALFORMED;
        }
        *vertices = attrs[0].count;
        *indices = ni;
    }
    return status;
}


/* EN/RU: Contract/Договор — gltf_private.h. */
modelio_glb_status modelio_gltf_extract_primitive(const cgltf_data *doc, const unsigned char *bin,
    size_t bin_size, size_t mesh_index, size_t primitive_index,
    size_t remaining, modelio_gltf_mesh **out)
{
    GltfSpan attrs[3], ind;
    const cgltf_primitive *p = NULL;
    modelio_glb_status status = primitive_spans(doc,bin,bin_size,mesh_index,primitive_index,attrs,&ind,&p,NULL);
    if (status == MODELIO_GLB_OK) {
        status = build_mesh(attrs, &ind, remaining, out);
    }
    if (status == MODELIO_GLB_OK && p->material) {
        (*out)->has_material = 1;
        (*out)->material_index = (size_t)(p->material - doc->materials);
    }
    return status;
}


/* EN: Parse data of size bytes with max_bytes peak budget. Select mesh_index
 * and primitive_index. Publish one owned mesh in out, or in surface with
 * material and borrowed maps if requested. No output changes on failure.
 * RU: Разобрать data длиной size с общим бюджетом max_bytes. Выбрать mesh_index
 * и primitive_index. Выдать сетку в out или в surface с материалом и срезами
 * карт по запросу. Сохранить выходы при отказе. */
static modelio_glb_status decode(const void *data, size_t size, size_t mesh_index,
    size_t primitive_index, size_t max_bytes, modelio_gltf_mesh **out, modelio_gltf_surface *surface)
{
    modelio_gltf_mesh *mesh = NULL;
    const unsigned char *bytes = (const unsigned char *)data;
    modelio_glb_info info;
    GltfBudget budget;
    cgltf_data *doc = NULL;
    modelio_glb_status status;
    const float one = 1.0f;
    uint32_t one_bits = 0;
    if (!out && !surface) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_glb_probe(data, size, &info);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (!info.has_bin || sizeof(float) != 4 || FLT_RADIX != 2 ||
        FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    memcpy(&one_bits, &one, sizeof(one_bits));
    if (one_bits != UINT32_C(0x3f800000)) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    memset(&budget, 0, sizeof(budget));
    budget.limit = max_bytes;
    status = modelio_gltf_parse(&budget, (const char *)bytes + info.json_offset,
        info.json_size, surface ? MODELIO_GLTF_CHECK_SURFACE : 0, &doc);
    if (status == MODELIO_GLB_OK) {
        status = modelio_gltf_extract_primitive(doc, bytes + info.bin_offset, info.bin_size, mesh_index,
            primitive_index, budget.limit - budget.used, &mesh);
    }
    if (status == MODELIO_GLB_OK) {
        if (surface) {
            status = modelio_gltf_bind_surface(doc, bytes + info.bin_offset, info.bin_size, mesh, surface);
            if (status != MODELIO_GLB_OK) {
                modelio_gltf_free(mesh);
            }
        } else {
            *out = mesh;
        }
    }
    if (doc) {
        cgltf_free(doc);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}


/* EN: Decode one owned mesh from data and size at the two zero-based indices.
 * max_bytes bounds peak allocations. See gltf.h for out ownership and failures.
 * RU: Извлечь владеющую сетку из data длиной size по двум индексам с нуля.
 * max_bytes ограничивает выделения. Владение out и отказы описаны в gltf.h. */
modelio_glb_status modelio_gltf_decode_primitive(const void *data, size_t size,
    size_t mesh_index, size_t primitive_index, size_t max_bytes, modelio_gltf_mesh **out)
{
    return decode(data, size, mesh_index, primitive_index, max_bytes, out, NULL);
}


/* EN: Decode a mesh and resolve core material inputs from the same document.
 * RU: Извлечь сетку и разрешить основные карты материала из того же документа.
 * EN/RU: Parameters, ownership and results / Параметры, владение и результат — modelio/gltf.h. */
modelio_glb_status modelio_gltf_decode_surface(const void *data, size_t size,
    size_t mesh_index, size_t primitive_index, size_t max_bytes, modelio_gltf_surface *out)
{
    return decode(data, size, mesh_index, primitive_index, max_bytes, NULL, out);
}

#include "gltf_skin.inc"
#include "gltf_motion.inc"
