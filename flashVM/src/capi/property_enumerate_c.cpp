/* FlashVM: C embedding API: property enumerate.
 * File: src/capi/property_enumerate_c.cpp.
 */

#include "../core/runtime.hpp"
#include "../core/styxrpc_view_hooks.h"
#include "flashvm/metamethod.h"
#include "../core/native_call_guard.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/array_member_order.hpp"
#include "flashvm/property.h"
#include "property_enumerate_constants.h"
#include "flashvm/table.h"
#include <cstdio>
#include <new>

namespace
{


/* Add the current value. */
void add(FVM_Object *object,
         const fvm_detail::string &name,
         fvm_detail::map<fvm_detail::string, bool> &seen,
         fvm_detail::vector<fvm_detail::string> &keys)
{
    if (seen.find(name) != seen.end())
    {
        return;
    }
    /* Nonenumerable own properties still hide inherited names. */
    seen[name] = true;
    fvm_detail::map<fvm_detail::string, unsigned int>::iterator flag = object->attributes.find(name);
    if (flag == object->attributes.end() || !(flag->second & FVM_PROPERTY_DONT_ENUM))
    {
        keys.push_back(name);
    }
    if (seen.size() > FVM_PROPERTY_ENUMERATE_MAX_NAMES)
    {
        throw std::bad_alloc();
    }
}


/* EN: Preserve registration order across the two native member tables of object.
 * Built-in entries that cannot be deleted are registered in the same attributes
 * map, which retains insertion order independently of whether a member is callable.
 * RU: Сохранить порядок установки двух таблиц нативных членов object.
 * Встроенные неудаляемые члены проходят через общую таблицу атрибутов,
 * которая удерживает порядок добавления методов и свойств. */
void add_native_members(FVM_Object *object,
                        fvm_detail::map<fvm_detail::string, bool> &seen,
                        fvm_detail::vector<fvm_detail::string> &keys)
{
    typedef fvm_detail::map<fvm_detail::string, unsigned int> Attributes;
    for (Attributes::const_iterator i = object->attributes.begin(); i != object->attributes.end(); ++i)
    {
        if ((i->second & FVM_PROPERTY_DONT_DELETE) &&
            (object->methods.find(i->first) != object->methods.end() ||
             object->accessors.find(i->first) != object->accessors.end()))
        {
            add(object, i->first, seen, keys);
        }
    }
}


/* EN: Convert one stored index to its decimal property name before adding it.
 * RU: Преобразовать сохранённый индекс в десятичное имя перед добавлением. */
void add_index(FVM_Object *object,
               unsigned long index,
               fvm_detail::map<fvm_detail::string, bool> &seen,
               fvm_detail::vector<fvm_detail::string> &keys)
{
    char name[FVM_PROPERTY_ENUMERATE_INDEX_BYTES];
    std::sprintf(name, "%lu", index);
    add(object, fvm_detail::string(name), seen, keys);
}


/* EN: Visit own Array keys across storage types, in ascending insertion order.
 * RU: Обойти собственные ключи Array в порядке вставки с учётом всех таблиц. */
void add_array_members(FVM_Object *array,
                       fvm_detail::map<fvm_detail::string, bool> &seen,
                       fvm_detail::vector<fvm_detail::string> &keys)
{
    if (array->indexed.size() + array->properties.size() + array->methods.size() + array->accessors.size() >
        FVM_PROPERTY_ENUMERATE_MAX_NAMES)
    {
        throw std::bad_alloc();
    }
    fvm_detail::vector<FVM_ArrayMemberOrder> ordered;
    fvm_array_sorted_members(array, ordered);
    for (size_t i = 0; i < ordered.size(); ++i)
    {
        if (ordered[i].name)
        {
            add(array, *ordered[i].name, seen, keys);
        }
        else
        {
            add_index(array, ordered[i].index, seen, keys);
        }
    }
}


/* [GC:] EN: Snapshot enumerable keys for object on the owning context c.
 * Skip shadowed prototypes; script_order returns inherited keys first, in
 * reverse insertion order across Array own properties. Set out only on
 * success. The snapshot owns copies of the keys.
 * RU: Снять снимок перечислимых имён object в контексте-владельце c.
 * Скрытые имена прототипов пропускаются. При script_order сначала идут
 * прототипы, а собственные ключи Array идут в обратном порядке вставки.
 * Записать out при успехе. Снимок владеет копиями имён. */
FVM_Result enumerate(FVM_Context *c, FVM_Object *object, bool include_prototypes, bool script_order, FVM_Object **out,
                     bool named_only = false, FVM_ExecutionWorkScope *budget = 0)
{
    if (!out)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    *out = 0;
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || !object || object->owner != c)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    if (object->resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW)
    {
        FVM_Value view, keys;
        fvm_value_undefined(&view);
        view.type = FVM_VALUE_OBJECT;
        view.object = object;
        FVM_Result status = fvm_value_meta_invoke(c, &view, FVM_STYXRPC_VIEW_ENUMERATE, 0, NULL, &keys);
        if (status == FVM_OK)
        {
            if (keys.type != FVM_VALUE_OBJECT)
            {
                return FVM_ERROR;
            }
            *out = keys.object;
        }
        return status;
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    {


        /* [GC:] Защищаем время выполнения нативного обработчика от повторного входа в сборщик. */
        FVM_NativeCallGuard snapshot(c);
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_detail::map<fvm_detail::string, bool> seen;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        fvm_detail::vector<fvm_detail::string> keys;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        unsigned int depth = 0;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_Object *cursor = object;
        /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
        while (cursor && depth++ < FVM_PROTOTYPE_MAX_DEPTH)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            if (budget)
            {
                const size_t count = cursor->properties.size() + (named_only ? 0 :
                    cursor->indexed.size() + cursor->methods.size() + cursor->accessors.size());
                if (count > FVM_PROPERTY_ENUMERATE_MAX_NAMES)
                {
                    return FVM_OUT_OF_MEMORY;
                }
                for (size_t i = 0; i < count; ++i)
                {
                    const FVM_Result status = budget->step();
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                }
            }
            if (script_order && cursor->resource_kind == FVM_RESOURCE_ARRAY && !fvm_array_grouped_members(cursor))
            {
                add_array_members(cursor, seen, keys);
                cursor = include_prototypes ? cursor->prototype : 0;
                continue;
            }
            if (!named_only)
            {
                for (fvm_detail::map<unsigned long, FVM_Value>::iterator i = cursor->indexed.begin();
                     /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                     i != cursor->indexed.end();
                     ++i)
                /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
                { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    add_index(cursor, i->first, seen, keys);
                    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
                }
            }
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            for (fvm_detail::map<fvm_detail::string, FVM_Value>::iterator i =
                     /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов.
                      */
                 cursor->properties.begin();
                 /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                 i != cursor->properties.end();
                 ++i)
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                add(cursor, i->first, seen, keys);
            }
            if (named_only)
            {
                cursor = 0;
                continue;
            }
            if (script_order && !cursor->methods.empty() && !cursor->accessors.empty())
            {
                add_native_members(cursor, seen, keys);
            }
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator i =
                     /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов.
                      */
                 cursor->methods.begin();
                 /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                 i != cursor->methods.end();
                 ++i)
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                add(cursor, i->first, seen, keys);
            }
            /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
            for (fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator i =
                     /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов.
                      */
                 cursor->accessors.begin();
                 /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                 i != cursor->accessors.end();
                 ++i)
            { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                add(cursor, i->first, seen, keys);
            }
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            cursor = include_prototypes ? cursor->prototype : 0;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (cursor)
        { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
            return FVM_ERROR;
        }
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_Object *result = 0;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        FVM_Result r = fvm_array_create_like(c, 0, (unsigned long)keys.size(), &result, c->swf_loaded);
        /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
        if (r != FVM_OK)
        { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
            return r;
        }
        /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
        for (size_t i = 0; i < keys.size(); ++i)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            FVM_Value value;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            const fvm_detail::string &key = keys[script_order ? keys.size() - 1 - i : i];
            fvm_value_string_bytes(&value, key.data(), key.size());
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            /* Loaded key snapshots define own slots without inherited index setters. */
            r = c->swf_loaded ? fvm_array_store_own(c, result, (unsigned long)i, value)
                              : fvm_table_set_index(c, result, (unsigned long)i, &value);
            /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
            if (r != FVM_OK)
            { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
                return r;
            }
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        *out = result;
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OK;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (const std::bad_alloc &)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}
} // namespace


/* [GC:] EN: See flashvm/property.h. / RU: См. flashvm/property.h. */
extern "C" FVM_Result fvm_object_enumerate(FVM_Context *c, FVM_Object *object, int include_prototypes, FVM_Object **out)
{
    return enumerate(c, object, include_prototypes != 0, false, out);
}


/* [GC:] EN/RU: See the AVM1 enumeration handler. / См. обработчик перечисления AVM1. */
FVM_Result fvm_avm1_enumerate_object(FVM_Context *c, FVM_Object *object, FVM_Object **out)
{
    return enumerate(c, object, true, c && c->swf_loaded, out);
}


/* [GC:] EN: Snapshot only own public keys for AVM2, charging materialized native entries.
 * RU: Снять снимок только собственных публичных ключей AVM2 с учётом бюджета обхода. */
FVM_Result fvm_avm2_enumerate_own(FVM_Context *c, FVM_Object *object, bool dynamic_storage,
    FVM_ExecutionWorkScope &budget, FVM_Object **out)
{
    return enumerate(c, object, false, false, out, dynamic_storage, &budget);
}
