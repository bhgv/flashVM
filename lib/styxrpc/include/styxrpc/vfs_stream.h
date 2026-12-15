/* Copyright (c) 2026 bhgv
 * EN: Pollable read streams over one ordinary mounted Styx file.
 * RU: Потоки чтения с опросом по одному обычному файлу Styx.
 */
#ifndef STYXRPC_VFS_STREAM_H
#define STYXRPC_VFS_STREAM_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

struct StyxClient; /* Caller-pinned mounted session during admission. */
typedef struct StyxRpcVfsStream StyxRpcVfsStream; /* Owned native reader, accessed by one polling caller. */

typedef enum StyxRpcStreamResult
{
    STYXRPC_STREAM_OK,          /* Admitted open or confirmed output. */
    STYXRPC_STREAM_PENDING,     /* Native work pending; output untouched. */
    STYXRPC_STREAM_UNSUPPORTED, /* Legacy transport has no multiplexed cancellation. */
    STYXRPC_STREAM_NOT_FOUND,   /* Path admission or remote open failed. */
    STYXRPC_STREAM_INVALID,     /* Invalid arguments or announced file extent. */
    STYXRPC_STREAM_NO_MEMORY,   /* Buffer or worker admission resources unavailable. */
    STYXRPC_STREAM_ERROR        /* Metadata/read failure, early EOF or excess data. */
} StyxRpcStreamResult;


/* EN: Copy relative and admit an asynchronous open on the retained session.
 * The file must have a positive extent within limit bytes. Publish an owned
 * stream only on OK. Queueing never waits for protocol I/O or a vacant worker.
 * RU: Скопировать relative и запустить асинхронное открытие в удержанной сессии.
 * Размер файла должен быть положительным и не больше limit байтов. Выдать
 * собственный поток только при OK. Постановка не ждёт обмена или работника. */
StyxRpcStreamResult styxrpc_vfs_stream_open(struct StyxClient *session, const char *relative,
    size_t limit, StyxRpcVfsStream **out);


/* EN: Copy the announced extent in bytes into size once open completes.
 * Return PENDING until confirmation or a terminal failure. Do no network I/O.
 * RU: Записать объявленный размер в байтах в size после открытия. До
 * подтверждения вернуть PENDING либо ошибку. Не обращаться к сети. */
StyxRpcStreamResult styxrpc_vfs_stream_poll_size(StyxRpcVfsStream *stream, size_t *size);


/* EN: Queue or collect one read at the confirmed prefix offset. Supply capacity
 * writable bytes on each poll. Only on OK copy bytes and report the count in
 * used. Zero means verified EOF. The worker borrows no caller buffer. Do no
 * network I/O; collect a pending reply with capacity at least its count.
 * RU: Запустить или получить одно чтение со смещения подтверждённого префикса.
 * На каждом опросе предоставить capacity байтов записи. Только при OK
 * скопировать байты и записать их число в used. Ноль означает проверенный EOF.
 * Работник не удерживает буфер. Обмен не производится; при получении ответа
 * capacity должна вмещать подтверждённое число байтов. */
StyxRpcStreamResult styxrpc_vfs_stream_read(StyxRpcVfsStream *stream, size_t offset,
    void *bytes, size_t capacity, size_t *used);


/* EN: Consume the caller handle, request cancellation and schedule fid cleanup.
 * NULL is harmless. Never wait for the worker or a network acknowledgement.
 * RU: Поглотить поток, запросить отмену и передать освобождение fid работнику.
 * NULL допустим. Не ждать завершения работника либо ответа протокола. */
void styxrpc_vfs_stream_close(StyxRpcVfsStream *stream);

#ifdef __cplusplus
}
#endif
#endif
