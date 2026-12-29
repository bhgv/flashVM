/* Copyright (c) 2026 bhgv
 * EN: Caller-scoped AIR 51 String, Array and Vector methods.
 * RU: Методы String, Array и Vector с учётом вызывающего профиля AIR 51.
 */
#ifndef FVM_AVM2_AIR51_SEQUENCES_HPP
#define FVM_AVM2_AIR51_SEQUENCES_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
/* EN: Recognize the new names independently of caller eligibility.
 * RU: Распознать новые имена независимо от допуска вызывающего кода. */
bool air51_string_key(const FVM_Value &key);
bool air51_collection_key(const FVM_Value &key);

/* EN: Report arity, or NO_METHOD if absent in the active caller.
 * RU: Вернуть арность или NO_METHOD для недоступного вызывающему метода. */
size_t air51_sequence_arity(FVM_Context *context, const FVM_Value &key, bool string);
}
#endif
