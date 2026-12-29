/* Copyright (c) 2026 bhgv
 * EN: Real-module String.replace regression. RU: Тест String.replace с модулем.
 */
#ifndef FVM_TEST_NATIVE_TEXT_CALLBACKS_HPP
#define FVM_TEST_NATIVE_TEXT_CALLBACKS_HPP
#include "event_callbacks.hpp"

/* EN: Run literal and regex replacements from original ABC.
 * RU: Выполнить буквальную и RegExp-замену из ABC. */
bool text_callbacks(FVM_Object *root,State &state,const FVM_Value &callback,
    GuestMember replace,GuestMember construct);

/* EN: Distinguish a missing match from attempted revoked invocation.
 * RU: Различить отсутствие совпадения и попытку вызова отозванной функции. */
bool revoked_text_callback(FVM_Object *root,State &state,const FVM_Value &callback,GuestMember replace);
#endif
