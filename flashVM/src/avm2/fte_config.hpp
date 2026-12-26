/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native FTE paragraph and tab configuration.
 * RU: Нативная конфигурация абзаца и табуляции FTE.
 */
#ifndef FVM_AVM2_FTE_CONFIG_HPP
#define FVM_AVM2_FTE_CONFIG_HPP
#include "library_values.hpp"
#include "fte_block.h"

namespace fvm_avm2
{
/* EN: Stable TextBlock slot layout; content is the first strong edge.
 * RU: Стабильная схема TextBlock; содержимое — первая сильная ссылка. */
enum BlockSlot
{
    BlockContent, BlockTabs, BlockJustifier, BlockRotation, BlockBaseline,
    BlockBidi, BlockScaling, BlockFont, BlockSize, BlockUserData,
    BlockFirstLine, BlockLastLine, BlockInvalidLine, BlockCreationResult,
    BlockConstructor
};

/* EN: Recognize configured native classes and concrete justifiers.
 * RU: Распознать нативные классы настройки и конкретные выравниватели. */
bool fte_config_class(GlobalNative id);
bool fte_justifier_class(GlobalNative id);

/* EN: Fixed property and method membership without allocation.
 * RU: Проверить наличие фиксированного свойства/метода без выделений. */
bool fte_config_property(GlobalNative id, const FVM_Value &name);
size_t fte_config_arity(GlobalNative id, const FVM_Value &name);

/* [GC:] EN: Read or coerce/validate/publish one field on a rooted receiver.
 * RU: Прочитать либо привести, проверить и опубликовать поле удерживаемой записи. */
FVM_Result read_fte_config(FVM_Object &record, GlobalNative id, const FVM_Value &name, FVM_Value &out);
FVM_Result write_fte_config(FVM_Object &record, GlobalNative id, const FVM_Value &name, const FVM_Value &value);

/* [GC:] EN: Clone a rooted concrete TabStop or justifier into a new managed value.
 * RU: Клонировать удерживаемый TabStop или выравниватель в новую запись. */
FVM_Result clone_fte_config(FVM_Object &record, FVM_Value &out);

/* [GC:] EN: Copy/validate a rooted tab Vector; deep copy its individual records.
 * RU: Проверить и глубоко скопировать удерживаемый Vector и его записи табуляции. */
FVM_Result copy_fte_tabs(FVM_Context *context, const FVM_Value &input, FVM_Value &out);

/* [GC:] EN: Borrow the rooted block's private copied TabStop vector. Fill
 * positions[0..count) (capacity supplied by caller) with START stops only.
 * Null/empty returns count zero; non-START or over-limit returns UNSUPPORTED.
 * RU: Заимствовать закрытую копию вектора TabStop удерживаемого блока.
 * Заполнить positions[0..count) (capacity задаёт вызывающий) позициями START.
 * Null/пустой вектор даёт ноль; иной тип или лимит — UNSUPPORTED. */
FVM_Result read_fte_start_tabs(FVM_Context *context, const FVM_Value &input,
    double *positions, size_t capacity, size_t &count);

}
#endif
