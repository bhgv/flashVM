/* Copyright (c) 2026 bhgv
 * EN: Install the native AS1/AS2 Sound class and portable class callbacks.
 * RU: Установить нативный класс AS1/AS2 Sound и переносимые обработчики класса.
 */
#ifndef FVM_LINKED_SOUND_HPP
#define FVM_LINKED_SOUND_HPP /* Private standard-library declaration. */
#include "connection/connections.hpp"

#define FVM_LINKED_SOUND_VERSION 0x0008U /* Sound appears in SWF5. */
#define FVM_LINKED_SOUND_TIME_VERSION 0x0080U /* Duration and position appear in SWF6. */

/* [GC:] Stage the class and its prototype in the unpublished standard namespace. */
FVM_Result fvm_linked_sound_stage(FVM_Context *, fvm_connections::Properties &);
/* Resolve a class callback's stable graph ID in either direction. */
unsigned long fvm_linked_sound_callback_id(FVM_NativeFunction);
FVM_NativeFunction fvm_linked_sound_callback_from_id(unsigned long);


/* [GC:] EN: Deliver a borrowed binary body (or failure) after the owner has
 * checked the request serial. Copy decoded audio before returning; may run
 * the Sound.onLoad callback. RU: Передать двоичные данные или отказ после
 * проверки serial у владельца. Скопировать звук до возврата; возможен onLoad. */
FVM_Result fvm_external_sound_received(FVM_Context *, FVM_Object *, const void *, size_t, bool);


/* [GC:] EN: Consume the next borrowed sound body chunk after the owner checked its serial.
 * Submit complete PCM frames without issuing a terminal script callback.
 * RU: Принять очередную порцию звуковых данных после проверки serial владельцем.
 * Передать готовые кадры PCM без завершающего вызова скрипта. */
FVM_Result fvm_external_sound_chunk(FVM_Context *, FVM_Object *, const void *, size_t);
#endif
