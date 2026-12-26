/* Copyright (c) 2026 bhgv
 * EN: Owner-thread FileReference chooser and transfer contracts.
 * RU: Контракты выбора и передачи файлов FileReference в потоке-владельце.
 */
#ifndef FLASHVM_AVM1_FILE_REFERENCE_H
#define FLASHVM_AVM1_FILE_REFERENCE_H /* C89 file chooser and transfer API. */
#include "value.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_FILE_BROWSE 1U   /* Open a single-file chooser. */
#define FVM_AVM1_FILE_UPLOAD 2U   /* Upload the selected host-issued file. */
#define FVM_AVM1_FILE_DOWNLOAD 3U /* Ask the user for a destination and download. */
#define FVM_AVM1_FILE_CANCEL 4U   /* Cancel an outstanding serial. */
#define FVM_AVM1_FILE_BROWSE_LIST 5U /* Open a chooser for one or more files. */
#define FVM_AVM1_FILE_LOAD 6U /* Read approved selection into AVM2. / Чтение выбранного файла в AVM2. */

#define FVM_AVM1_FILE_SAVE 7U /* Save AS3 data to an approved destination. / Запись AS3 в разрешённое назначение. */

#define FVM_AVM1_FILE_CAP_SAVE 2U /* Opt-in local save. / Явное включение локальной записи. */
#define FVM_AVM1_FILE_CAP_LOAD 1U /* Opt-in local load support. / Явное включение локальной загрузки. */

#define FVM_AVM1_FILE_SELECTED 1U   /* The user authorized a file or destination. */
#define FVM_AVM1_FILE_OPENED 2U     /* A transfer opened. */
#define FVM_AVM1_FILE_PROGRESS 3U   /* A transfer advanced. */
#define FVM_AVM1_FILE_COMPLETED 4U  /* A transfer completed successfully. */
#define FVM_AVM1_FILE_CANCELLED 5U  /* The chooser or transfer was cancelled. */
#define FVM_AVM1_FILE_IO_ERROR 6U   /* Local or transport I/O failed. */
#define FVM_AVM1_FILE_HTTP_ERROR 7U /* The server returned an HTTP error. */
#define FVM_AVM1_FILE_DENIED 8U     /* The host denied the operation. */

#define FVM_AVM1_FILE_HAS_CREATION_DATE 1U     /* creation_ms is available. */
#define FVM_AVM1_FILE_HAS_MODIFICATION_DATE 2U /* modification_ms is available. */


/* EN: Borrowed chooser and transfer parameters.
 * RU: Заимствованные параметры выбора и передачи файла. */
typedef struct FVM_AVM1FileRequest
{
    unsigned int operation;  /* One FVM_AVM1_FILE request operation. */
    unsigned long serial;    /* Nonzero request identity, including cancellation. */
    unsigned long selection; /* Opaque host selection for upload or load, otherwise zero. */
    const char *source;      /* Source SWF URL, empty if unknown. */
    const char *url;         /* Raw script URL for transfer, resolved by the host. */
    const char *name;        /* Optional download/save basename or multipart upload field. */
    const FVM_Value *filters; /* Borrowed browse filter list, or null. */
} FVM_AVM1FileRequest;


/* EN: Borrowed update. SELECTED supplies an opaque nonzero token and basename.
 * PROGRESS supplies received and total. HTTP_ERROR supplies the response status.
 * RU: Заимствованное обновление. SELECTED содержит ненулевую метку и имя файла.
 * PROGRESS содержит переданные байты и общий размер. HTTP_ERROR содержит статус. */
typedef struct FVM_AVM1FileUpdate
{
    unsigned int event;     /* One FVM_AVM1_FILE update event. */
    unsigned long selection; /* Host token, never supplied by ActionScript. */
    const char *name;        /* Selected filename without directory components. */
    const char *type;        /* Optional filename extension with a leading dot. */
    size_t received;        /* Bytes transferred so far. */
    size_t total;           /* Transfer or selected file size. */
    unsigned int http_status; /* HTTP status for HTTP_ERROR. */
} FVM_AVM1FileUpdate;


/* EN: Borrow one user-approved file and its optional metadata.
 * RU: Заимствовать выбранный пользователем файл и необязательные метаданные. */
typedef struct FVM_AVM1FileSelection
{
    unsigned long selection; /* Nonzero token for upload/load. / Метка для upload/load. */
    const char *name;         /* Display basename, with no path components. */
    const char *type;         /* Optional extension or native file type. */
    const char *creator;      /* Optional native creator code. */
    size_t size;              /* Exact file size in bytes. */
    unsigned int flags;       /* Combination of the two FILE_HAS date flags. */
    double creation_ms;       /* UTC milliseconds since 1970 if available. */
    double modification_ms;   /* UTC milliseconds since 1970 if available. */
} FVM_AVM1FileSelection;


/* [GC:] EN: Accept a request on the owner thread. Copy retained request data,
 * authorize the source and user interaction, and pin the destination until
 * completion or cancellation. Deliver updates after this callback returns.
 * RU: Принять запрос из потока-владельца, скопировать нужные данные, проверить
 * источник и согласие пользователя, закрепить получателя до окончания или
 * отмены. Доставлять обновления после выхода из callback. */
typedef FVM_Result (*FVM_AVM1FileHost)(FVM_Context *, FVM_Object *, const FVM_AVM1FileRequest *, void *);


