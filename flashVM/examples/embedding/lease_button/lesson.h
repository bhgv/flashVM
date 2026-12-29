/* Copyright (c) 2026 bhgv
 * EN: Run the same SWF with local and optionally remote handlers.
 * RU: Запустить один SWF с локальным и необязательным удалённым обработчиком.
 */
#ifndef FVM_LEASE_BUTTON_LESSON_H
#define FVM_LEASE_BUTTON_LESSON_H
#include "flashvm/styxrpc_module.h" /* Checked module declaration / Проверенное описание. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Paths name the generated movie and shared library. Optional spec borrows
 * an already mounted Dis session until return. Returns nonzero on success.
 * RU: Пути к собранным SWF и библиотеке. Необязательный spec заимствует
 * смонтированную Dis-сессию до возврата. Успех даёт ненулевой результат. */
int lease_button_lesson(const char *movie, const char *library, const FVM_StyxRpcLoadSpec *spec);

#ifdef __cplusplus
}
#endif
#endif
