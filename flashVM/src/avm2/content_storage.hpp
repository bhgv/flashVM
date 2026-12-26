/* Copyright (c) 2026 bhgv
 * [GC:] EN: Indexed content slots shared by FTE leaves and groups.
 * RU: Индексные поля содержимого, общие для листьев и групп FTE.
 */
#ifndef FVM_AVM2_CONTENT_STORAGE_HPP
#define FVM_AVM2_CONTENT_STORAGE_HPP
#include "library_values.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{


/* EN: Stable leaf layout; the private child vector is appended for groups.
 * RU: Стабильная схема листа; закрытый вектор детей добавлен для групп. */
enum ContentSlot
{
    Raw,         /* Counted string / Строка с длиной. */
    Format,      /* Optional locked style / Необязательный заблокированный стиль. */
    Mirror,      /* Optional dispatcher / Необязательный диспетчер. */
    Rotation,    /* Unit rotation / Поворот элемента. */
    UserData,    /* Managed payload / Управляемые данные. */
    Parent,      /* Owning group / Владелец-группа. */
    Block,       /* Future text block owner / Будущий владелец-блок. */
    Graphic,     /* Retained display object / Удерживаемый объект сцены. */
    Width,       /* Reserved width / Резервируемая ширина. */
    Height,      /* Reserved height / Резервируемая высота. */
    Constructor, /* Native class identity / Идентичность нативного класса. */
    Children     /* Private typed Vector, never exposed / Закрытый вектор детей. */
};


/* [GC:] EN: Borrow slot from rooted record; absent slot means null.
 * RU: Заимствовать поле удерживаемой записи; отсутствующее поле означает null. */
inline FVM_Value content_slot(const FVM_Object &record, ContentSlot slot)
{
    return load_slot(&record, LibraryFirst + slot);
}


/* [GC:] EN: Borrow the parent of a rooted record, or null.
 * RU: Заимствовать родителя удерживаемой записи или null. */
inline FVM_Object *content_parent(const FVM_Object &record)
{
    return load_object(&record, LibraryFirst + Parent);
}


/* [GC:] EN: Update a pre-existing, rooted slot without creating a new edge cell.
 * RU: Обновить существующее удерживаемое поле без создания новой ячейки. */
inline void content_store(FVM_Object &record, ContentSlot slot, const FVM_Value &value)
{
    record.indexed[LibraryFirst + slot] = value;
}
}
#endif
