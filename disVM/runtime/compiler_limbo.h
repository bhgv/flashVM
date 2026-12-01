/* Copyright (c) 2026 bhgv
 * EN: Native parts of the named Limbo build, sharing the Dis compiler result.
 * RU: Нативная сборка именованного Limbo-исходника с общим результатом компилятора.
 */
#ifndef DVM_COMPILER_LIMBO_H
#define DVM_COMPILER_LIMBO_H
#include "../compiler/compiler_engine.h"
#include "vfs/namespace.h"


/* EN: Compile a borrowed source snapshot at absolute logical path, with
 * optimize=0/1. Borrow the caller's pinned namespace for includes. Initialises
 * output with independently owned Dis/symbol bytes or a diagnostic. Blocks
 * outside managed admission, using only copied C bytes.
 * RU: Собрать снимок по абсолютному логическому path, optimize=0/1. Для include
 * использовать удержанный namespace caller. output получает собственные Dis
 * и символы либо диагностику. Блокирует вне допуска, на копиях в C. */
void dvm_compile_limbo(DVM_Namespace *group, const char *path, unsigned char *source,
                       size_t size, int optimize, DvmCompileOutput *output);


/* EN: Serve the private compiler socket through EOF. sdk is the trusted
 * package directory containing include/limbo. Borrow all arguments, including
 * matched root source/size. Return one on EOF, zero on protocol/I/O failure.
 * RU: Обслужить закрытый сокет до EOF. sdk — доверенный каталог пакета с
 * include/limbo. Все входы заимствованы. Один при EOF, ноль при ошибке обмена. */
int dvm_compile_limbo_inputs(int fd, DVM_Namespace *group, const char *sdk, const char *path,
                             unsigned char *source, size_t size);
#endif
