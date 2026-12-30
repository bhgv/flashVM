/* Copyright (c) 2026 bhgv
 * EN: Read-only AIR native-extension container inspection; no loading of code.
 * RU: Чтение контейнера расширения AIR без загрузки или исполнения кода.
 */
#ifndef FLASHVM_ANE_H
#define FLASHVM_ANE_H /* Public C89 guard / Защита интерфейса C89. */
#include "flashvm.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_ANE_DESCRIPTOR_LIMIT (256UL * 1024UL) /* Decoded XML byte cap / Предел XML в байтах. */
#define FVM_ANE_DESCRIPTOR_ENCODED_LIMIT (512UL * 1024UL) /* Compressed byte cap / Предел сжатых байтов. */


/* EN: Copy exactly the counted META-INF/ANE/extension.xml bytes from a borrowed
 * single-disk ZIP32 ANE of archive_size bytes. Output has capacity bytes, no
 * terminator is added. written is a separate size_t output. Both outputs are
 * unchanged on any error. Stored/raw DEFLATE, CRC and local/central consistency
 * are checked; encrypted and ZIP64 descriptors are unsupported. No XML parsing,
 * signature verification, extraction, other entry loading or VM access.
 * Independent calls may run on any thread with independent buffers.
 * RU: Скопировать байты META-INF/ANE/extension.xml из заимствованного однотомного
 * ZIP32 ANE длиной archive_size. output имеет capacity байтов, ноль не добавляется.
 * written — отдельный выход size_t. При ошибке оба выхода неизменны. Проверяются
 * stored/raw DEFLATE, CRC, соответствие локальной записи центральной; шифрование
 * и ZIP64 не поддерживаются. Нет разбора XML, проверки подписи, извлечения
 * файлов, загрузки прочих записей или обращения к VM. Независимые буферы
 * допускают вызовы в разных потоках.
 */
FVM_API FVM_Result fvm_ane_read_descriptor(const void *archive, size_t archive_size,
    void *output, size_t capacity, size_t *written);

#define FVM_ANE_PLATFORM_LIMIT 128U /* Distinct platform records / Число записей платформ. */


/* EN: Borrow one counted UTF-8 field within descriptor input. An absent field
 * has null data and size zero. No terminator or ownership transfer.
 * RU: Заимствовать поле UTF-8 внутри входного дескриптора. У отсутствующего
 * поля data равно нулю, size равно нулю. Нет терминатора или передачи владения. */
typedef struct FVM_ANESpan
{
    const char *data; /* Borrowed input / Заимствованный вход. */
    size_t size;     /* Bytes / Байты. */
} FVM_ANESpan;


/* EN: Deployment declared in XML, not an execution or ABI decision.
 * RU: Способ развёртывания из XML, не решение об исполнении или ABI. */
typedef enum FVM_ANEDeployment
{
    FVM_ANE_APPLICATION = 1, /* Native/application library / Библиотека приложения. */
    FVM_ANE_DEVICE = 2      /* Device deployment / Развёртывание устройства. */
} FVM_ANEDeployment;


/* EN: Exact selected platform metadata; set struct_size before calling.
 * RU: Метаданные точно выбранной платформы; задать struct_size перед вызовом. */
typedef struct FVM_ANEInfo
{
    unsigned long struct_size;  /* sizeof(FVM_ANEInfo). */
    FVM_ANESpan namespace_version; /* Extension namespace version / Версия пространства имён. */
    FVM_ANESpan id;             /* Extension identifier / Идентификатор расширения. */
    FVM_ANESpan version;        /* Extension versionNumber / Версия расширения. */
    FVM_ANESpan platform;       /* Exact platform name / Точное имя платформы. */
    FVM_ANEDeployment deployment; /* Declared deployment / Объявленное развёртывание. */
    FVM_ANESpan native_library; /* Optional simple library filename / Имя библиотеки. */
    FVM_ANESpan initializer;    /* Optional initializer / Инициализатор. */
    FVM_ANESpan finalizer;      /* Optional finalizer / Финализатор. */
} FVM_ANEInfo;


/* EN: Inspect counted UTF-8 XML in the supported ANE descriptor subset. Select
 * the exact platform bytes (including an explicitly requested "default"); do
 * not fall back, map architecture or execute. info is separate output, unchanged
 * on failure. All result spans borrow XML until its owner releases it.
 * RU: Проверить XML UTF-8 поддерживаемого подмножества ANE. Выбрать точное имя
 * платформы (включая явный "default"); без автовыбора, сопоставления архитектуры
 * или исполнения. info — отдельный выход, неизменный при отказе. Все срезы
 * заимствуют XML до его освобождения владельцем. */
FVM_API FVM_Result fvm_ane_select_platform(const char *xml, size_t size,
    const char *platform, size_t platform_size, FVM_ANEInfo *info);

#ifdef __cplusplus
}
#endif
#endif
