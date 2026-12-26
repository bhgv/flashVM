/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read FTE trees without caching text or changing parent links.
 * RU: Читать дерево FTE без кеширования текста и изменения родительских связей.
 */
#include "content_group.hpp"
#include "fte_block.h"
#include <climits>
#include "content_text.h"
#include "content_element.hpp"
#include "core_members.hpp"
#include "font_lookup.h"
#include "host_bindings.hpp"
#include "byte_array.hpp"
#include "../core/execution_work_scope.hpp"


namespace fvm_avm2
{


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
VectorValue *group_children(const FVM_Object &group)
{
    return vector_value(group.owner, content_slot(group, Children));
}


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
size_t group_count(const FVM_Object &group)
{
    const VectorValue *children = group_children(group);
    return children ? children->elements.size() : 0;
}


namespace
{


/* EN: Walk already rooted children iteratively with one cursor per depth.
 * RU: Обход удерживаемых детей без рекурсии, один курсор на уровень. */
struct Cursor
{
    const FVM_Object *node; /* Borrowed tree node / Заимствованный узел. */
    size_t index;           /* Next child / Следующий ребёнок. */
};


/* EN: Add a cursor only within the configured owner allocation bound.
 * RU: Добавить курсор только в пределах лимита памяти владельца. */
FVM_Result descend(FVM_Context *context, fvm_detail::vector<Cursor> &stack,
    const FVM_Object *node)
{
    if (!node || stack.size() >= byte_array_limit(context) / sizeof(Cursor))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const Cursor cursor = {node, 0};
    stack.push_back(cursor);
    return FVM_OK;
}


/* EN: Whether non-default rotation is set on record.
 * RU: Задан ли отличный от исходного поворот записи. */
bool rotated(const FVM_Object &record)
{
    return !core_name(content_slot(record, Rotation), "rotate0");
}


/* EN: Find a rotation anywhere in a rooted subtree, checking budget at each node.
 * RU: Найти поворот в удерживаемом поддереве с учётом бюджета каждого узла. */
FVM_Result subtree_rotation(const FVM_Object &record, FVM_ExecutionWorkScope &work, bool &found)
{
    fvm_detail::vector<Cursor> stack;
    FVM_Result status = descend(record.owner, stack, &record);
    found = false;
    while (status == FVM_OK && !stack.empty())
    {
        Cursor &cursor = stack.back();
        if (!cursor.index)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            if (rotated(*cursor.node))
            {
                found = true;
                return FVM_OK;
            }
        }
        const VectorValue *children = group_children(*cursor.node);
        if (!children || cursor.index == children->elements.size())
        {
            stack.pop_back();
        }
        else
        {
            const FVM_Object *child = children->elements[cursor.index++].object;
            status = descend(record.owner, stack, child);
        }
    }
    return status;
}


/* EN: Collect rooted leaf units or count only. This includes inline markers.
 * Every visited node and code unit is charged; no recursion or guest code.
 * RU: Собрать единицы удерживаемых листьев или только подсчитать, включая
 * маркеры. Учесть каждый узел и единицу, без рекурсии или гостевого кода. */
FVM_Result scan_text(const FVM_Object &record, FVM_ExecutionWorkScope &work,
    fvm_detail::vector<unsigned short> *units, size_t &length)
{
    FVM_Context *context = record.owner;
    fvm_detail::vector<Cursor> stack;
    FVM_Result status = descend(context, stack, &record);
    const size_t limit = byte_array_limit(context) / sizeof(unsigned short);
    length = 0;
    while (status == FVM_OK && !stack.empty())
    {
        Cursor &cursor = stack.back();
        if (!cursor.index)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
        }
        const VectorValue *children = group_children(*cursor.node);
        if (children)
        {
            if (cursor.index == children->elements.size())
            {
                stack.pop_back();
            }
            else
            {
                const FVM_Object *child = children->elements[cursor.index++].object;
                status = descend(context, stack, child);
            }
            continue;
        }
        const FVM_Value raw = content_slot(*cursor.node, Raw);
        size_t count = 0;
        if (raw.type != FVM_VALUE_NULL)
        {
            status = fvm_value_get_utf16(&raw, 0, 0, &count);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (count > limit - length)
        {
            return FVM_OUT_OF_MEMORY;
        }
        for (size_t i = 0; i < count; ++i)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (units && count)
        {
            const size_t old = units->size();
            if (count > limit - old)
            {
                return FVM_OUT_OF_MEMORY;
            }
            units->resize(old + count);
            size_t written = 0;
            status = fvm_value_get_utf16(&raw, units->begin() + old, count, &written);
            if (status != FVM_OK || written != count)
            {
                return status == FVM_OK ? FVM_ERROR : status;
            }
        }
        length += count;
        stack.pop_back();
    }
    return status;
}
}


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
FVM_Result validate_group_children(FVM_Object &group, const FVM_Value *values,
    size_t count, FVM_Object *allowed)
{
    FVM_ExecutionWorkScope work(group.owner);
    bool ancestor_rotated = false;
    for (FVM_Object *node = &group; node; node = content_parent(*node))
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        ancestor_rotated = ancestor_rotated || rotated(*node);
    }
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Value &value = values[i];
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const GlobalNative id = library_value_id(group.owner, value);
        if (!content_element_class(id) || id == NativeContentElement)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object &child = *value.object;
        FVM_Object *parent = content_parent(child);
        if ((parent && parent != allowed) || content_slot(child, Block).type != FVM_VALUE_NULL)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (FVM_Object *node = &group; node; node = content_parent(*node))
        {
            if (node == &child)
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
        }
        for (size_t j = 0; j < i; ++j)
        {
            if (values[j].object == &child)
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (ancestor_rotated)
        {
            bool found = false;
            result = subtree_rotation(child, work, found);
            if (result != FVM_OK || found)
            {
                return found ? FVM_INVALID_ARGUMENT : result;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: See content_group.hpp. / См. content_group.hpp. */
FVM_Result validate_content_rotation(FVM_Object &record, const FVM_Value &rotation)
{
    if (core_name(rotation, "rotate0"))
    {
        return FVM_OK;
    }
    FVM_ExecutionWorkScope work(record.owner);
    for (FVM_Object *node = content_parent(record); node; node = content_parent(*node))
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (rotated(*node))
        {
            return group_error(record.owner, FVM_INVALID_ARGUMENT);
        }
    }
    const VectorValue *children = group_children(record);
    for (size_t i = 0; children && i < children->elements.size(); ++i)
    {
        bool found = false;
        const FVM_Result result = subtree_rotation(*children->elements[i].object, work, found);
        if (result != FVM_OK || found)
        {
            return found ? group_error(record.owner, FVM_INVALID_ARGUMENT) : result;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See content_group.h. / См. content_group.h. */
extern "C" FVM_Result fvm_fte_group_text(FVM_Context *context, FVM_Object *group, int visible, FVM_Value *out)
{
    using namespace fvm_avm2;
    if (!context || !group || !out || (visible != 0 && visible != 1) ||
        library_value_id(context, fvm_movieclip_storage::object(group)) != NativeGroupElement)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        fvm_detail::vector<unsigned short> units;
        size_t length = 0;
        FVM_Result status = scan_text(*group, work, &units, length);
        if (status != FVM_OK)
        {
            return status;
        }
        if (visible)
        {
            size_t kept = 0;
            for (size_t i = 0; i < length; ++i)
            {
                if (units[i] != FVM_FTE_GRAPHIC_ELEMENT)
                {
                    units[kept++] = units[i];
                }
            }
            length = kept;
        }
        FVM_Value result;
        status = fvm_value_string_utf16(context, length ? units.begin() : 0, length, &result);
        if (status == FVM_OK)
        {
            *out = result;
        }
        return status;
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


/* [GC:] EN/RU: See content_group.h. / См. content_group.h. */
extern "C" FVM_Result fvm_fte_group_at_char(FVM_Context *context, FVM_Object *group, long index, FVM_Value *out)
{
    using namespace fvm_avm2;
    if (!context || !group || !out || index < 0 ||
        library_value_id(context, fvm_movieclip_storage::object(group)) != NativeGroupElement)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        const VectorValue *children = group_children(*group);
        size_t target = static_cast<size_t>(index);
        for (size_t i = 0; children && i < children->elements.size(); ++i)
        {
            size_t length = 0;
            const FVM_Result status = scan_text(*children->elements[i].object, work, 0, length);
            if (status != FVM_OK)
            {
                return status;
            }
            if (target < length)
            {
                *out = children->elements[i];
                return FVM_OK;
            }
            target -= length;
        }
        return FVM_INVALID_ARGUMENT;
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

/* [GC:] EN/RU: See fte_block.h. / См. fte_block.h. */
extern "C" FVM_Result fvm_fte_content_location(FVM_Context *context, FVM_Object *node,
    FVM_Value *block, long *index)
{
    using namespace fvm_avm2;
    if (!context || !node || !block || !index ||
        !content_element_class(library_value_id(context, fvm_movieclip_storage::object(node))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(context);
        const FVM_Object *root = node;
        while (content_parent(*root))
        {
            FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            root = content_parent(*root);
        }
        const FVM_Value owner = content_slot(*root, Block);
        if (owner.type == FVM_VALUE_NULL)
        {
            *block = owner;
            *index = -1;
            return FVM_OK;
        }
        size_t offset = 0;
        for (const FVM_Object *child = node; child != root; )
        {
            const FVM_Object *parent = content_parent(*child);
            const VectorValue *siblings = group_children(*parent);
            size_t i = 0;
            for (; siblings && i < siblings->elements.size(); ++i)
            {
                if (siblings->elements[i].object == child)
                {
                    break;
                }
                size_t length = 0;
                const FVM_Result status = scan_text(*siblings->elements[i].object, work, 0, length);
                if (status != FVM_OK)
                {
                    return status;
                }
                if (length > static_cast<size_t>(INT_MAX) - offset)
                {
                    return FVM_ERROR;
                }
                offset += length;
            }
            if (!siblings || i == siblings->elements.size())
            {
                return FVM_ERROR;
            }
            child = parent;
        }
        *block = owner;
        *index = static_cast<long>(offset);
        return FVM_OK;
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
