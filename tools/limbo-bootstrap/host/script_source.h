/* Copyright (c) 2026 bhgv
 * EN: Lower a Coco/R script tree into a Limbo module with an implicit entry.
 * RU: Преобразование дерева скрипта Coco/R в модуль с неявным входом.
 */
#ifndef LIMBO_SCRIPT_SOURCE_H
#define LIMBO_SCRIPT_SOURCE_H
#include "frontend.h"

#define LIMBO_SCRIPT_GENERATED "/__limbo_script_generated" /* Synthetic positions omitted from runtime traces. */
#define LIMBO_SCRIPT_AUTHORED "/__limbo_script_source"     /* Original physical coordinates before path substitution. */
#define LIMBO_SCRIPT_INITIALIZER "/__limbo_script_init"   /* Same authored coordinates, with module-scope targets. */

/* EN: Borrow the root source's stable compiler path. Return one for .bs.
 * Updates only the serialized compiler job's origin name.
 * RU: Заимствовать устойчивый путь корневого файла компилятора. Вернуть
 * один для .bs и запомнить его имя на время последовательной компиляции. */
int limbo_script_root(const char *path);

/* EN: Translate an authored script origin label to its actual path. Borrow
 * and return name unchanged for other files, including ordinary #line input.
 * RU: Преобразовать метку авторского исходника в его настоящий путь.
 * Для остальных файлов вернуть заимствованное имя без изменений. */
const char *limbo_script_path(const char *name);

/* EN: Return one for the borrowed origin label of a relocated initializer.
 * RU: Вернуть один для заимствованной метки перенесённого инициализатора. */
int limbo_script_initializer(const char *name);

/* EN: Borrow source and write an owned module snapshot to out/length on
 * success. On failure return zero with a copied original diagnostic.
 * RU: По заимствованному исходнику вернуть собственную копию модуля
 * и её длину. При отказе вернуть ноль и исходную диагностику. */
int limbo_script_wrap(const void *source, size_t size, char **out, size_t *length, LimboDiagnostic *error);
#endif
