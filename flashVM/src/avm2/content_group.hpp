/* Copyright (c) 2026 bhgv
 * [GC:] EN: Internal helpers for content tree traversal and atomic edits.
 * RU: Внутренние помощники обхода дерева и атомарного редактирования содержимого.
 */
#ifndef FVM_AVM2_CONTENT_GROUP_HPP
#define FVM_AVM2_CONTENT_GROUP_HPP
#include "content_group.h"
#include "content_storage.hpp"
#include "vector_value.hpp"

namespace fvm_avm2
{


/* EN: Borrow private Vector storage from rooted group, null for empty initial group.
 * RU: Заимствовать закрытое хранилище Vector, null для новой пустой группы. */
VectorValue *group_children(const FVM_Object &group);


/* EN: Return number of immediate children of rooted group.
 * RU: Вернуть число непосредственных детей удерживаемой группы. */
size_t group_count(const FVM_Object &group);


/* EN: Find declared group method arity, or NO_METHOD.
 * RU: Найти арность метода группы либо NO_METHOD. */
size_t group_arity(const FVM_Value &name);


/* EN: Convert INVALID_ARGUMENT into a catchable group argument error.
 * RU: Преобразовать INVALID_ARGUMENT в перехватываемую ошибку аргумента. */
FVM_Result group_error(FVM_Context *context, FVM_Result result);


/* EN: Validate a rooted record's new rotation against ancestors/descendants.
 * RU: Проверить новый поворот удерживаемой записи относительно предков и потомков. */
FVM_Result validate_content_rotation(FVM_Object &record, const FVM_Value &rotation);


/* EN: Check attachment of detached or internally moved elements; all inputs
 * rooted. Allowed parent can be null or a source in an atomic group move.
 * RU: Проверить присоединение свободных или переносимых элементов. Ввод
 * удерживается. allowed может быть null или источником атомарного переноса. */
FVM_Result validate_group_children(FVM_Object &group, const FVM_Value *values,
    size_t count, FVM_Object *allowed);


/* [GC:] EN: Create isolated typed Vector from rooted list; charge owner budget.
 * RU: Создать изолированный типизированный Vector удерживаемого списка с учётом бюджета. */
FVM_Result group_vector(FVM_Context *context, const FVM_Value *values, size_t count, FVM_Value &out);


/* [GC:] EN: Prepare a replacement vector and optional removed vector while
 * the old graph remains unchanged. Outputs are assigned only on success.
 * RU: Подготовить вектор замены и необязательный вектор удалённых элементов,
 * не меняя дерево. Результаты записать только при успехе. */
FVM_Result stage_group_edit(FVM_Object &group, size_t begin, size_t end,
    const FVM_Value *values, size_t count, FVM_Value &next, FVM_Value *removed);


/* [GC:] EN: Commit staged replacement in one non-allocating owner-thread phase.
 * RU: Опубликовать подготовленную замену в одной фазе потока владельца без выделений. */
void publish_group_edit(FVM_Object &group, size_t begin, size_t end, const FVM_Value &next);


/* [GC:] EN: Build a fresh rooted content node with initialized slots and null links.
 * RU: Создать свежий узел содержимого с заполненными полями и пустыми связями. */
FVM_Result make_group_node(FVM_Context *context, const FVM_Value &klass, GlobalNative id,
    const FVM_Object *source, FVM_Value &out);


}
#endif
