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

/* EN: Select the implicit entry for one serial root input.
 * RU: Выбор неявной точки входа для корневого файла последовательной сборки. */
typedef enum LimboScriptEntry
{
    LimboScriptNone,     /* Ordinary module or interface. */
    LimboScriptCommand,  /* .bs shell entry with argv. */
    LimboScriptProgram   /* Workspace .b with an ordinary init() entry. */
} LimboScriptEntry;


/* EN: Reset source origins and choose an entry candidate from the root path.
 * RU: Сбросить происхождение исходников и выбрать возможный вход по пути. */
LimboScriptEntry limbo_script_root(const char *path, int workspace);


/* EN: Translate an authored script origin label to its actual path. Borrow
 * and return name unchanged for other files, including ordinary #line input.
 * RU: Преобразовать метку авторского исходника в его настоящий путь.
 * Для остальных файлов вернуть заимствованное имя без изменений. */
const char *limbo_script_path(const char *name);

/* EN: Return one for the borrowed origin label of a relocated initializer.
 * RU: Вернуть один для заимствованной метки перенесённого инициализатора. */
int limbo_script_initializer(const char *name);

/* EN: Lower borrowed source to an owned module snapshot with mode's entry.
 * On success borrow path through symbol emission. Failure preserves out and length.
 * RU: Преобразовать заимствованный исходник в модуль с входом mode.
 * При успехе заимствовать path до записи символов. При отказе сохранить out/length. */
int limbo_script_wrap(const char *path, LimboScriptEntry mode, const void *source, size_t size,
                      char **out, size_t *length, LimboDiagnostic *error);
#endif
