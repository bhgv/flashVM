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
struct DVM_LaunchCompletion;
struct MigrationRestore;

#define DVM_MIGRATION_MAGIC "DVMCONT1" /* Original single-instance format. */
#define DVM_MIGRATION_GRAPH "DVMCONT2" /* Shared graph and original code for all module instances. */
#define DVM_MIGRATION_FRAMES 128
#define DVM_MIGRATION_PREPARE "disvm-transfer-prepare"
#define DVM_MIGRATION_COMMIT "disvm-transfer-commit"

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

    MigrationStrong = 1,
    MigrationStrongMP,
    MigrationAddressMP,
    MigrationAddressFrame,
    MigrationAddressObject,
    MigrationAddressPC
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
const char *dvm_migration_capture(const struct DebugTarget *, MigrationBytes *);

/* EN: Prepare strictly private state from the uploaded envelope, without running init.
 * RU: Подготовить приватное состояние из полученного контейнера без запуска init. */
struct MigrationRestore *dvm_migration_prepare(const char *, const unsigned char *, size_t);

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
