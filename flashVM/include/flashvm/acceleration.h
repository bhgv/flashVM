/* Copyright (c) 2026 bhgv
 * EN: Runtime compute capabilities and synchronous byte movement.
 * RU: Возможности вычислений среды и синхронное перемещение байтов.
 */
#ifndef FLASHVM_ACCELERATION_H
#define FLASHVM_ACCELERATION_H
#include "flashvm.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_ACCELERATION_PORTABLE 0U /* Baseline CPU / Переносимый CPU. */
#define FVM_ACCELERATION_SSE2 1U     /* x86 128-bit SIMD / x86 SIMD 128 бит. */
#define FVM_ACCELERATION_AVX2 2U     /* x86 256-bit SIMD / x86 SIMD 256 бит. */
#define FVM_ACCELERATION_NEON 3U     /* AArch64 Advanced SIMD / AArch64 SIMD. */


/* EN: Return the detected and compiled compute backend for this runtime.
 * Runtime is borrowed and live; backend is caller-owned, unchanged on
 * invalid argument. Safe concurrently with context execution, not destruction.
 * RU: Прочитать выбранный доступный backend среды. Среда должна жить;
 * результат принадлежит вызывающему и не меняется при ошибке. Допустимо
 * параллельно с контекстами, но не с уничтожением среды. */
FVM_API FVM_Result fvm_runtime_acceleration(const FVM_Runtime *runtime, unsigned int *backend);


/* EN: Return selected explicit SIMD copy backend, or PORTABLE for libc
 * (which may itself use vector instructions). Same lifetime as CPU query.
 * RU: Прочитать выбор явного SIMD-копирования или PORTABLE для libc
 * (сама libc может использовать SIMD). Срок жизни как у запроса CPU. */
FVM_API FVM_Result fvm_runtime_copy_backend(const FVM_Runtime *runtime, unsigned int *backend);


/* EN: Synchronously move size bytes, including overlapping ranges. Both
 * buffers must have valid extent; null is allowed only at size zero.
 * Runtime and buffers are borrowed until return. An admitted synchronous
 * host DMA callback may be attempted for a disjoint large range.
 * RU: Синхронно переместить size байтов, включая перекрытие. Буферы должны
 * иметь допустимый размер; null допустим только при size=0. Среда и буферы
 * заимствуются до возврата. Для большого непересекающегося диапазона
 * возможен допущенный синхронный DMA callback хоста. */
FVM_API FVM_Result fvm_runtime_copy_bytes(const FVM_Runtime *runtime, void *destination,
    const void *source, size_t size);

#ifdef __cplusplus
}
#endif
#endif
