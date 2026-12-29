/* Copyright (c) 2026 bhgv
 * EN: FP27 playback device traits. RU: Трейты устройств вывода FP27.
 */
#ifndef FVM_AVM2_AUDIO_OUTPUT_HPP
#define FVM_AVM2_AUDIO_OUTPUT_HPP /* Trait guard / Защита трейтов. */
#include "native_library.hpp"

namespace fvm_avm2
{


/* EN: Identify media classes. RU: Определить классы мультимедиа. */
bool audio_output_class(GlobalNative id);


/* EN: Match fixed traits. RU: Распознать фиксированные трейты. */
bool audio_output_member(GlobalNative id, bool instance, const FVM_Value &name);


/* EN: Check caller profile. RU: Проверить профиль вызывающего. */
bool audio_output_admitted(FVM_Context *context);


/* [GC:] EN: Handle construction. RU: Обработать создание. */
FVM_Result construct_audio_output(FVM_Context *context, GlobalNative id, size_t count, FVM_Value &out);


/* [GC:] EN: Return a fresh array or fixed trait. RU: Вернуть новый массив или трейт. */
FVM_Result read_audio_output(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
    bool instance, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Validate a user selection. RU: Проверить выбор пользователя. */
FVM_Result write_audio_output(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
    bool instance, const FVM_Value &name, const FVM_Value &value);
}
#endif
