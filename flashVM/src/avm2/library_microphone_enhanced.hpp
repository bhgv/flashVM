/* Copyright (c) 2026 bhgv
 * EN: AVM2 FP10.3 descriptors above the common capture C API.
 * RU: Дескрипторы AVM2 FP10.3 над общим C API захвата.
 */
#ifndef FVM_LIBRARY_MICROPHONE_ENHANCED_HPP
#define FVM_LIBRARY_MICROPHONE_ENHANCED_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
/* EN: Match only these new traits and admit them in the declaring profile.
 * RU: Сопоставить только новые трейты и допустить в профиле объявления. */
bool enhanced_microphone_trait(GlobalNative instance, GlobalNative klass, const FVM_Value &name);
bool enhanced_microphone_admitted(FVM_Context *context);

/* [GC:] EN: Managed snapshots, independent from device state.
 * RU: Управляемые снимки, независимые от состояния устройства. */
FVM_Result construct_enhanced_options(FVM_Context *context, size_t count, FVM_Value &out);
FVM_Result read_enhanced_option(FVM_Object &receiver, const FVM_Value &name, FVM_Value &out);
FVM_Result write_enhanced_option(FVM_Object &receiver, const FVM_Value &name, const FVM_Value &value);
FVM_Result read_enhanced_mode(const FVM_Value &name, FVM_Value &out);
FVM_Result read_enhanced_microphone(FVM_Context *context, FVM_Object *microphone, FVM_Value &out);
FVM_Result write_enhanced_microphone(FVM_Context *context, FVM_Object *microphone, const FVM_Value &value);
}
#endif
