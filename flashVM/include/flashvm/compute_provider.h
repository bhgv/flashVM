/* Copyright (c) 2026 bhgv
 * EN: Startup admission of synchronous host FFT and DMA/bulk-copy adapters.
 * RU: Допуск синхронных адаптеров FFT и DMA/копирования при запуске.
 */
#ifndef FLASHVM_COMPUTE_PROVIDER_H
#define FLASHVM_COMPUTE_PROVIDER_H
#include "acceleration.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_COMPUTE_HOST_FFT 1U /* Host FFT admitted / FFT хоста допущен. */
#define FVM_COMPUTE_HOST_DMA 2U /* Host DMA copy admitted / DMA хоста допущен. */
#define FVM_COMPUTE_OPENCL_FFT 4U /* OpenCL GPU/accelerator admitted / OpenCL FFT. */
#define FVM_COMPUTE_FFT_MAX 2048U /* Largest complex FFT / Макс. FFT. */
#define FVM_COMPUTE_DMA_MIN_BYTES 65536U /* Lower limit for offload / Мин. DMA. */
#define FVM_COMPUTE_DMA_MAX_PROBE_BYTES 1048576U /* Max startup test size / Макс. проверка. */

/* EN: Probe offered host bits at startup. No VM reentry; userdata borrowed.
 * Write supported subset on FVM_OK. Other statuses select fallback.
 * RU: Проверить предложенные биты при старте. Без входа в VM; userdata
 * заимствуется. При FVM_OK записать подмножество; иначе fallback. */
typedef FVM_Result (*FVM_ComputeProbeFn)(void *userdata, unsigned int *supported);

/* EN: Synchronous split complex FFT/IFFT, nonoverlapping input/output of
 * length doubles, power of two 2–2048; inverse normalized by length.
 * Inputs immutable; output may be partial on failure, never retain buffers.
 * Must support concurrent calls or refuse; no VM reentry.
 * RU: Синхронный комплексный FFT/IFFT, раздельные непересекающиеся входы/
 * выходы длины length (2–2048, степень двойки); IFFT нормирован на length.
 * Вход неизменен; выход при ошибке может быть частичным, буферы не сохранять.
 * Потокобезопасность либо отказ, без входа в VM. */
typedef FVM_Result (*FVM_ComputeFFTFn)(void *userdata, unsigned int length, int inverse,
    const double *real, const double *imag, double *out_real, double *out_imag);

/* EN: Synchronously copy disjoint accessible ranges, verifying device mappings
 * internally; finish all DMA/cache synchronization even on error. Source
 * immutable, destination may be partial on failure. No retained buffers.
 * Thread-safe or refuse; no VM reentry.
 * RU: Синхронно копировать непересекающиеся доступные диапазоны, проверять
 * отображения внутри адаптера; завершить DMA/cache sync даже при ошибке.
 * Вход неизменен, выход может быть частичным при ошибке. Не хранить буферы.
 * Потокобезопасность либо отказ; без входа в VM. */
typedef FVM_Result (*FVM_ComputeCopyFn)(void *userdata, void *destination,
    const void *source, size_t size);


/* EN: Versioned table copied at runtime creation; userdata remains host-owned.
 * RU: Версионированная таблица копируется при создании; userdata у хоста. */
typedef struct FVM_ComputeProvider
{
    unsigned long struct_size; /* sizeof(FVM_ComputeProvider) / Размер записи. */
    void *userdata; /* Host-owned state / Состояние хоста. */
    unsigned int offered; /* HOST_FFT/HOST_DMA mask / Предложенные биты. */
    size_t min_copy_bytes; /* Requested threshold (max probe bytes, zero default) / Порог. */
    FVM_ComputeProbeFn probe; /* Required startup probe / Проверка запуска. */
    FVM_ComputeFFTFn fft; /* Optional split-complex transform / FFT. */
    FVM_ComputeCopyFn copy; /* Optional DMA/copy operation / DMA. */
} FVM_ComputeProvider;


/* EN: Create as fvm_runtime_create, with an explicit optional trusted provider.
 * Invalid table rejects creation. A rejected/failed capability is not fatal:
 * automatic GPU (if available) and CPU/libc fallback remain. Table copied,
 * userdata must outlive runtime, callbacks must not reenter VM or throw.
 * RU: Создать среду с необязательным доверенным адаптером. Некорректная
 * таблица — ошибка создания. Отказ возможности не фатален: автоматический
 * GPU и CPU/libc резерв сохраняются. Таблица копируется, userdata живёт
 * до уничтожения; callbacks без входа в VM или исключений. */
FVM_API FVM_Result fvm_runtime_create_with_compute(const FVM_Config *config,
    const FVM_ComputeProvider *provider, FVM_Runtime **out_runtime);


/* EN: Read admitted accelerator bits and FFT length mask (bit log2(length)).
 * Both distinct outputs required; no mutation on error. Admission is not
 * a promise that every later operation uses the device; CPU fallback is normal.
 * RU: Прочитать допущенные биты и маску FFT (бит log2(length)).
 * Два разных выхода обязательны; при ошибке неизменны. Допуск не гарантирует
 * аппаратное выполнение всех операций; CPU fallback штатный. */
FVM_API FVM_Result fvm_runtime_compute_info(const FVM_Runtime *runtime,
    unsigned int *capabilities, unsigned int *fft_lengths);

#ifdef __cplusplus
}
#endif
#endif
