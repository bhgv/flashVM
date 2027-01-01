/* Copyright (c) 2027 bhgv
 * EN: Notify a cached display layer on publication of a geometry or order edit.
 * RU: Уведомлять кэш слоя после публикации геометрии или порядка отрисовки.
 */
#ifndef FVM_MOVIECLIP_POINTER_DIRTY_HPP
#define FVM_MOVIECLIP_POINTER_DIRTY_HPP
#include "../core/runtime.hpp"
#include <cstring>

namespace fvm_pointer
{


/* EN: Invalidate painter order, membership and masks on the owner thread.
 * table is the private child table. No allocation, guest call or wait.
 * RU: Сбросить порядок, состав и маски на потоке владельца. table — закрытая
 * таблица потомков. Без выделения памяти, вызова скрипта и ожидания. */
void structure(FVM_Object &table);


/* EN: Return owner-side counters for a populated layer, for regression tests.
 * RU: Прочитать счётчики заполненного слоя на потоке владельца для тестов. */
bool counters(FVM_Object &table, size_t &builds, size_t &refits);


/* EN: Invalidate the containing layer when the child's role changes.
 * RU: Сбросить слой родителя при изменении назначения потомка. */
void membership(FVM_Object &child);


/* EN: Schedule one changed child for refitting, coalescing repeated writes.
 * RU: Пометить одного изменённого потомка, объединяя повторные записи. */
void geometry(FVM_Object &child);


/* EN: Only these plain fields participate in translation-only admission.
 * RU: В проверке простого переноса участвуют только эти поля объекта. */
inline bool position(const FVM_Object &clip, const fvm_detail::string &key)
{
    if (clip.resource_kind != FVM_RESOURCE_MOVIECLIP || key.size() < 2 || key[0] != '_')
    {
        return false;
    }
    const char axis = key[1];
    return ((axis == 'x' || axis == 'y') &&
            (key.size() == 2 || (key.size() == 7 && !std::memcmp(key.data() + 2, "scale", 5)))) ||
           (key.size() == 9 && !std::memcmp(key.data() + 1, "rotation", 8));
}


/* EN: Ignore identical numeric assignments before committing next.
 * RU: До записи next отсеять повторное присваивание того же числа. */
inline bool different(const FVM_Object &clip, const fvm_detail::string &key, const FVM_Value &next)
{
    if (!position(clip, key))
    {
        return false;
    }
    const FVM_Value *old = clip.properties.get(key);
    return !old || old->type != FVM_VALUE_NUMBER || next.type != FVM_VALUE_NUMBER ||
        old->number != next.number || old->metatable != next.metatable;
}


/* EN: Account for replacements, deletions and new accessors of key.
 * RU: Учесть замену, удаление и новый аксессор поля key. */
inline void property(FVM_Object &clip, const fvm_detail::string &key)
{
    if (position(clip, key))
    {
        geometry(clip);
    }
}
}
#endif
