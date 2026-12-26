/* Copyright (c) 2026 bhgv
 * EN: Native file capabilities and bounded worker transfers for the Linux chooser.
 * RU: Нативные разрешения на файлы и ограниченные фоновые передачи диалога Linux.
 */
#ifndef FVM_LINUX_FILE_TRANSFER_H
#define FVM_LINUX_FILE_TRANSFER_H /* Private Linux file transfer contract. */
#include "../common/http_data.h"
#include <sys/stat.h>

#define FVM_FILE_NAME_BYTES 255U       /* Maximum file basename carried for a transfer. */
#define FVM_FILE_TRANSFER_LIMIT 16777216UL /* Maximum file bytes per transfer, 16 MiB. */
#define FVM_FILE_RANDOM_BYTES 16U      /* Native nonce bytes for a MIME boundary. */
#define FVM_FILE_NONCE_BYTES (2U * FVM_FILE_RANDOM_BYTES + 1U) /* Lowercase hexadecimal nonce and terminator. */


/* EN: Own a user-selected regular file and its identity at the time of approval.
 * RU: Владеть выбранным пользователем обычным файлом и его идентификаторами на момент согласия. */
typedef struct FVM_FileGrant
{
    int fd;                              /* Owned descriptor, initialized to -1 until captured. */
    struct stat identity;                 /* Device, inode, length and timestamps at selection. */
    unsigned long token;                  /* Opaque VM selection ordinal, zero for an unused slot. */
    int prompted;                         /* A repeated request must begin in a fresh input gesture. */
    char name[FVM_FILE_NAME_BYTES + 1U];  /* Display basename only, never the source path. */
    char origin[FVM_DESKTOP_MAX_LOCATION + 1U]; /* Canonical source URI for same-origin checks. */
} FVM_FileGrant;


/* EN: Own all native inputs/outputs through a transfer job and its owner-thread completion.
 * RU: Владеть нативными данными передачи до завершения рабочего потока и обработки владельцем. */
typedef struct FVM_FileTransfer
{
    FVM_DesktopHTTPData http;             /* Borrowed by the selected worker fetch only. */
    FVM_DesktopTransferFetch fetch;       /* Preserves the configured native provider's validation. */
    FVM_DesktopTransfer *worker;          /* Owned native-byte job, joined by its context owner. */
    unsigned int operation;              /* Upload, download, local load/save. / Вид передачи. */
    unsigned char *save_bytes;           /* Owned SAVE snapshot. / Владеющий снимок SAVE. */
    size_t save_size;                    /* Exact SAVE length. / Точная длина SAVE. */
    int fd;                               /* Owned approved input or unnamed download output descriptor. */
    int directory;                        /* Open destination directory for a download. */
    struct stat identity;                 /* Snapshot identity of the selected input. */
    char source[FVM_DESKTOP_MAX_LOCATION + 1U]; /* Copied authenticated movie URL. */
    char target[FVM_DESKTOP_MAX_LOCATION + 1U]; /* Canonical HTTP URL or opaque local read marker. */
    char authority[FVM_DESKTOP_MAX_LOCATION + 1U]; /* Host shown in the confirmation. */
    char field[FVM_FILE_NAME_BYTES + 1U]; /* Optional multipart upload field. */
    char name[FVM_FILE_NAME_BYTES + 1U];  /* Uploaded display name or selected destination basename. */
} FVM_FileTransfer;


/* EN: Resolve an exact same HTTP(S) origin. Optional lease origin must match as well.
 * RU: Проверить точное совпадение источника HTTP(S) с целью и выданным разрешением. */
int fvm_file_transfer_route(FVM_FileTransfer *, const char *, const char *, const char *);


/* EN: Capture a bounded regular file descriptor; allocate no path storage and read no bytes.
 * RU: Сохранить дескриптор обычного файла заданного размера без хранения пути и чтения байтов. */
int fvm_file_grant_open(FVM_FileGrant *, const struct stat *, const char *, const char *, const char *, unsigned long);


/* EN: Release one opaque file capability. RU: Освободить непрозрачное разрешение на файл. */
void fvm_file_grant_close(FVM_FileGrant *);


/* EN: Duplicate a granted descriptor for the accepted upload. RU: Продублировать дескриптор для отправки. */
int fvm_file_transfer_upload(FVM_FileTransfer *, const FVM_FileGrant *);


/* EN: Bind job to the live grant for the exact nonempty source. Duplicate its
 * descriptor, snapshot and basename; no path or network provider is required.
 * job owns the descriptor on success (1); 0 leaves it unbound.
 * RU: Связать job с разрешением grant для того же непустого source.
 * Продублировать дескриптор, снимок и имя; путь и сеть не нужны.
 * При успехе (1) job владеет дескриптором; при отказе (0) не связан. */
int fvm_file_transfer_local(FVM_FileTransfer *job, const FVM_FileGrant *grant, const char *source);


/* EN: Copy counted SAVE bytes and bounded source into an unbound local job.
 * No chooser or disk call; success transfers ownership of the copy to job.
 * RU: Скопировать байты SAVE и ограниченный источник в несвязанный job.
 * Без диалога и дискового вызова; при успехе job владеет копией. */
FVM_Result fvm_file_transfer_save(FVM_FileTransfer *job, const char *source,
    const unsigned char *data, size_t count);


/* EN: Write the approved SAVE snapshot to an unnamed private file; meter
 * reports bytes written and copies them for the bounded worker. No publication.
 * RU: Записать разрешённый снимок SAVE во временный файл без имени; meter
 * сообщает записанные байты. Не публикует назначение. */
FVM_Result fvm_file_transfer_save_worker(FVM_FileTransfer *job, FVM_DesktopWrite meter,
    void *userdata, char *location, size_t capacity, const FVM_NetControl *control);


/* EN: Pin the approved destination directory and basename, rejecting an existing destination.
 * RU: Закрепить каталог и имя назначения, отказав при наличии файла. */
int fvm_file_transfer_download(FVM_FileTransfer *, const char *);


/* EN: Start a bounded native worker after approval. No VM objects cross the worker boundary.
 * RU: Запустить ограниченный рабочий поток после согласия, без передачи объектов VM. */
FVM_Result fvm_file_transfer_start(FVM_FileTransfer *);


/* EN: Atomically publish one completed download without replacing an existing entry.
 * RU: Атомарно опубликовать скачанный файл без замены существующей записи. */
int fvm_file_transfer_publish(FVM_FileTransfer *);


/* EN: Cancel, join and clean up retained descriptors and unpublished files on the owner.
 * RU: Отменить, присоединить поток и освободить дескрипторы и временный файл у владельца. */
void fvm_file_transfer_close(FVM_FileTransfer *);
#endif
