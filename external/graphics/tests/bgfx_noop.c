/* Copyright (c) 2026 bhgv
 * EN: Native C99 linkage and lifecycle smoke test, deliberately no GPU.
 * RU: Проверка линковки C99 и жизненного цикла, намеренно без GPU.
 */
#include <bgfx/c99/bgfx.h>
#include <stdio.h>


/* EN: Initialize Noop, verify renderer identity, run a frame and shut down.
 * No parameters; return zero on success or nonzero on any failure.
 * RU: Запустить Noop, проверить тип рендерера, кадр и завершение.
 * Без параметров; вернуть 0 при успехе и ненулевой код при ошибке.
 */
int main(void)
{
    bgfx_init_t options;
    bgfx_init_ctor(&options);
    options.type = BGFX_RENDERER_TYPE_NOOP;
    options.swapChain.width = 16;
    options.swapChain.height = 16;
    if (!bgfx_init(&options)) {
        fprintf(stderr, "bgfx Noop init failed\n");
        return 1;
    }
    if (bgfx_get_renderer_type() != BGFX_RENDERER_TYPE_NOOP) {
        fprintf(stderr, "Unexpected renderer\n");
        bgfx_shutdown();
        return 2;
    }
    bgfx_frame(0);
    bgfx_shutdown();
    puts("PASS bgfx C99 Noop lifecycle (no rendering)");
    return 0;
}
