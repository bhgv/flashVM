/* Copyright (c) 2026 bhgv
 * EN: Fixed display method declarations, separated from scene traversal.
 * RU: Фиксированные объявления методов сцены, отдельно от обхода дерева.
 */
#ifndef FVM_AVM2_DISPLAY_METHOD_TABLE_HPP
#define FVM_AVM2_DISPLAY_METHOD_TABLE_HPP
#include "types.hpp"

namespace fvm_avm2
{
namespace display_method_detail
{
/* EN: Classify known DisplayObjectContainer methods.
 * RU: Различать поддерживаемые методы DisplayObjectContainer. */
enum Operation
{
    GetAt,       /* Child by index / Ребёнок по индексу. */
    GetIndex,    /* Direct child index / Индекс прямого ребёнка. */
    GetNamed,    /* Name in painter order / Имя в порядке рисования. */
    Contains,    /* Ancestry incl. self / Родство, включая себя. */
    GetHits,     /* Accessible hits / Доступные попадания. */
    RestrictedHits, /* Restricted hit / Ограниченное попадание. */
    Remove,      /* Detach child / Отсоединить ребёнка. */
    RemoveAt,    /* Detach by index / Отсоединить по индексу. */
    RemoveRange, /* Detach snapshot range / Отсоединить диапазон снимка. */
    AppendChild,         /* Attach at front / Поместить поверх. */
    AddAt,       /* Attach at index / Поместить по индексу. */
    SetIndex,    /* Move child / Переместить ребёнка. */
    Swap,        /* Swap children / Поменять детей местами. */
    SwapAt,      /* Swap indices / Поменять индексы местами. */
    StopAll      /* Stop accessible MovieClip timelines / Остановить доступные таймлайны. */
};


/* EN: Describe positional operand types and whether the operation mutates the scene.
 * RU: Задать типы позиционных аргументов и признак изменения сцены. */
struct DisplayMethod
{
    const char *name; /* Public name / Публичное имя. */
    Operation op;   /* Native operation / Нативная операция. */
    Type first;     /* First operand type / Тип первого операнда. */
    Type second;    /* Second or VoidType / Второй тип либо VoidType. */
    bool mutation;  /* Loader rejects mutation / Loader отклоняет изменения. */
};

/* EN: Borrow immutable declaration for name, or null if absent.
 * RU: Заимствовать неизменяемое объявление name либо null. */
const DisplayMethod *find_method(const FVM_Value &name);
}
}
#endif
