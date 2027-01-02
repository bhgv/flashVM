/* Copyright (c) 2026 bhgv
 * EN: Owner callbacks exposed as counted upload and text state files.
 * RU: Колбэки владельца в файлах загрузки с длиной и текстового состояния.
 */
#ifndef STYXRPC_CONTROL_H
#define STYXRPC_CONTROL_H
#include "styxrpc/serve.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_UPLOAD_PREFIX 4U /* Unsigned big-endian payload length in the write stream. */
#define STYXRPC_CONTROL_MOVIE_SNAPSHOT 1 /* SDK provides the optional .debug-movie callback. */
#define STYXRPC_STATE_LIMIT 4096U /* Maximum bytes in an immutable per-fid status snapshot. */

typedef enum StyxRpcControlCommand
{
    STYXRPC_CONTROL_START,   /* Start or resume the current image. */
    STYXRPC_CONTROL_PAUSE,   /* Pause execution at the owner boundary. */
    STYXRPC_CONTROL_RESTART, /* Replace current state with a fresh execution of the same image. */
    STYXRPC_CONTROL_DEBUG    /* Enter the owner's debug mode. */
} StyxRpcControlCommand;

typedef struct StyxRpcControlSpec
{
    void *context;             /* Owner state borrowed until every server is retired. */
    uint32_t upload_limit;     /* Maximum byte length of one payload. */
    int (*upload)(void *, const void *, size_t);                  /* Borrow complete payload and return 1 on commit. */
    int (*command)(void *, StyxRpcControlCommand);                /* Apply one exact recognized word. */
    int (*status)(void *, char *, size_t, size_t *);              /* Copy a text snapshot, returning 1 on success. */
} StyxRpcControlSpec;

typedef struct StyxRpcControl StyxRpcControl; /* Owns descriptor and serializes a single staged upload. */


/* EN: Copy the callbacks into an owner-local control tree, preserving out on failure.
 * RU: Скопировать колбэки в дерево владельца, сохраняя out при ошибке. */
StyxRpcStatus styxrpc_control_create(const StyxRpcControlSpec *spec, StyxRpcControl **out);


/* EN: Destroy only after all using servers have closed their fids. NULL is accepted.
 * RU: Освободить после закрытия fid во всех зависимых серверах. Допускается NULL. */
void styxrpc_control_destroy(StyxRpcControl *control);

/* EN: Handle an additional counted .state command after the four standard words.
 * Set on the server owner. The callback borrows the original spec context and
 * the bytes until it returns. Return 1 to accept, otherwise reject. NULL clears.
 * RU: Обработать дополнительную команду .state после четырёх стандартных слов.
 * Установить в потоке владельца. Колбэк заимствует context и байты до возврата.
 * Возвратить 1 при принятии команды. NULL отключает обработчик. */
void styxrpc_control_set_extension(StyxRpcControl *control, int (*command)(void *, const char *, size_t));

/* EN: Publish optional .debug-sources before the server starts. The owner
 * transfers a malloc-owned snapshot to a read fid on the first read.
 * RU: Опубликовать необязательный .debug-sources до запуска сервера. При
 * первом чтении владелец передаёт fid снимок, выделенный через malloc. */
void styxrpc_control_set_sources(StyxRpcControl *control, int (*snapshot)(void *, unsigned char **, size_t *));


/* EN: Publish optional .debug-movie for snapshots and exact owner-side view commands.
 * RU: Опубликовать необязательный .debug-movie для снимков и команд вида владельца. */
void styxrpc_control_set_movie(StyxRpcControl *control, int (*snapshot)(void *, unsigned char **, size_t *),
    int (*command)(void *, const char *, size_t));


/* EN: Enable .debug-events before serving the control tree, retaining the
 * supplied server's native wake. Return 1 on success. Publish from workers
 * only after enable and join them before destroying control.
 * RU: Включить .debug-events перед обслуживанием, удерживая сигнал server.
 * Вернуть 1 при успехе. Публиковать из потоков после включения, выполнить
 * join перед уничтожением control. */
int styxrpc_control_enable_events(StyxRpcControl *control, StyxRpcServer *server);


/* EN: Publish a coalesced change and wake the server without guest access.
 * RU: Опубликовать объединяемое изменение и разбудить сервер без доступа к гостю. */
void styxrpc_control_notice(StyxRpcControl *control);


/* EN: Publish a scene-only change on the playback owner. No regular debugger
 * cursor is advanced; without preview subscribers no wake is sent.
 * RU: Опубликовать изменение вида у владельца плеера. Обычный курсор отладки
 * не меняется; без подписчиков просмотра сигнал не посылается. */
void styxrpc_control_movie_notice(StyxRpcControl *control);


/* EN: Report whether any open preview event fid requests live publications.
 * RU: Проверить наличие открытых fid событий просмотра для живых публикаций. */
int styxrpc_control_movie_watched(const StyxRpcControl *control);


/* EN: Wait for one owner server cycle with only debugger control and source reads enabled.
 * Use between ordinary steps on a control or module-slot tree. Return 0 on
 * disconnect, error or recursive use of the same server. Fid cleanup still runs.
 * RU: Дождаться цикла владельца с файловым вводом-выводом только для команд и чтения исходников отладчика.
 * Вызов между обычными шагами дерева управления или модуля. При обрыве,
 * ошибке или рекурсии вернуть 0. Очистка fid по-прежнему выполняется. */
int styxrpc_server_step_control(StyxRpcServer *server);

extern const StyxRpcTree styxrpc_control_tree; /* Publish .upload and .state directly at the root. */

#ifdef __cplusplus
}
#endif
#endif
