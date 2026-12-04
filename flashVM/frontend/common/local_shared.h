/* Copyright (c) 2026 bhgv
 * EN: Native desktop persistence for owner-thread SharedObject requests.
 * RU: Настольное нативное хранилище для SharedObject в потоке-владельце.
 */
#ifndef FVM_DESKTOP_LOCAL_SHARED_H
#define FVM_DESKTOP_LOCAL_SHARED_H /* Private desktop storage policy. */
#include "flashvm/avm1_shared_object.h"


/* EN: Read, replace or remove one record under the desktop's per-user storage directory.
 * RU: Прочитать, заменить или удалить запись в каталоге данных пользователя.
 */
FVM_Result fvm_desktop_shared_storage(const FVM_AVM1SharedObjectRequest *, void *);
#endif
