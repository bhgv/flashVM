/* Copyright (c) 2026 bhgv
 * EN: Exact executable VFS node for trusted, locally built Dis adapters.
 * RU: Исполняемый узел VFS для доверенных локально собранных адаптеров Dis.
 */
#ifndef DVM_MODULE_ADAPTER_H
#define DVM_MODULE_ADAPTER_H
#include "provider.h"


/* EN: Copy local image bytes into an immutable exact-root provider, or return NULL.
 * Native publisher supplies trusted bytes. Caller owns the returned provider.
 * RU: Скопировать доверенный локальный образ в неизменяемый провайдер, либо NULL.
 * Вызывающий владеет возвращённым провайдером. */
DVM_Provider *dvm_module_adapter(const void *bytes, size_t size);

/* EN: Adopt a complete immutable RAM image on success only.
 * RU: Принять полный неизменяемый образ из RAM только при успехе. */
DVM_Provider *dvm_module_upload_image(void *bytes, size_t size);

/* EN: Borrow immutable uploaded bytes while the exact provider is held.
 * RU: Заимствовать неизменяемые байты при удержании точного провайдера. */
const unsigned char *dvm_module_upload_bytes(DVM_Provider *provider, size_t *size);

/* EN/RU: Pair an exact read-only original node with a trusted local adapter.
 * Связать исходный узел только для чтения с доверенным локальным адаптером. */
DVM_Provider *dvm_module_publish(DVM_Provider *original, DVM_Provider *adapter);
/* EN/RU: Also require an exact cancellable profile file on typed load.
 * Также требовать точный файл профиля с отменой при типизированном load. */
DVM_Provider *dvm_module_publish_profile(DVM_Provider *original, DVM_Provider *adapter,
    DVM_Provider *profile, unsigned long tag);
/* EN/RU: Publish one remote fn(int):int without a local bytecode adapter.
 * Опубликовать удалённую fn(int):int без локального адаптера Dis. */
DVM_Provider *dvm_module_publish_scalar(DVM_Provider *original, DVM_Provider *profile,
    unsigned long profile_tag, unsigned long request_tag, unsigned long reply_tag);
/* EN/RU: Publish scalar library with exact borrowed route grants captured on success.
 * Опубликовать скалярную библиотеку с захваченными файлами маршрута. */
DVM_Provider *dvm_module_publish_scalar_files(DVM_Provider *original, DVM_Provider *profile,
    unsigned long profile_tag, DVM_Provider *request, unsigned long request_tag,
    DVM_Provider *reply, unsigned long reply_tag);

/* EN: Copy counted bytes into an owned read-only file. The basename must live
 * as long as the provider. Return NULL if size is invalid or allocation fails.
 * RU: Скопировать байты в собственный файл для чтения. Имя живёт столько же,
 * сколько провайдер. Вернуть NULL при неверном размере или нехватке памяти. */
DVM_Provider *dvm_readonly_image_file(const void *bytes, size_t size, const char *name);

/* EN: Copy verified .ref-names bytes into an owned read-only, non-executable file.
 * RU: Скопировать проверенные .ref-names в собственный файл только для чтения. */
DVM_Provider *dvm_module_ref_names_file(const void *bytes, size_t size);

/* EN: Copy verified module description bytes to an owned read-only file.
 * RU: Скопировать описание модуля в собственный файл только для чтения. */
DVM_Provider *dvm_module_description_file(const void *bytes, size_t size);
#endif
