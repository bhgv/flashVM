/* Copyright (c) 2026 bhgv
 * EN: An append-only RAM directory shared by a DisVM namespace and its native Styx dispatcher.
 * RU: Каталог в памяти с добавлением файлов, общий для пространства DisVM и диспетчера Styx.
 */
#ifndef DVM_NATIVE_RAM_FILES_H
#define DVM_NATIVE_RAM_FILES_H
#include "provider.h"

typedef struct DvmRamFile DvmRamFile; /* Private writer reservation until publication or cancellation. */


/* EN: Create an owned empty RAM provider. Its regular files can only be read after publication.
 * RU: Создать пустой провайдер в памяти. Обычные файлы доступны для чтения после публикации. */
DVM_Provider *dvm_ram_files(void);


/* EN: Reserve a new basename and copy it while the dispatcher pins the exact RAM provider.
 * Return an unpublished entry or NULL for duplicate names, invalid names or allocation failure.
 * RU: Зарезервировать и скопировать новое имя, пока диспетчер удерживает точный провайдер.
 * Вернуть невидимую запись либо NULL при повторе имени, неверном имени или нехватке памяти. */
DvmRamFile *dvm_ram_reserve(DVM_Provider *root, const char *name);


/* EN: Return portable mode bits for a validated basename. Only .dis files permit local load.
 * RU: Вернуть биты режима для проверенного имени. Обычный load разрешён файлам .dis. */
unsigned dvm_ram_file_mode(const char *name);


/* EN: Publish a previously reserved entry, consuming it and the exact native buffer.
 * Root stays pinned. NULL bytes are valid for a zero-byte file. No allocation or file I/O.
 * RU: Опубликовать ранее зарезервированную запись и принять её буфер. Корень удерживается.
 * NULL допустим для пустого файла. Без выделения памяти и файлового ввода-вывода. */
void dvm_ram_publish(DVM_Provider *root, DvmRamFile *entry, void *bytes, size_t size);


/* EN: Consume the unused reservation, leaving the name available. NULL is harmless.
 * RU: Освободить неиспользованную резервацию. Имя снова доступно. NULL допустим. */
void dvm_ram_cancel(DVM_Provider *root, DvmRamFile *entry);

#endif
