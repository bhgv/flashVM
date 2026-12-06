/* Copyright (c) 2026 bhgv
 * EN: Expose a private IDE catalogue as two copied scalar properties.
 * RU: Выдать внутренний каталог IDE двумя скопированными скалярами.
 */
#ifndef FVM_PAIRED_PLAYER_CATALOG_H
#define FVM_PAIRED_PLAYER_CATALOG_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C" {
#endif

/* [GC:] EN: Set language and newline-separated name/kind rows on rooted input.
 * Call once after installing standard classes, before executing the movie.
 * RU: Записать язык и строки имя/категория в закреплённый input после
 * установки стандартных классов, до запуска ролика. */
FVM_Result fvm_paired_catalog_install(FVM_Context *context, FVM_Object *input);

#ifdef __cplusplus
}
#endif
#endif
