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

#ifdef __cplusplus
}
#endif
#endif