/* EN: Replace the borrowed host binding on the owner thread. Pending requests
 * and selections from the old binding become stale.
 * RU: Заменить обработчик и заимствованные данные в потоке-владельце. Запросы
 * и выбранные файлы прежнего обработчика теряют силу. */
FVM_API FVM_Result fvm_avm1_set_file_host(FVM_Context *, FVM_AVM1FileHost, void *);


/* EN: Install the same borrowed handler with explicit FILE_CAP_* flags. The old
 * setter installs zero capabilities. A LOAD request has an opaque selection
 * and source, not a path; authorize it using the same selection grant. A SAVE request supplies a suggested basename
 * and allows snapshot borrowing during the callback through file_save_view.
 * RU: Установить тот же заимствованный обработчик с явными флагами FILE_CAP_*.
 * Прежний setter устанавливает нулевые возможности. Запрос LOAD содержит
 * непрозрачный выбор и источник, а не путь; проверить то же разрешение выбора.
 * SAVE передаёт предлагаемое имя и допускает заимствование снимка через file_save_view. */
FVM_API FVM_Result fvm_avm1_set_file_host_ex(FVM_Context *, FVM_AVM1FileHost, void *, unsigned int);


/* EN: Borrow the immutable SAVE snapshot during the synchronous host request
 * for receiver and serial. On success, *data and *count describe the exact
 * bytes (null for empty). Copy them before returning from the callback.
 * Outside that callback, or for another receiver/serial, returns NOT_FOUND;
 * invalid pointers return INVALID_ARGUMENT. Outputs clear on failure.
 * No filesystem operation, ownership transfer, or script callback.
 * RU: Заимствовать неизменяемый снимок SAVE внутри синхронного запроса хосту
 * для receiver и serial. При успехе *data и *count описывают точные байты
 * (null при нуле). Скопировать их до возврата из callback. Вне этого запроса
 * или при другом receiver/serial возвращает NOT_FOUND; неверные указатели —
 * INVALID_ARGUMENT. При ошибке выходы очищаются. Не обращается к файловой
 * системе, не передаёт владение и не вызывает скрипт. */
FVM_API FVM_Result fvm_avm2_file_save_view(FVM_Context *, FVM_Object *, unsigned long,
    const unsigned char **, size_t *);


/* [GC:] EN: Complete a pending AS3 LOAD on the owner thread, after the host
 * callback returns. Copy count bytes (null is valid only for zero bytes)
 * into a managed ByteArray, publish it before complete, and fence the serial.
 * Stale ids return NOT_FOUND; invalid sizes/arguments do not publish data.
 * Use ordinary IO_ERROR or DENIED updates for failures. The host pins receiver.
 * RU: Завершить AS3 LOAD в потоке-владельце после выхода из callback.
 * Скопировать count байтов (null только при нуле) в управляемый ByteArray,
 * опубликовать его до complete и закрыть serial. Старые номера дают NOT_FOUND,
 * неверные размеры/аргументы не публикуют данные. Для ошибок применять обычные
 * IO_ERROR или DENIED. Хост закрепляет получателя. */
FVM_API FVM_Result fvm_avm2_file_load_complete(FVM_Context *, FVM_Object *, unsigned long,
    const unsigned char *, size_t);


/* [GC:] EN: Deliver an update to a pinned object on its owner thread. The view
 * is borrowed. Stale serials return FVM_NOT_FOUND without calling listeners.
 * RU: Доставить заимствованное обновление закреплённому объекту в его потоке.
 * Устаревший serial возвращает FVM_NOT_FOUND без вызова слушателей. */
FVM_API FVM_Result fvm_avm1_file_update(FVM_Context *, FVM_Object *, unsigned long, const FVM_AVM1FileUpdate *);


/* [GC:] EN: Deliver a SELECTED result with optional dates and creator code to
 * a pinned FileReference. Arguments and errors follow fvm_avm1_file_update.
 * RU: Передать SELECTED с необязательными датами и creator закреплённому
 * FileReference. Аргументы и ошибки как у fvm_avm1_file_update. */
FVM_API FVM_Result fvm_avm1_file_select(FVM_Context *, FVM_Object *, unsigned long, const FVM_AVM1FileSelection *);


/* [GC:] EN: Deliver one chooser result to a pinned FileReferenceList on its
 * owner thread after the request returns. A null array and zero count deliver
 * onCancel. Otherwise copy every entry before publishing fileList and onSelect.
 * RU: Передать результат выбора закреплённому FileReferenceList в его потоке
 * после возврата из запроса. Null и нулевое число доставляют onCancel.
 * Иначе скопировать все элементы до публикации fileList и onSelect. */
FVM_API FVM_Result fvm_avm1_file_list_select(FVM_Context *, FVM_Object *, unsigned long,
    const FVM_AVM1FileSelection *, unsigned int);


/* [GC:] EN: Mark tokens still held by FileReference instances of the current host binding.
 * Call from an owner safe point after collection. Inputs and flags each contain count entries.
 * RU: Отметить метки, удерживаемые экземплярами FileReference текущей привязки хоста.
 * Вызывать из безопасной точки владельца после GC. Во входе и флагах по count элементов. */
FVM_API FVM_Result fvm_avm1_file_live_selections(FVM_Context *, const unsigned long *, unsigned char *, size_t);

#ifdef __cplusplus
}
#endif
#endif
