/* Copyright (c) 2026 bhgv
 * EN: Bounded immutable tests for owner-thread breakpoints.
 * RU: Ограниченные неизменяемые условия точек останова в потоке владельца.
 */
#ifndef FVM_DEBUG_CONDITION_HPP
#define FVM_DEBUG_CONDITION_HPP
#include "flashvm/value.h"
#include "../details/string.hpp"
#include "../details/vector.hpp"


/* EN: Comparisons read only copied literals and rooted data at the action boundary.
 * RU: Сравнения читают только литералы и данные с удерживаемыми корнями. */
enum FVM_DebugTestOp
{
    FVM_TEST_PATH, FVM_TEST_LITERAL, FVM_TEST_RETURN,
    FVM_TEST_NOT, FVM_TEST_AND, FVM_TEST_OR,
    FVM_TEST_EQ, FVM_TEST_NE, FVM_TEST_LT, FVM_TEST_LE, FVM_TEST_GT, FVM_TEST_GE
};


/* EN: Children refer to earlier nodes; paths are bounded scalar data selectors.
 * RU: Ссылки идут к предыдущим узлам, пути выбирают скалярные данные. */
struct FVM_DebugTestNode
{
    FVM_DebugTestOp op; /* Operation on the children or stored literal. */
    unsigned left, right; /* Earlier node indices for logical and comparison operations. */
    FVM_Value literal; /* Primitive fields only; string text is owned separately. */
    fvm_detail::string text; /* Counted literal or path, including any numeric indices. */
};


/* EN: The owner installs only a fully parsed condition. No managed references.
 * RU: Владелец устанавливает только полностью разобранное условие. Без ссылок на кучу VM. */
struct FVM_DebugCondition
{
    fvm_detail::vector<FVM_DebugTestNode> nodes; /* Expression tree in evaluation order. */
    fvm_detail::string text; /* Original expression for presentation and reload. */
    bool at_return; /* Any occurrence of $return restricts the point to ActionReturn. */

    FVM_DebugCondition() : at_return(false) {}
};


/* EN: Compile a counted expression between VM calls or at an acknowledged stop.
 * RU: Разобрать выражение между вызовами VM или на подтверждённой остановке. */
FVM_Result fvm_debug_compile_condition(const char *, size_t, FVM_DebugCondition &);


/* EN: Inspect only existing data in the innermost rooted activation.
 * RU: Прочитать только существующие данные текущей активации с удерживаемыми корнями. */
bool fvm_debug_condition_matches(FVM_Context *, const FVM_DebugCondition &, const FVM_Value *);


/* [GC:] EN: Resolve raw data from a parsed condition path while execution is rooted.
 * RU: Разрешить путь к данным условия при удерживаемых корнях исполнения. */
bool fvm_debug_condition_path(FVM_Context *, const fvm_detail::string &, const FVM_Value *returned, FVM_Value &);

#endif
