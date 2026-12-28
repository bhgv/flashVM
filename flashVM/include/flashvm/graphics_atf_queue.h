/* Copyright (c) 2026 bhgv
 * EN: Bounded asynchronous CPU ATF decoding, separate from VM and device.
 * RU: Ограниченное асинхронное CPU-декодирование ATF отдельно от VM/устройства.
 */
#ifndef FLASHVM_GRAPHICS_ATF_QUEUE_H
#define FLASHVM_GRAPHICS_ATF_QUEUE_H
#include "graphics_atf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_GRAPHICS_ATF_QUEUE_MAX_JOBS 1024U /* Descriptor/traversal bound / Предел записей и обхода. */

typedef struct FVM_GraphicsAtfQueue FVM_GraphicsAtfQueue; /* Owned worker queue / Собственная очередь. */


/* EN: One completion; on decode success image transfers to caller.
 * RU: Один результат; при успехе image передаётся вызывающему. */
typedef struct FVM_GraphicsAtfCompletion
{
    size_t struct_size; /* Exact sizeof / Точный размер. */
    unsigned long ticket; /* Nonzero queue-local ID / Ненулевой ID очереди. */
    FVM_Result result; /* Decoder status / Статус декодера. */
    FVM_GraphicsAtfImage *image; /* Owned on success, NULL otherwise / Владение при успехе. */
} FVM_GraphicsAtfCompletion;


/* EN: Create one persistent native worker. max_jobs: 1..MAX_JOBS, includes
 * pending, running and undrained completions. max_payload_bytes: positive,
 * sum of each admitted exact encoded prefix plus its decoded RGBA prefix,
 * reserved until cancel cleanup or transfer. Fixed descriptors, stack and
 * allocator overhead excluded. All queue API calls must be serialized by
 * one owner (no worker callbacks); no device or VM required. *out unchanged
 * on failure. INVALID_ARGUMENT for bad limits, OUT_OF_MEMORY for allocation,
 * ERROR if synchronization/worker startup fails.
 * RU: Создать один постоянный нативный поток. max_jobs: 1..MAX_JOBS, включая
 * ожидающие, исполняемые и непрочитанные результаты. max_payload_bytes:
 * положительная сумма точных размеров ATF и RGBA каждого запроса, резерв
 * сохраняется до очистки отмены либо передачи. Без дескрипторов, стека и
 * аллокатора. Все вызовы очереди последовательно выполняет один владелец
 * (callback потока нет); VM и устройство не нужны. При отказе *out неизменен.
 * INVALID_ARGUMENT для неверных лимитов, OUT_OF_MEMORY при выделении,
 * ERROR при отказе запуска потока/синхронизации. */
FVM_API FVM_Result fvm_graphics_atf_queue_create(unsigned int max_jobs,
    size_t max_payload_bytes, FVM_GraphicsAtfQueue **out);


/* EN: Probe and copy only the admitted prefix from stable data, then enqueue
 * decoding. available_bytes includes any trailing bytes (not copied).
 * On success ticket receives a unique nonzero unsigned long for this queue;
 * IDs never wrap. INVALID_ARGUMENT/UNSUPPORTED from probe; OUT_OF_MEMORY
 * for exhausted jobs, bytes or allocation, ERROR for ticket exhaustion.
 * On failure no job and *ticket unchanged. Does not wait for decoding.
 * RU: Проверить и скопировать только допустимый префикс стабильного data,
 * затем поставить decode в очередь. available_bytes включает возможный
 * хвост (не копируется). При успехе ticket — уникальный ненулевой unsigned
 * long очереди; повторного использования нет. INVALID_ARGUMENT/UNSUPPORTED
 * от probe; OUT_OF_MEMORY при исчерпании записей, байтов или выделения,
 * ERROR при исчерпании ID. При отказе нет запроса, *ticket неизменен.
 * Не ждёт декодирования. */
FVM_API FVM_Result fvm_graphics_atf_queue_submit(FVM_GraphicsAtfQueue *queue,
    const void *data, size_t available_bytes, unsigned long *ticket);


/* EN: Take the oldest non-cancelled completion without waiting for decoding.
 * out must have exact struct_size. OK means one result transferred: inspect
 * out->result, release nonnull image with image_destroy. NOT_FOUND means no
 * completion now (including cancelled jobs); INVALID_ARGUMENT for bad args.
 * On non-OK out unchanged. Caller owns any transferred image independently.
 * RU: Забрать старейший неотменённый результат без ожидания decode.
 * У out точный struct_size. OK — передан результат: проверить out->result,
 * освободить ненулевой image через image_destroy. NOT_FOUND — результата
 * сейчас нет (включая отменённые); INVALID_ARGUMENT для неверных аргументов.
 * При не-OK out неизменен. Переданное изображение независимо от очереди. */
FVM_API FVM_Result fvm_graphics_atf_queue_poll(FVM_GraphicsAtfQueue *queue,
    FVM_GraphicsAtfCompletion *out);


/* EN: Suppress completion for an outstanding ticket. Pending/completed jobs
 * release storage immediately; a running job finishes privately and frees
 * its reservation afterwards. Does not interrupt the codec or wait for it.
 * NOT_FOUND for absent, already cancelled or transferred ID; INVALID_ARGUMENT
 * for null queue/zero ID. No callbacks.
 * RU: Подавить результат ожидающего ID. Ожидающий/готовый запрос освобождает
 * память сразу; выполняемый завершится приватно и затем снимет резерв.
 * Не прерывает кодек и не ждёт его. NOT_FOUND для отсутствующего, уже
 * отменённого или переданного ID; INVALID_ARGUMENT для null/нулевого ID.
 * Без callback. */
FVM_API FVM_Result fvm_graphics_atf_queue_cancel(FVM_GraphicsAtfQueue *queue,
    unsigned long ticket);


/* EN: Stop admission/worker, discard pending/completed work and join the
 * running codec before releasing the queue. NULL is harmless. May block
 * for one active decode; no other API call during/after destroy. Transferred
 * images are unaffected; no VM or graphics callbacks.
 * RU: Остановить очередь, отбросить ожидающие/готовые работы и дождаться
 * активного decode перед освобождением. NULL безопасен. Может ждать один
 * decode; других вызовов во время/после destroy нет. Переданные изображения
 * остаются живы; без callback VM/графики. */
FVM_API void fvm_graphics_atf_queue_destroy(FVM_GraphicsAtfQueue *queue);

#ifdef __cplusplus
}
#endif
#endif
