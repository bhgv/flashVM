/* Copyright (c) 2026 bhgv
 * EN: Internal invocation contract of the FRE adapter.
 * RU: Внутренний договор вызова адаптера FRE.
 */
#ifndef FVM_FRE_VALUES_PRIVATE_HPP
#define FVM_FRE_VALUES_PRIVATE_HPP /* Internal declaration / Внутреннее объявление. */
#include "flashvm/fre_values.h"
#include "flashvm/value.h"

#if defined(_MSC_VER)
#define FVM_FRE_TLS __declspec(thread) /* MSVC per-thread slot / Точка потока MSVC. */
#elif defined(__GNUC__) || defined(__clang__)
#define FVM_FRE_TLS __thread /* GCC/Clang per-thread slot / Точка потока GCC/Clang. */
#elif __cplusplus >= 201103L
#define FVM_FRE_TLS thread_local /* Standard per-thread slot / Стандартный слот потока. */
#else
#error "FRE callbacks require compiler support for native thread-local storage"
#endif

#define FVM_FRE_VALUE_BUDGET (64UL * 1024UL * 1024UL) /* Logical bytes per call / Бюджет вызова в байтах. */


/* EN: Reserve a unique process token shared by context and value handles.
 * Zero means the uintptr_t space is permanently exhausted. No allocation.
 * RU: Выдать уникальный токен процесса для контекста или значения. Ноль
 * означает окончательное исчерпание пространства uintptr_t. Без аллокаций. */
uintptr_t fvm_fre_next_token();


/* [GC:] EN: On the thread owning owner, call trusted function with borrowed ctx
 * and function_data. Convert argc argv values to invocation-local
 * handles. Snapshot the result before cleanup and only change out on success.
 * Caller roots supported Object/collection/bitmap/byte resources. Reject other objects, reentry, undefined, malformed UTF-8 and stale results.
 * RU: В потоке owner вызвать доверенную function с заимствованными ctx и
 * function_data. Преобразовать argc значений argv в локальные дескрипторы.
 * Удержать результат до очистки, менять out только при успехе. Отклонить
 * объекты кроме удерживаемых вызывающим Object, Array, Vector, ByteArray и BitmapData, повторный вход, undefined, неверный UTF-8 и чужие результаты. */
FVM_Result fvm_fre_invoke(FVM_Context *owner, FREContext ctx, FREFunction function,
    void *function_data, unsigned int argc, const FVM_Value *argv, FVM_Value *out);

#endif
