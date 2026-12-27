/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native SWF 10 Shader descriptors over the shared PBJ C API.
 * RU: Нативные описания Shader SWF 10 поверх общего C API PBJ.
 */
#ifndef FVM_AVM2_SHADER_VALUE_HPP
#define FVM_AVM2_SHADER_VALUE_HPP
#include "native_library.hpp"

namespace fvm_avm2
{

/* EN: Identify fixed fields without invoking an accessor.
 * RU: Распознать фиксированные поля без вызова аксессора. */
bool shader_fixed(GlobalNative id, const FVM_Value &name);

/* EN: Read a fixed field or dynamic metadata from a rooted instance.
 * RU: Прочитать фиксированное поле или динамические метаданные удержанного экземпляра. */
FVM_Result read_shader_value(FVM_Context *context, const FVM_Value &receiver,
                            GlobalNative id, const FVM_Value &name, FVM_Value &out);

/* EN: Read a class constant by exact public spelling.
 * RU: Прочитать константу класса по точному публичному имени. */
FVM_Result read_shader_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Create an independent data snapshot from a rooted ByteArray.
 * RU: Создать независимый снимок данных из удержанного ByteArray. */
FVM_Result shader_data_create(FVM_Context *context, const FVM_Value &bytes, FVM_Value &out);

/* [GC:] EN: Construct a native instance, with rooted arguments.
 * RU: Создать нативный экземпляр с удержанными аргументами. */
FVM_Result construct_shader_value(FVM_Context *context, GlobalNative id, size_t count,
                                 const FVM_Value *args, FVM_Value &out);

/* [GC:] EN: Mutate one typed property or one dynamic name transactionally.
 * RU: Транзакционно изменить одно типизированное поле или динамическое имя. */
FVM_Result write_shader_value(FVM_Context *context, const FVM_Value &receiver,
                             GlobalNative id, const FVM_Value &name, const FVM_Value &value);
}
#endif
