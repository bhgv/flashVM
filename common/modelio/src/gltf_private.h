/* Copyright (c) 2026 bhgv
 * EN/RU: Private cgltf bridge / Внутренний мост cgltf.
 */
#ifndef MODELIO_GLTF_PRIVATE_H
#define MODELIO_GLTF_PRIVATE_H
#include "modelio/gltf.h"
#include <setjmp.h>
/* Prefix private vendor entry points to coexist with host cgltf.
 * Префикс функций библиотеки для совместимости с cgltf хоста. */
#define cgltf_accessor_index modelio_vendor_cgltf_accessor_index
#define cgltf_accessor_read_float modelio_vendor_cgltf_accessor_read_float
#define cgltf_accessor_read_index modelio_vendor_cgltf_accessor_read_index
#define cgltf_accessor_read_uint modelio_vendor_cgltf_accessor_read_uint
#define cgltf_accessor_unpack_floats modelio_vendor_cgltf_accessor_unpack_floats
#define cgltf_accessor_unpack_indices modelio_vendor_cgltf_accessor_unpack_indices
#define cgltf_animation_channel_index modelio_vendor_cgltf_animation_channel_index
#define cgltf_animation_index modelio_vendor_cgltf_animation_index
#define cgltf_animation_sampler_index modelio_vendor_cgltf_animation_sampler_index
#define cgltf_buffer_index modelio_vendor_cgltf_buffer_index
#define cgltf_buffer_view_data modelio_vendor_cgltf_buffer_view_data
#define cgltf_buffer_view_index modelio_vendor_cgltf_buffer_view_index
#define cgltf_calc_size modelio_vendor_cgltf_calc_size
#define cgltf_camera_index modelio_vendor_cgltf_camera_index
#define cgltf_component_size modelio_vendor_cgltf_component_size
#define cgltf_copy_extras_json modelio_vendor_cgltf_copy_extras_json
#define cgltf_decode_string modelio_vendor_cgltf_decode_string
#define cgltf_decode_uri modelio_vendor_cgltf_decode_uri
#define cgltf_find_accessor modelio_vendor_cgltf_find_accessor
#define cgltf_free modelio_vendor_cgltf_free
#define cgltf_image_index modelio_vendor_cgltf_image_index
#define cgltf_light_index modelio_vendor_cgltf_light_index
#define cgltf_load_buffer_base64 modelio_vendor_cgltf_load_buffer_base64
#define cgltf_load_buffers modelio_vendor_cgltf_load_buffers
#define cgltf_material_index modelio_vendor_cgltf_material_index
#define cgltf_mesh_index modelio_vendor_cgltf_mesh_index
#define cgltf_node_index modelio_vendor_cgltf_node_index
#define cgltf_node_transform_local modelio_vendor_cgltf_node_transform_local
#define cgltf_node_transform_world modelio_vendor_cgltf_node_transform_world
#define cgltf_num_components modelio_vendor_cgltf_num_components
#define cgltf_parse modelio_vendor_cgltf_parse
#define cgltf_parse_file modelio_vendor_cgltf_parse_file
#define cgltf_sampler_index modelio_vendor_cgltf_sampler_index
#define cgltf_scene_index modelio_vendor_cgltf_scene_index
#define cgltf_skin_index modelio_vendor_cgltf_skin_index
#define cgltf_texture_index modelio_vendor_cgltf_texture_index
#define cgltf_validate modelio_vendor_cgltf_validate
#include "../vendor/cgltf/cgltf.h"

typedef union GltfAllocation GltfAllocation;
typedef struct GltfBudget {
    size_t limit; /* User allocation budget / Бюджет выделений. */
    size_t used; /* Live parser bytes / Живые байты парсера. */
    GltfAllocation *head; /* Tracked allocations / Учтённые выделения. */
    modelio_glb_status error; /* First allocator error / Первая ошибка. */
    jmp_buf *escape; /* Active vendor allocation boundary / Граница выделений библиотеки. */
} GltfBudget;

/* EN/RU: Additional metadata preflight / Проверка метаданных. */
#define MODELIO_GLTF_CHECK_SKIN 8 /* Joint and scene fields / Поля костей и сцены. */
#define MODELIO_GLTF_CHECK_COLORS 7 /* Scene and material metadata / Сцена и материалы. */
#define MODELIO_GLTF_CHECK_SCENE 1
#define MODELIO_GLTF_CHECK_CAMERA 2
#define MODELIO_GLTF_CHECK_MATERIAL 3
#define MODELIO_GLTF_CHECK_TEXTURE 4 /* Strict material, texture and sampler metadata / Строгие метаданные. */

