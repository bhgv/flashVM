/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the tracing projection of runtime values in one movie domain.
 * RU: Сопровождать отражение исполняемых значений домена для обхода GC.
 */
#ifndef FVM_AVM2_DOMAIN_REFERENCES_HPP
#define FVM_AVM2_DOMAIN_REFERENCES_HPP /* Owner-only domain write helpers. */

#include "flashvm/value.h"

struct FVM_AVM2Movie; /* Managed domain and reference pages. */

namespace fvm_avm2
{


/* [GC:] EN: Install the value at position in script entry. Zero denotes the
 * script global object and subsequent indices are fixed slots.
 * RU: Записать значение position скрипта entry. Ноль обозначает глобальный
 * объект скрипта, следующие индексы обозначают фиксированные слоты. */
void store_script_value(FVM_AVM2Movie &movie, size_t entry, size_t position, const FVM_Value &value);


/* [GC:] EN: Install value at position in the primary capture of class klass.
 * RU: Записать value в position основного захвата класса klass. */
void store_class_scope(FVM_AVM2Movie &movie, size_t klass, size_t position, const FVM_Value &value);


/* [GC:] EN: Drop the primary capture of klass after failed initialization.
 * RU: Снять основной захват класса klass после ошибки инициализации. */
void clear_class_scopes(FVM_AVM2Movie &movie, size_t klass);

}
#endif
