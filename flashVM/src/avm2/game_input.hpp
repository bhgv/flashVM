/* Copyright (c) 2026 bhgv
 * [GC:] EN: Versioned FP11.8 native game controller classes and polling traits.
 * RU: Версионные нативные классы игровых контроллеров FP11.8 и трейты опроса.
 */
#ifndef FVM_AVM2_GAME_INPUT_HPP
#define FVM_AVM2_GAME_INPUT_HPP /* Internal declaration guard / Защита объявления. */
#include "native_library.hpp"

namespace fvm_avm2
{


/* EN: Identify one of the three controller classes; check caller separately.
 * RU: Определить один из трёх классов; допуск вызывающего отдельно. */
bool game_input_class(GlobalNative id);


/* EN: Test a fixed public trait without reading its value or allocating.
 * RU: Проверить фиксированный трейт без чтения значения и выделения. */
bool game_input_member(GlobalNative id, bool instance, const FVM_Value &name);


/* EN: Admission against the current calling movie and selected profile.
 * RU: Допуск по текущему фильму вызова и выбранному профилю. */
bool game_input_admitted(FVM_Context *context);


/* EN: Required argument count for a permitted method, otherwise NO_METHOD.
 * RU: Число обязательных аргументов допущенного метода, иначе NO_METHOD. */
size_t game_input_arity(FVM_Context *context, GlobalNative id, bool instance, const FVM_Value &name);


/* [GC:] EN: Construct GameInput only; device/control instances belong to the VM.
 * RU: Создать только GameInput; экземпляры устройства/контрола принадлежат VM. */
FVM_Result construct_game_input(FVM_Context *context, GlobalNative id, size_t count, FVM_Value &out);


/* [GC:] EN: Read a public fixed trait on a rooted class/object. Methods bind later.
 * RU: Прочитать фиксированный трейт удерживаемого класса/объекта; методы связываются позже. */
FVM_Result read_game_input(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Set enabled after conversion; reject fixed read-only or hidden traits.
 * RU: Установить enabled после преобразования; отклонить read-only и скрытые трейты. */
FVM_Result write_game_input(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &name, const FVM_Value &value);


/* [GC:] EN: Enumerate by index, returning stable rooted device/control identities.
 * RU: Перечислить по индексу, возвращая стабильные удерживаемые идентичности. */
FVM_Result call_game_input(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);
}
#endif
