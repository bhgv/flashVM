/* Copyright (c) 2026 bhgv
 * EN: Native desktop persistence for owner-thread SharedObject requests.
 * RU: Настольное нативное хранилище для SharedObject в потоке-владельце.
 */
#ifndef FVM_DESKTOP_LOCAL_SHARED_H
#define FVM_DESKTOP_LOCAL_SHARED_H /* Private desktop storage policy. */
#include "flashvm/avm1_shared_object.h"


/* EN: Bind the desktop store and its configured SOL format to this owner context.
 * RU: Назначить контексту-владельцу настольное хранилище и выбранный формат SOL. */
FVM_Result fvm_desktop_shared_install(FVM_Context *);
#endif
