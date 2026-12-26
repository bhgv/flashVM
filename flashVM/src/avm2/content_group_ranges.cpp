/* Copyright (c) 2026 bhgv
 * [GC:] EN: Atomically group, ungroup, merge and split existing FTE children.
 * RU: Атомарно группировать, разгруппировать, объединять и делить элементы FTE.
 */
#include "content_group.hpp"
#include "byte_array.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Check a rooted value's exact native identity without invoking AS3.
 * RU: Проверить точную нативную идентичность удерживаемого значения без AS3. */
bool exact(FVM_Context *context, const FVM_Value &value, GlobalNative id)
{
    return library_value_id(context, value) == id;
}


/* [GC:] EN: Nest the selected children under a new default-style group.
 * Allocate both replacement vectors before detaching anything.
 * RU: Поместить выбранные элементы в новую группу с исходным стилем.
 * Выделить оба вектора замены до разрыва связей. */
FVM_Result nest(FVM_Object &group, size_t first, size_t last, FVM_Value &out)
{
    FVM_Context *context = group.owner;
    const VectorValue *children = group_children(group);
    FVM_Value nested;
    FVM_Result result = make_group_node(context, content_slot(group, Constructor),
        NativeGroupElement, 0, nested);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, nested.object);
    FVM_Value inner;
    const FVM_Value *items = last > first ? children->elements.begin() + first : 0;
    result = group_vector(context, items, last - first, inner);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope inner_root(context, inner.object);
    FVM_Value next;
    result = stage_group_edit(group, first, last, &nested, 1, next, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    publish_group_edit(group, first, last, next);
    publish_group_edit(*nested.object, 0, 0, inner);
    out = nested;
    return FVM_OK;
}


/* [GC:] EN: Transfer nested children to the outer group and empty the orphan.
 * RU: Передать детей вложенной группы внешней группе и очистить отсоединённую. */
