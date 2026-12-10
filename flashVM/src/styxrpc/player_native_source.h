/* Copyright (c) 2026 bhgv
 * EN: Resolve a recorded offset in either installed IDE binary.
 * RU: Сопоставлять записанное смещение с одним из бинарников IDE.
 */
#ifndef FVM_PLAYER_NATIVE_SOURCE_H
#define FVM_PLAYER_NATIVE_SOURCE_H /* Private application symbol lookup. */
#include "flashvm/flashvm.h"
#include <stdint.h>


/* EN: Register the native-frame resolver on the caller-rooted host input.
 * RU: Подключить разрешение нативных кадров к удерживаемому объекту ввода. */
FVM_Result fvm_player_native_source_install(FVM_Context *context, FVM_Object *host);


/* EN: Resolve count ELF addresses using the exact identity of binary. Store
 * up to capacity bytes including NUL in bytes. With names, each line contains
 * the function and source. Return the length or zero on failure/timeout.
 * RU: Разрешить count адресов ELF в binary с заданным identity. Записать в
 * bytes до capacity байт с NUL. При names строки содержат функцию и исходник.
 * Вернуть длину либо ноль при ошибке или истечении времени. */
#if defined(__linux__)
size_t fvm_player_native_symbols(const char *binary, uint64_t identity,
                                 const char *const *addresses, size_t count,
                                 int names, char *bytes, size_t capacity);
#endif

#endif
