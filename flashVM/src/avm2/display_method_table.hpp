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
    GetAt,       /* Return a child by its current index. */
    GetIndex,    /* Return the index of a direct child. */
    GetNamed,    /* Find the bottommost direct child with a name. */
    Contains,    /* Test ancestry including the receiver itself. */
    GetHits,     /* Collect accessible objects below a stage point. */
    RestrictedHits, /* Test whether a hit is omitted for its origin. */
    Remove,      /* Detach a direct child. */
    RemoveAt,    /* Detach a child selected by index. */
    AppendChild,         /* Attach or move to the front of the list. */
    AddAt,       /* Attach or move to a chosen index. */
    SetIndex,    /* Move one current direct child. */
    Swap,        /* Exchange two current direct children. */
    SwapAt       /* Exchange children at two indices. */
};


/* EN: Describe positional operand types and whether the operation mutates the scene.
 * RU: Задать типы позиционных аргументов и признак изменения сцены. */
struct DisplayMethod
{
    const char *name; /* Counted public lookup against this spelling. */
    Operation op;   /* Native implementation. */
    Type first;     /* Coercion for the first required operand. */
    Type second;    /* Coercion for the second operand, or VoidType if absent. */
    bool mutation;  /* Loader owns placement and disallows this method. */
};

/* EN: Borrow immutable declaration for name, or null if absent.
 * RU: Заимствовать неизменяемое объявление name либо null. */
const DisplayMethod *find_method(const FVM_Value &name);
}
}
#endif
