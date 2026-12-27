/* Copyright (c) 2026 bhgv
 * EN: Compile-only C99 interface probe for the pinned bgfx source group.
 * RU: Проверка компиляции C99-интерфейса закреплённой группы bgfx.
 */
#include <bgfx/c99/bgfx.h>

#if BGFX_API_VERSION != 178
#error Unsupported bgfx API revision
#endif


/* EN: Exercise the declarations used by a future C adapter. This function
 * is never linked or called by FlashVM; successful object compilation proves
 * C99 header compatibility, not library linkage or renderer operation.
 * RU: Проверить объявления будущего C-адаптера. Функция не линкуется
 * и не вызывается FlashVM; компиляция доказывает совместимость заголовка
 * с C99, а не линковку библиотеки или работу рендерера.
 */
void fvm_bgfx_c99_compile_probe(void)
{
    void (*init_ctor)(bgfx_init_t *) = bgfx_init_ctor;
    uint8_t (*renderers)(uint8_t, bgfx_renderer_type_t *) = bgfx_get_supported_renderers;
    bgfx_renderer_type_t (*renderer)(void) = bgfx_get_renderer_type;
    void (*destroy_vertex)(bgfx_vertex_buffer_handle_t) = bgfx_destroy_vertex_buffer;
    bgfx_vertex_buffer_handle_t (*create_vertex)(const bgfx_memory_t *,
        const bgfx_vertex_layout_t *, uint16_t) = bgfx_create_vertex_buffer;
    (void)init_ctor;
    (void)renderers;
    (void)renderer;
    (void)destroy_vertex;
    (void)create_vertex;
}
