/* Copyright (c) 2026 bhgv
 * EN: Install the presentation's read-only text accessors.
 * RU: Подключать чтение текстов к представлению IDE.
 */
#ifndef FVM_PLAYER_ASSET_TEXT_H
#define FVM_PLAYER_ASSET_TEXT_H /* Private host input methods. */
#include "flashvm/flashvm.h"

struct StyxClient; /* Reverse mounted VFS session. */


/* EN: Add help/source readers to host, rooted by context. Borrow session
 * until the hosted movie stops. Return the registration status.
 * RU: Добавить чтение справки и исходников к удерживаемому host в context.
 * Заимствовать session до остановки ролика. Вернуть статус регистрации. */
FVM_Result fvm_player_asset_text_install(FVM_Context *context, FVM_Object *host, struct StyxClient *session);


/* EN: Add the packaged help reader to host with the borrowed reverse VFS session.
 * RU: Установить чтение справки пакета в host с заимствованным сеансом встречной VFS. */
FVM_Result fvm_player_help_text_install(FVM_Context *context, FVM_Object *host, struct StyxClient *session);

#endif
