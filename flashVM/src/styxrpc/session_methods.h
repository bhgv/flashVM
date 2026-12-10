/* Copyright (c) 2026 bhgv
 * EN: Internal native members on one hosted ActionScript session object.
 * RU: Внутренние нативные методы объекта хостовой сессии ActionScript.
 */
#ifndef FLASHVM_STYXRPC_SESSION_METHODS_H
#define FLASHVM_STYXRPC_SESSION_METHODS_H
#include "flashvm/styxrpc_session.h"
#include "flashvm/gc_roots.h"
#include "styxrpc/exchange.h"

#define FVM_SESSION_CALL_WAIT_MS 1000U /* Reply polling budget after submission. */
#define FVM_LIVE_MODULE_WAIT_MS 5000U /* Live reply budget, including typed channels and reverse callbacks. */


typedef enum FVM_StyxRpcPathResult
{
    FVM_STYXRPC_PATH_INVALID, /* Malformed AS argument or path limit exceeded. */
    FVM_STYXRPC_PATH_VISIBLE, /* Resolved canonical path is available for lookup. */
    FVM_STYXRPC_PATH_HIDDEN   /* Reserved service component hides the whole path. */
} FVM_StyxRpcPathResult;


/* EN: Install the local connection snapshot on the rooted session object.
 * RU: Зарегистрировать локальный снимок подключения на удерживаемом объекте. */
