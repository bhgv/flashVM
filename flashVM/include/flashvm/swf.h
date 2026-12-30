/* FlashVM: Public embedding API declarations: swf.
 * File: include/flashvm/swf.h.
 */

#ifndef FLASHVM_SWF_H
/* Define FLASHVM SWF H constant or compilation switch. */
#define FLASHVM_SWF_H
#include "flashvm.h"
#ifdef __cplusplus
extern "C"
{
#endif
/* Maximum decoded size for inspection and contexts without a configured limit. */
/* Define FVM SWF DEFAULT LIMIT constant or compilation switch. */
#define FVM_SWF_DEFAULT_LIMIT (64UL * 1024UL * 1024UL)


/* Define FVM_SWFInfo struct and its representation. */
typedef struct FVM_SWFInfo
{
    unsigned long struct_size; /* Size of this structure for API compatibility checks. */
    unsigned int version /* SWF format version from the header. */,
        frame_count /* Number of frames declared by the SWF. */,
        frame_rate_fixed8; /* Frame rate stored in SWF fixed-point format. */
    unsigned long declared_length /* Uncompressed length declared by the SWF header. */,
        tag_count /* Number of parsed SWF tags. */,
        action_tag_count; /* Number of ActionScript action tags. */
} FVM_SWFInfo;

#define FVM_SWF_TWIPS_PER_PIXEL 20L /* SWF stage coordinates use twenty twips per logical pixel. */


/* Authored stage rectangle, independent of visible object bounds. */
typedef struct FVM_SWFStageBounds
{
    unsigned long struct_size; /* Required sizeof(FVM_SWFStageBounds). */
    long x_min;                /* Signed authored left edge in twips. */
    long x_max;                /* Signed authored right edge in twips. */
    long y_min;                /* Signed authored top edge in twips. */
    long y_max;                /* Signed authored bottom edge in twips. */
} FVM_SWFStageBounds;


/* Copy the loaded canonical RECT without allocation/script/GC; preserve output on failure. */
FVM_API FVM_Result fvm_swf_stage_bounds(FVM_Context *, FVM_SWFStageBounds *);


/* Implement swf inspect for this subsystem. */
FVM_API FVM_Result fvm_swf_inspect(const void *, size_t, FVM_SWFInfo *);


/* Implement swf info for this subsystem. */
FVM_API FVM_Result fvm_swf_info(FVM_Context *, FVM_SWFInfo *);


/* EN: Borrow one resolved library until release is called on the importing thread.
 * RU: Заимствовать разрешённую библиотеку до release в потоке импорта. */
typedef struct FVM_SWFLibrarySource
{
    const void *bytes;                   /* Exact FWS/CWS bytes, valid through release. */
    size_t size;                         /* Count of source bytes. */
    const char *location;                /* Canonical NUL-terminated origin for nested imports and cycle detection. */
    void (*release)(void *);             /* Optional cleanup for the returned source ownership. */
    void *release_userdata;              /* Passed once to release, including a failure with cleanup installed. */
} FVM_SWFLibrarySource;


/* EN: Resolve reference relative to base using the host policy. Fill the
 * zero-initialized out on success. Called synchronously on the VM owner.
 * RU: Разрешить reference относительно base по правилам хоста. При успехе
 * заполнить обнулённый out. Вызов синхронный в потоке владельца VM. */
typedef FVM_Result (*FVM_SWFLibraryReader)(const char *base, const char *reference, FVM_SWFLibrarySource *out,
    void *userdata);


/* EN: Set the context's reader and copy its default base location. Pass a null
 * reader to detach. Userdata is borrowed until replacement or context destruction.
 * RU: Установить источник библиотек и скопировать базовый путь. Нулевой reader
 * отключает чтение. userdata заимствуется до замены или уничтожения контекста. */
FVM_API FVM_Result fvm_swf_set_library_reader(FVM_Context *context, const char *base, FVM_SWFLibraryReader reader,
    void *userdata);


#define FVM_SWF_STREAM_PENDING ((FVM_Result)1) /* Poll again on a later tick for this asynchronous stream. */

/* EN: Read from offset into up to capacity remaining bytes. Apply any smaller
 * source limit and report the positive count in used. An asynchronous provider
 * may return FVM_SWF_STREAM_PENDING without keeping the borrowed bytes or used.
 * The owner will retry the same offset. Called on the VM owner.
 * RU: Прочитать с offset до capacity оставшихся байтов, учитывая предел источника.
 * При успехе записать в used положительное число. Асинхронный поставщик может
 * вернуть FVM_SWF_STREAM_PENDING без сохранения bytes и used. Владелец повторит
 * вызов с тем же offset. Вызов у владельца VM. */
typedef FVM_Result (*FVM_SWFLibraryReadChunk)(void *state, size_t offset, void *bytes, size_t capacity,
    size_t *used);


/* EN: Poll metadata for an asynchronous stream on the VM owner. Return OK
 * with the exact encoded size, PENDING while unresolved, or a terminal error.
 * A zero-length data source is valid; a SWF or image must be nonempty.
 * RU: Опросить метаданные асинхронного потока у владельца VM. Вернуть OK
 * с точной длиной файла, PENDING во время ожидания или ошибку.
 * Пустой источник данных допустим. SWF и изображение требуют байты. */
typedef FVM_Result (*FVM_SWFLibraryPollSize)(void *state, size_t *size);


/* EN: Transfer one Loader stream with a canonical source location.
 * RU: Передать поток Loader с каноническим путём источника. */
typedef struct FVM_SWFLibraryStream
{
    const char *location;              /* Canonical NUL-terminated location through release. */
    size_t size;                       /* Exact encoded length, or zero when poll_size will supply it. */
    FVM_SWFLibraryReadChunk read;       /* Fill the VM's caller-owned buffer. */
    void (*release)(void *);            /* Optional cleanup called once on the VM owner. */
    void *state;                       /* Opaque argument for read and release. */
    FVM_SWFLibraryPollSize poll_size;   /* Optional provider poll and opt-in to asynchronous reads. */
} FVM_SWFLibraryStream;


/* EN: Open reference relative to base into zeroed out. Return UNSUPPORTED to
 * delegate this request to the complete-buffer reader. The VM releases any
 * supplied lease even if opening fails. The arguments last through this call.
 * RU: Открыть reference относительно base в обнулённый out. Возврат UNSUPPORTED
 * передаёт запрос обработчику полного буфера. VM освобождает выданный ресурс
 * даже при ошибке открытия. Аргументы действуют до конца вызова. */
typedef FVM_Result (*FVM_SWFLibraryOpenStream)(const char *base, const char *reference,
    FVM_SWFLibraryStream *out, void *userdata);


/* EN: Install an optional stream opener for AVM2 Loader.load on context.
 * Borrow userdata for future opens. A null callback detaches the opener.
 * Opened leases keep their own callbacks and remain active on replacement.
 * RU: Установить необязательный обработчик потоков AVM2 Loader.load в context.
 * Заимствовать userdata для будущих открытий. Нулевой обработчик отключает
 * новые открытия. Открытые потоки сохраняют собственные обработчики. */
FVM_API FVM_Result fvm_swf_set_library_stream_reader(FVM_Context *context, FVM_SWFLibraryOpenStream reader,
    void *userdata);


/* [GC:] EN: Import and borrow the loaded SWF's root in out, owned by context.
 * Call between operations on the owner thread. Preserve identity until the next
 * successful load. Loading the root invokes no script and does not tick it.
 * RU: Импортировать корень загруженного SWF и выдать заимствованный out.
 * Вызывать у владельца. Корень живёт до новой успешной загрузки. Импорт
 * корня не запускает сценарии и не меняет положение на шкале. */
FVM_API FVM_Result fvm_swf_root(FVM_Context *context, FVM_Object **out);


/* [GC:] EN: Borrow the same root as fvm_swf_root, applying import flags only on
 * first construction. flags accepts zero, MUTE_ROOT_STREAMS or RETAIN_ROOT_STREAMS (exclusive).
 * RU: Заимствовать тот же корень, что fvm_swf_root, применив flags только при
 * первом создании. flags принимает ноль, MUTE_ROOT_STREAMS либо RETAIN_ROOT_STREAMS (раздельно). */
FVM_API FVM_Result fvm_swf_root_ex(FVM_Context *context, unsigned long flags, FVM_Object **out);
#ifdef __cplusplus
}
#endif
#endif
