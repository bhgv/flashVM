/* Copyright (c) 2026 bhgv
 * [GC:] EN: FP11.8 cached-sample methods for GameInputDevice.
 * RU: Методы кэширования выборок GameInputDevice FP11.8.
 */
#ifndef FVM_AVM2_GAME_INPUT_CACHE_HPP
#define FVM_AVM2_GAME_INPUT_CACHE_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{
/* EN: Required cache method arity, or NO_METHOD.
 * RU: Обязательная арность метода кэша либо NO_METHOD. */
size_t game_input_cache_arity(const FVM_Value &name);

/* [GC:] EN: Validate arguments, use native ring, publish ByteArray transactionally.
 * RU: Проверить аргументы, использовать кольцо, транзакционно записать ByteArray. */
FVM_Result call_game_input_cache(FVM_Object &device, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out);
}
#endif
