/* Copyright (c) 2026 bhgv
 * EN: Host storage for local ActionScript SharedObject records.
 * RU: Хранилище хоста для локальных записей SharedObject из ActionScript.
 */
#ifndef FLASHVM_AVM1_SHARED_OBJECT_H
#define FLASHVM_AVM1_SHARED_OBJECT_H /* C89 SharedObject host ABI. */
#include "value.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_SHARED_READ 0U    /* Read a complete SOL record for the caller's VM profile. */
#define FVM_AVM1_SHARED_WRITE 1U   /* Replace a record atomically. */
#define FVM_AVM1_SHARED_REMOVE 2U  /* Remove a record. */
#define FVM_AVM1_SHARED_MAX_BYTES (1024UL * 1024UL) /* Maximum complete file size. */
#define FVM_AVM1_SHARED_SOL_FLASHVM 0U /* Existing FlashVM SOL reference numbering. */
#define FVM_AVM1_SHARED_SOL_ADOBE 1U   /* Flash Player 7/8 SOL reference numbering. */


/* EN: Deliver a whole borrowed record during READ. The VM copies it before return.
 * RU: Передать заимствованную запись при READ. VM копирует её до возврата. */
typedef FVM_Result (*FVM_AVM1SharedObjectSink)(const void *, size_t, void *);


/* EN: Borrow the storage operation and all buffers for the owner-thread callback.
 * RU: Заимствовать операцию хранилища и её буферы на время вызова потока-владельца. */
typedef struct FVM_AVM1SharedObjectRequest
{
    size_t struct_size;                /* Size of this version of the argument. */
    unsigned int operation;            /* FVM_AVM1_SHARED_READ, WRITE or REMOVE. */
    const char *key;                    /* Opaque counted namespace key. Treat bytes as data. */
    size_t key_size;                    /* Number of key bytes. */
    const void *bytes;                  /* Complete SOL file for WRITE, null otherwise. */
    size_t size;                        /* Number of write bytes. */
    size_t reserve;                     /* Optional minimum disk space requested for WRITE. */
    FVM_AVM1SharedObjectSink receive;   /* Call once during successful READ. */
    void *receive_userdata;             /* Borrowed opaque payload for receive. */
} FVM_AVM1SharedObjectRequest;


/* EN: Run a synchronous storage operation on the VM owner thread without entering the VM.
 * Return FVM_NOT_FOUND for a missing READ and FVM_OK after a successful WRITE or REMOVE.
 * RU: Выполнить синхронную операцию хранилища в потоке-владельце без входа в VM.
 * Вернуть FVM_NOT_FOUND при отсутствующем READ, FVM_OK при успешном WRITE или REMOVE. */
typedef FVM_Result (*FVM_AVM1SharedObjectStorage)(const FVM_AVM1SharedObjectRequest *, void *);


/* EN: Register a borrowed host store before the first local SharedObject lookup.
 * Null storage and userdata select session-only objects. Keep userdata alive through destruction.
 * RU: Назначить хранилище до первого получения локального SharedObject.
 * Два нулевых указателя оставляют объекты только в сеансе. Хранить userdata до уничтожения. */
FVM_API FVM_Result fvm_avm1_set_shared_object_storage(FVM_Context *, FVM_AVM1SharedObjectStorage, void *);


/* EN: Register a store with explicit SOL provenance before its first open. Use the same
 * format for every record exposed by this binding. The file bytes cannot identify it.
 * RU: Назначить хранилище с явным форматом SOL до первого открытия. Использовать
 * один формат для всех записей обработчика. Байты файла не определяют этот формат. */
FVM_API FVM_Result fvm_avm1_set_shared_object_storage_ex(FVM_Context *, FVM_AVM1SharedObjectStorage, void *,
    unsigned int format);
#ifdef __cplusplus
}
#endif
#endif