FVM_Result unnest(FVM_Object &group, size_t first, FVM_Value &out)
{
    FVM_Context *context = group.owner;
    const FVM_Value nested = group_children(group)->elements[first];
    if (!exact(context, nested, NativeGroupElement))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const VectorValue *children = group_children(*nested.object);
    const size_t count = children ? children->elements.size() : 0;
    const FVM_Value *items = children ? children->elements.begin() : 0;
    FVM_Result result = validate_group_children(group, items, count, nested.object);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value next;
    result = stage_group_edit(group, first, first + 1U, items, count, next, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    publish_group_edit(group, first, first + 1U, next);
    content_store(*nested.object, Children, object(0));
    fvm_value_undefined(&out);
    return FVM_OK;
}


/* EN: Append the leaf's counted UTF-16 units with bounds and work accounting.
 * RU: Добавить единицы UTF-16 листа с проверкой границ и учётом работы. */
FVM_Result append_leaf(const FVM_Object &leaf, FVM_ExecutionWorkScope &work,
    fvm_detail::vector<unsigned short> &units)
{
    const FVM_Value raw = content_slot(leaf, Raw);
    if (raw.type == FVM_VALUE_NULL)
    {
        return work.step();
    }
    size_t count = 0;
    FVM_Result result = fvm_value_get_utf16(&raw, 0, 0, &count);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t limit = byte_array_limit(leaf.owner) / sizeof(unsigned short);
    if (units.size() > limit || count > limit - units.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (size_t i = 0; i < count; ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!count)
    {
        return FVM_OK;
    }
    const size_t before = units.size();
    units.resize(before + count);
    size_t written = 0;
    result = fvm_value_get_utf16(&raw, units.begin() + before, count, &written);
    return result == FVM_OK && count != written ? FVM_ERROR : result;
}


/* [GC:] EN: Merge text in order into the selected first leaf; preserve identity,
 * style, mirror and rotation. Detach other leaves only after preparing all data.
 * RU: Слить текст по порядку в первый лист; сохранить идентичность, стиль,
 * диспетчер и поворот. Остальные листья отсоединить после подготовки данных. */
FVM_Result merge(FVM_Object &group, size_t first, size_t last, FVM_Value &out)
{
    FVM_Context *context = group.owner;
    const VectorValue &children = *group_children(group);
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<unsigned short> units;
    for (size_t i = first; i < last; ++i)
    {
        if (!exact(context, children.elements[i], NativeTextElement))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = append_leaf(*children.elements[i].object, work, units);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const FVM_Value retained = children.elements[first];
    fvm_detail::vector<FVM_Value> roots(2);
    FVM_ValueVectorRootScope scope(context, roots);
    FVM_Result result = fvm_value_string_utf16(context, units.empty() ? 0 : units.begin(),
        units.size(), &roots[0]);
    if (result != FVM_OK)
    {
        return result;
    }
    result = stage_group_edit(group, first + 1U, last, 0, 0, roots[1], 0);
    if (result != FVM_OK)
    {
        return result;
    }
    publish_group_edit(group, first + 1U, last, roots[1]);
    content_store(*retained.object, Raw, roots[0]);
    out = retained;
    return FVM_OK;
}


/* [GC:] EN: Split at a UTF-16 boundary, including zero and end. Duplicate the
 * checked style and mirror, leave userData on the original leaf, stage both
 * strings and insert a fresh sibling, then publish atomically.
 * RU: Разделить по границе UTF-16, включая начало и конец. Передать стиль
 * и диспетчер, оставить userData в исходном листе, подготовить обе строки
 * и вставку нового соседа, затем опубликовать атомарно. */
FVM_Result split(FVM_Object &group, size_t first, size_t position, FVM_Value &out)
{
    FVM_Context *context = group.owner;
    const FVM_Value original = group_children(group)->elements[first];
    if (!exact(context, original, NativeTextElement))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<unsigned short> units;
    FVM_Result result = append_leaf(*original.object, work, units);
    if (result != FVM_OK)
    {
        return result;
    }
    if (position > units.size())
    {
        return FVM_NOT_FOUND;
    }
    fvm_detail::vector<FVM_Value> roots(4);
    FVM_ValueVectorRootScope scope(context, roots);
    result = make_group_node(context, content_slot(*original.object, Constructor),
        NativeTextElement, original.object, roots[0]);
    if (result == FVM_OK)
    {
        result = fvm_value_string_utf16(context, position ? units.begin() : 0, position, &roots[1]);
    }
    if (result == FVM_OK)
    {
        const size_t rest = units.size() - position;
        result = fvm_value_string_utf16(context, rest ? units.begin() + position : 0, rest, &roots[2]);
    }
    if (result == FVM_OK)
    {
        result = stage_group_edit(group, first + 1U, first + 1U, &roots[0], 1, roots[3], 0);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    content_store(*roots[0].object, Raw, roots[2]);
    content_store(*original.object, Raw, roots[1]);
    publish_group_edit(group, first + 1U, first + 1U, roots[3]);
    out = roots[0];
    return FVM_OK;
}
}
}


/* [GC:] EN/RU: See content_group.h. / См. content_group.h. */
extern "C" FVM_Result fvm_fte_group_edit(FVM_Context *context, FVM_Object *group,
    FVM_FTEGroupEdit operation, long first, long second, FVM_Value *out)
{
    using namespace fvm_avm2;
    if (!context || !group || !out ||
        !exact(context, fvm_movieclip_storage::object(group), NativeGroupElement))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = group_count(*group);
    if (first < 0 || second < 0 || static_cast<size_t>(first) > size)
    {
        return FVM_NOT_FOUND;
    }
    const size_t start = static_cast<size_t>(first);
    const size_t end = static_cast<size_t>(second);
    if ((operation == FVM_FTE_GROUP_NEST || operation == FVM_FTE_GROUP_MERGE) &&
        (end < start || end > size || (operation == FVM_FTE_GROUP_MERGE && end == start)))
    {
        return FVM_NOT_FOUND;
    }
    if ((operation == FVM_FTE_GROUP_UNNEST || operation == FVM_FTE_GROUP_SPLIT) && start == size)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        switch (operation)
        {
        case FVM_FTE_GROUP_NEST:
            return nest(*group, start, end, *out);
        case FVM_FTE_GROUP_UNNEST:
            return unnest(*group, start, *out);
        case FVM_FTE_GROUP_MERGE:
            return merge(*group, start, end, *out);
        case FVM_FTE_GROUP_SPLIT:
            return split(*group, start, end, *out);
        default:
            return FVM_INVALID_ARGUMENT;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
