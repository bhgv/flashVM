/* Copyright (c) 2026 bhgv
 * EN: Versioned Dis continuation carried in a delegated, in-memory Styx upload.
 * RU: Версионированное продолжение Dis в выданной загрузке Styx, хранимой в памяти.
 */
#ifndef DVM_MIGRATION_STATE_H
#define DVM_MIGRATION_STATE_H
#include <stddef.h>
#include <stdint.h>

struct DebugTarget;
struct Module;
struct Type;
struct DVM_LaunchHandoff;
struct DVM_Provider;
struct DVM_Namespace;
struct DVM_LaunchCompletion;
struct MigrationRestore;

#define DVM_MIGRATION_MAGIC "DVMCONT1" /* Original single-instance format. */
#define DVM_MIGRATION_GRAPH "DVMCONT2" /* Shared graph and original code for all module instances. */
#define DVM_MIGRATION_ORDERED "DVMCONT3" /* Shared graph with the order of pending local queue registrations. */
#define DVM_MIGRATION_PAIRED "DVMCONT4" /* Ordered graph with a scoped native presentation lease. */
#define DVM_MIGRATION_IDENTITIES "DVMCONT5" /* Guest PIDs and optional per-resident descriptor views. */
#define DVM_MIGRATION_FRAMES 128
#define DVM_MIGRATION_PREPARE "disvm-transfer-prepare" /* Standalone snapshot controller. */
#define DVM_MIGRATION_SOURCE "disvm-transfer-source" /* Mounted source publishes its own process grant. */
#define DVM_MIGRATION_COMMIT "disvm-transfer-commit" /* Original manual controller, replies after completion. */
#define DVM_MIGRATION_START "disvm-transfer-start" /* Mounted controller, replies after activation. */
#define DVM_MIGRATION_WAIT "disvm-transfer-wait" /* Exact admitted group's completion. */
#define DVM_CONT_PAIRED 1U /* Graph has an attached presentation descriptor. */
#define DVM_CONT_SCRIPT_SCOPE 2U /* The job root owns an inherited diagnostic scope. */
#define DVM_CONT_FILE_TABLES 4U /* The snapshot carries explicit descriptor views. */

/* EN/RU: Frozen owner identity used to fence one complete group. / Идентичность владельца для завершения группы. */
typedef struct MigrationMember
{
    int pid; /* Source PID within the private debugger session. */
    unsigned long sequence; /* Exact acknowledged instruction sequence. */
} MigrationMember;


/* EN/RU: Append-only snapshot buffer. / Буфер последовательной записи снимка. */
typedef struct MigrationBytes
{
    unsigned char *data;
    size_t size;
    size_t capacity;
} MigrationBytes;

/* EN/RU: Range reader which owns no storage. / Чтение диапазона без владения памятью. */
typedef struct MigrationRead
{
    const unsigned char *data;
    size_t size;
} MigrationRead;

/* EN/RU: Graph nodes and relocations distinguish strong refs from borrowed addresses.
 * Узлы и правки различают сильные ссылки и заимствованные адреса. */
enum
{
    MigrationString = 1,
    MigrationRunes,
    MigrationRecord,
    MigrationArray,
    MigrationSys, /* Legacy state with an original import ordinal. */
    MigrationModuleLink, /* File-backed module instance, with a separate data node. */
    MigrationNativeLink, /* Locally registered native module and exact exports. */
    MigrationDescriptor, /* Exact numbered descriptor from the original caller grant. */
    MigrationArrayView, /* Strong root identity and byte displacement. */
    MigrationChannel, /* Local mover, owning buffer and ring geometry. */
    MigrationRemoteLink, /* Original compiler import table and a granted Styx library path. */
    MigrationVfsRoot, /* Exact VFS capability projected under the original caller grant. */
    MigrationChannelProxy, /* Persistent remote channel with an exact delegated native route. */

    MigrationStrong = 1,
    MigrationStrongMP,
    MigrationAddressMP,
    MigrationAddressFrame,
    MigrationAddressObject,
    MigrationAddressPC,
    MigrationBorrowedObject /* Exact identity used by a raw ALT guard cell. */
};

/* EN/RU: Reserved array descriptors beyond module type indices. / Встроенные типы элементов вне таблицы модуля. */
enum
{
    MigrationByte = UINT32_MAX,
    MigrationWord = UINT32_MAX - 1,
    MigrationBig = UINT32_MAX - 2,
    MigrationReal = UINT32_MAX - 3,
    MigrationPointer = UINT32_MAX - 4
};

/* EN: Return a native-cell scalar layout tag or zero for an unsupported layout.
 * RU: Вернуть метку скалярной раскладки или ноль для неподдерживаемой. */
uint32_t dvm_migration_abi(void);

/* EN/RU: Append bytes or one little-endian word. / Добавить байты или одно слово little-endian. */
int dvm_migration_append(MigrationBytes *, const void *, size_t);
int dvm_migration_put(MigrationBytes *, uint32_t);

/* EN/RU: Consume bytes or one little-endian word. / Прочитать байты или одно слово little-endian. */
const unsigned char *dvm_migration_take(MigrationRead *, size_t);
int dvm_migration_get(MigrationRead *, uint32_t *);

/* EN/RU: Get a pointer map bit at a byte offset. / Прочитать бит карты по смещению. */
int dvm_migration_mapped(const struct Type *, size_t offset);

/* EN: Build a coherent continuation from an acknowledged interpreter stop.
 * RU: Собрать согласованное продолжение из подтверждённой остановки. */
const char *dvm_migration_capture(struct DebugTarget *, MigrationBytes *);

/* EN: Prepare strictly private state from the uploaded envelope, without running init.
 * RU: Подготовить приватное состояние из полученного контейнера без запуска init. */
struct MigrationRestore *dvm_migration_prepare(const char *, const unsigned char *, size_t,
    struct DVM_Namespace *libraries);

/* EN: Preopen the exact file grants and attach snapshot FD roots to that owned table.
 * RU: Открыть точные выдачи и привязать корни FD снимка к полученной таблице. */
int dvm_migration_bind_resources(struct MigrationRestore *, struct DVM_LaunchHandoff *, int original);

/* EN: Create an owned VFS view of the exact source .dis image.
 * RU: Создать отдельное представление исходного образа .dis для VFS. */
struct DVM_Provider *dvm_migration_image(const struct MigrationRestore *);

/* EN: Publish the prepared stack and registers into one fresh dedicated child.
 * RU: Передать подготовленные стек и регистры одному новому выделенному потомку. */
int dvm_migration_resume(struct MigrationRestore *, struct DVM_LaunchHandoff *,
    const struct DVM_LaunchCompletion *);

/* EN: Release private staging, or its extra references after publication.
 * RU: Освободить подготовку или её дополнительные ссылки после публикации. */
void dvm_migration_release(struct MigrationRestore *);
#endif