#define MODELIO_GLTF_CHECK_IMAGE 5 /* Embedded image records / Встроенные изображения. */
#define MODELIO_GLTF_CHECK_SURFACE 6 /* Shared primitive and material checks / Примитив с материалом. */


/* EN: Check the embedded buffer and its zero padding before reading BIN.
 * RU: Проверить встроенный буфер и его нулевое дополнение до чтения BIN. */
modelio_glb_status modelio_gltf_check_bin(const cgltf_data *doc, const unsigned char *bin, size_t size);


/* EN/RU: Parse checked JSON with allocation budget / Разбор проверенного JSON с бюджетом.
 * budget: shared call budget / общий бюджет; json,size: GLB JSON / JSON GLB;
 * scene_checks: strict scene, camera, material or texture tokens / строгие токены сцены, камер, материалов или текстур;
 * out: owned cgltf metadata / владеющие метаданные.
 */
modelio_glb_status modelio_gltf_parse(GltfBudget *budget, const char *json,
    size_t size, int scene_checks, cgltf_data **out);

/* EN/RU: Discard any remaining parser allocations / Удалить оставшиеся выделения парсера.
 * budget: same parser budget / тот же бюджет парсера.
 */
void modelio_gltf_budget_clear(GltfBudget *budget);


/* EN: Copy preflighted doc material at valid index to out, or reject bad alpha.
 * RU: Скопировать проверенный материал doc по индексу index в out либо отклонить неверный alpha. */
modelio_glb_status modelio_gltf_copy_material(const cgltf_data *doc, size_t index,
    modelio_gltf_material *out);


/* EN: Copy preflighted doc texture at valid index into out without allocation.
 * RU: Скопировать параметры проверенной текстуры doc по индексу index в out без выделений. */
void modelio_gltf_copy_texture(const cgltf_data *doc, size_t index, modelio_gltf_texture *out);


/* EN: Check doc image index and return a borrowed view into bin of size bytes in out.
 * RU: Проверить индекс изображения doc и вернуть в out срез из bin длиной size байтов. */
modelio_glb_status modelio_gltf_locate_image(const cgltf_data *doc, const unsigned char *bin,
    size_t size, size_t index, modelio_gltf_image_view *out);


/* EN: Borrow the checked doc and bin of size bytes. Set out only on success,
 * transferring mesh ownership. Caller still owns mesh on failure.
 * RU: Заимствовать проверенный doc и bin длиной size байтов. Записать out и
 * передать владение mesh только при успехе. При ошибке mesh остаётся у вызывающего. */
modelio_glb_status modelio_gltf_bind_surface(const cgltf_data *doc, const unsigned char *bin,
    size_t size, modelio_gltf_mesh *mesh, modelio_gltf_surface *out);
/* EN: With colors, also check materials. Probe, check float32 and parse strict scene metadata once. Budget is
 * initialized even on refusal; free doc and clear budget on return.
 * RU: С colors проверить и материалы. Проверить GLB и float32, однократно разобрать строгую сцену; budget
 * инициализируется даже при отказе. Освободить doc и очистить budget. */
modelio_glb_status modelio_gltf_parse_scene(const void *data, size_t size, size_t max_bytes,
    int colors, modelio_glb_info *info, GltfBudget *budget, cgltf_data **doc);

/* EN: Extract one prepared scene hierarchy from checked parser metadata.
 * RU: Извлечь иерархию сцены из проверенных метаданных. */
modelio_glb_status modelio_gltf_extract_scene(const cgltf_data *doc, size_t selector,
    size_t remaining, modelio_gltf_scene **out);

/* EN: Validate selected accessor spans and return vertex/index counts without
 * allocating or reading geometry values. RU: Проверить диапазоны и вернуть
 * числа вершин/индексов без выделения и чтения значений геометрии. */
modelio_glb_status modelio_gltf_primitive_layout(const cgltf_data *doc, const unsigned char *bin,
    size_t bin_size, size_t mesh_index, size_t primitive_index, size_t *vertices, size_t *indices);

/* EN: Decode the checked primitive using the already parsed document.
 * RU: Извлечь проверенный примитив из уже разобранного документа. */
modelio_glb_status modelio_gltf_extract_primitive(const cgltf_data *doc, const unsigned char *bin,
    size_t bin_size, size_t mesh_index, size_t primitive_index,
    size_t remaining, modelio_gltf_mesh **out);
#endif
