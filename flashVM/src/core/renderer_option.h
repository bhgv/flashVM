/* Copyright (c) 2027 bhgv
 * EN: Shared CLI renderer names for the standalone and paired players.
 * RU: Общие имена режимов вывода для отдельного и парного плееров.
 */
#ifndef FLASHVM_RENDERER_OPTION_H
#define FLASHVM_RENDERER_OPTION_H
#include "flashvm/stage3d_renderer.h"
#include <string.h>


/* EN: Map a borrowed, non-null command line argument to a host policy.
 * Return -1 on unknown names. Do not initialize a display or probe a driver.
 * RU: Сопоставить непустой указатель на аргумент запуска с режимом хоста.
 * Неизвестному имени соответствует -1. Экран и драйвер не открываются. */
static int fvm_renderer_option(const char *name)
{
    return !strcmp(name, "auto") ? FVM_STAGE3D_AUTO :
        !strcmp(name, "cpu") ? FVM_STAGE3D_CPU :
        !strcmp(name, "gles3") ? FVM_STAGE3D_GLES3 :
        !strcmp(name, "gles3-software") ? FVM_STAGE3D_ALLOW_SOFTWARE_GL : -1;
}

#endif