FVM_Result fvm_styxrpc_status_member(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* EN: Resolve one ordinary AS path relative to the binding's cwd.
 * RU: Разрешить обычный путь AS относительно cwd привязки. */
int fvm_styxrpc_resolve_path(const FVM_StyxRpcSession *binding, const FVM_Value *arg, char *absolute);


/* EN: Resolve into caller-owned absolute storage and distinguish a hidden path.
 * RU: Разрешить путь в буфер вызывающего и отдельно сообщить о скрытом имени. */
FVM_StyxRpcPathResult fvm_styxrpc_path_result(const FVM_StyxRpcSession *binding,
    const FVM_Value *arg, char *absolute);


/* EN: Install directory mutation and navigation methods on the rooted binding.
 * RU: Установить методы изменения каталогов и навигации на удержанной привязке. */
FVM_Result fvm_styxrpc_path_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* EN: Add file I/O methods to a rooted, unpublished object.
 * RU: Добавить методы файлов к удерживаемому неопубликованному объекту. */
FVM_Result fvm_styxrpc_vfs_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* [ASINC] [GC:] EN: Install readText on a rooted object with a borrowed session
 * binding that outlives the object's native methods. Return installation status.
 * RU: Установить readText на удержанный объект. Заимствованная сессия живёт
 * не меньше нативных методов. Вернуть статус установки. */
FVM_Result fvm_styxrpc_vfs_text_member(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* [ASINC] [GC:] EN: Define exec on the rooted session; borrow binding through teardown.
 * RU: Установить exec на удержанную сессию; binding живёт до закрытия контекста. */
FVM_Result fvm_styxrpc_exec_member(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* EN: Install checked named calls on an unpublished rooted session object.
 * RU: Добавить проверяемые именованные вызовы к удерживаемому объекту сессии. */
FVM_Result fvm_styxrpc_call_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* EN: Install checked imports and variable proxies on the rooted session object.
 * RU: Добавить проверяемый импорт и прокси переменных к удерживаемому объекту сессии. */
FVM_Result fvm_styxrpc_module_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* EN: Register the typed sparse tuple adapters on the rooted session object.
 * RU: Зарегистрировать адаптеры типизированного разреженного кортежа у сессии. */
#ifdef __cplusplus
extern "C"
#endif
FVM_Result fvm_styxrpc_sparse_members(FVM_Context *context, FVM_Object *object);


/* EN: Install the named UniBus client port constructor on the rooted session object.
 * RU: Добавить конструктор именованного клиентского порта UniBus к удерживаемому объекту. */
FVM_Result fvm_styxrpc_message_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* [GC:] EN: Install newchan for the rooted session object, borrowing binding.
 * RU: Установить newchan для удерживаемого объекта сессии, заимствуя binding. */
FVM_Result fvm_styxrpc_channel_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding);


/* [ASINC] [GC:] EN: Join or create a named rendezvous on binding.
 * RU: Присоединиться к именованному каналу или создать его в binding. */
FVM_Result fvm_styxrpc_open_named_channel(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);


/* EN: Use the private channel constructor while the context has a usable shared service.
 * RU: Использовать конструктор частных каналов при наличии общей службы. */
void fvm_styxrpc_private_channel_bind(FVM_Context *, int available);


/* [ASINC] [GC:] EN: Normalize using the movie's shared cwd and open on the pair's channel service.
 * RU: Нормализовать путь с общим cwd фильма и открыть в службе каналов пары. */
FVM_Result fvm_styxrpc_open_peer_channel(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);


struct FVM_StyxRpcMovies; /* Owning playback state borrowed by vfs methods. */


/* [GC:] EN: Install local Table construction and pure value frame adapters.
 * RU: Установить создание локальных Table и адаптеры кадров значений. */
#ifdef __cplusplus
extern "C"
#endif
FVM_Result fvm_styxrpc_val_members(FVM_Context *, FVM_Object *, struct FVM_StyxRpcMovies *);


/* [GC:] EN: Bind the player-owned mailbox to the default vfs object in the new movie context.
 * RU: Связать очередь плеера со штатным объектом vfs в контексте нового фильма. */
FVM_Result fvm_styxrpc_host_exchange(FVM_Context *context, StyxRpcExchange *exchange);

/* [GC:] EN: Encode or decode the default mailbox's copy-only S-record values.
 * RU: Кодировать и декодировать S-записи почтового ящика со значениями по копии. */
FVM_Result fvm_styxrpc_exchange_record_encode(FVM_Context *, const FVM_Value *, unsigned, unsigned char **, size_t *);
FVM_Result fvm_styxrpc_exchange_record_decode(FVM_Context *, const unsigned char *, size_t, unsigned, FVM_Value *);



/* EN: Copy exact own byte properties into bytes up to capacity. Set size on success.
 * RU: Скопировать точные собственные байты в bytes до capacity. При успехе задать size. */
FVM_Result fvm_styxrpc_bytes(FVM_Context *context, const FVM_Value *value, unsigned char *bytes,
    size_t capacity, size_t *size);


/* EN: Return an owned exact byte snapshot on success. Empty is NULL with size zero.
 * RU: При успехе выдать собственный точный снимок байтов. Для длины ноль возвращается NULL. */
FVM_Result fvm_styxrpc_alloc_bytes(FVM_Context *context, const FVM_Value *value, size_t limit,
    unsigned char **bytes, size_t *size);


/* EN: Read up to capacity own indexed fields into fields and pin them in roots until the caller finishes.
 * RU: Прочитать до capacity собственных полей в fields и удерживать их в roots до завершения вызывающего. */
FVM_Result fvm_styxrpc_fields(FVM_Context *context, FVM_GCRootScope *roots, const FVM_Value *descriptor,
    FVM_Value *fields, unsigned capacity, uint64_t *count);


/* EN: Copy a nonempty counted string to a NUL-terminated native name.
 * RU: Скопировать непустую строку с длиной в нуль-терминированное имя. */
/* [GC:] EN: Install the pure SRecord and SRecordData constructors on vfs.
 * RU: Установить чистые конструкторы SRecord и SRecordData на vfs. */
FVM_Result fvm_styxrpc_record_members(FVM_Context *context, FVM_Object *vfs);

int fvm_styxrpc_name(const FVM_Value *value, char *name, size_t capacity);


/* EN: Admit an exact nonnegative AS integer within the supplied range.
 * RU: Принять точное неотрицательное целое AS в заданном диапазоне. */
#ifdef __cplusplus
extern "C"
#endif
int fvm_styxrpc_number(const FVM_Value *value, uint64_t limit, uint64_t *result);
#endif
