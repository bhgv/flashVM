/* Copyright (c) 2026 bhgv
 * EN: Real-module timer fixture. RU: Тест таймеров реального модуля.
 */
#ifndef FVM_TEST_NATIVE_TIMER_CALLBACKS_HPP
#define FVM_TEST_NATIVE_TIMER_CALLBACKS_HPP
#include "event_callbacks.hpp"

/* EN: Run AS3 timer utilities through original ABC, leaving two pending.
 * RU: Выполнить утилиты таймеров через ABC, оставить две регистрации. */
bool timer_callbacks(FVM_Object *root, State &state, const FVM_Value &callback,
    GuestMember direct, GuestMember apply);

/* EN: Drop both revoked timers at the next owner poll, without module entry.
 * RU: Снять обе отозванные регистрации при опросе, без входа в модуль. */
bool revoked_timer_callbacks(FVM_Object *root, State &state);
#endif
