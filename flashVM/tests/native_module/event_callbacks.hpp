/* Copyright (c) 2026 bhgv
 * EN: Real-module event delivery fixture. RU: Тест доставки событий в модуль.
 */
#ifndef FVM_TEST_NATIVE_EVENT_CALLBACKS_HPP
#define FVM_TEST_NATIVE_EVENT_CALLBACKS_HPP
#include "contract.h"

/* EN: Call a computed guest member. RU: Вызвать вычисляемый член ABC. */
typedef FVM_Result (*GuestMember)(FVM_Object *, const FVM_Value *, FVM_Value &);

/* EN: Register, deliver, remove and save a listener through module gates.
 * RU: Зарегистрировать, доставить, удалить и сохранить обработчик через шлюз модуля. */
bool event_callbacks(FVM_Object *root, State &state, const FVM_Value &callback,
    GuestMember one, GuestMember two);

/* EN: Verify saved listener after DSO unload. RU: Проверить обработчик после выгрузки DSO. */
bool revoked_event_callback(FVM_Object *root, State &state, const FVM_Value &callback, GuestMember two);
#endif
