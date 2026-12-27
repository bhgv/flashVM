/* Copyright (c) 2026 bhgv
 * EN: Native context registry lifetime, with no managed heap references.
 * RU: Время жизни нативного реестра без ссылок в управляемую кучу.
 */
#ifndef FVM_CORE_CURSOR_IMAGE_HPP
#define FVM_CORE_CURSOR_IMAGE_HPP
#include "flashvm/flashvm.h"

/* EN: Release custom selection when a standard shape is requested.
 * RU: Снять выбор собственного курсора при стандартном запросе. */
void fvm_cursor_image_clear_selection(FVM_Context *);

/* EN: End the context's native registry lifetime.
 * RU: Завершить время жизни нативного реестра контекста. */
void fvm_cursor_image_cleanup(FVM_Context *);
#endif
