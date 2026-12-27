/* Copyright (c) 2026 bhgv
 * [GC:] EN: Admit TextBlock configuration and own detached line preparation.
 * RU: Допускать настройки TextBlock и владеть подготовленной независимой строкой.
 */
#ifndef FVM_AVM2_FTE_LINE_PREPARE_HPP
#define FVM_AVM2_FTE_LINE_PREPARE_HPP
#include "fte_line_display.hpp"
#include "fte_config.hpp"
#include "core_members.hpp"
#include "content_storage.hpp"
#include "initializer.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Read a rooted block's private configuration. Return the admitted
 * interword justification mode or -1 for a configuration outside the profile.
 * RU: Прочитать настройки удерживаемого блока. Вернуть допустимый режим
 * межсловного выравнивания либо -1 для настроек вне профиля. */
inline int fte_block_justification(FVM_Object *block)
{
    using namespace fvm_movieclip_storage;
    const FVM_Value justifier = load_slot(block, LibraryFirst + BlockJustifier);
    if (library_value_id(block->owner, justifier) != NativeSpaceJustifier ||
        load_slot(justifier.object, LibraryFirst + 2).boolean ||
        !core_name(load_slot(block, LibraryFirst + BlockRotation), "rotate0") ||
        !core_name(load_slot(block, LibraryFirst + BlockBaseline), "roman") ||
        (load_slot(block, LibraryFirst + BlockBidi).number != 0 &&
            load_slot(block, LibraryFirst + BlockBidi).number != 1) ||
        !load_slot(block, LibraryFirst + BlockScaling).boolean ||
        load_slot(block, LibraryFirst + BlockFont).type != FVM_VALUE_NULL)
    {
        return -1;
    }
    const FVM_Value mode = load_slot(justifier.object, LibraryFirst + 1);
    if (core_name(mode, "unjustified"))
    {
        return FVM_FTE_JUSTIFY_NONE;
    }
    if (core_name(mode, "allButLast"))
    {
        return FVM_FTE_JUSTIFY_NONFINAL;
    }
    if (core_name(mode, "allIncludingLast"))
    {
        return FVM_FTE_JUSTIFY_ALL;
    }
    return -1;
}


/* EN: Own the detached outline on every return. RU: Владеть отдельным контуром при любом выходе. */
struct FTEPreparedLine
{
    FVM_FTELineLayout value; /* Detached snapshot / Независимый снимок. */
    FVM_FTEAtomTable *atoms; /* Detached atom table / Независимая таблица атомов. */


    /* EN: Prepare empty output storage. RU: Подготовить свободный выход. */
    FTEPreparedLine() : value(), atoms(0)
    {
    }


    /* EN: Destroy the owned path on return. RU: Освободить свой контур при выходе. */
    ~FTEPreparedLine()
    {
        fvm_fte_line_layout_dispose(&value);
        fvm_fte_atom_table_destroy(atoms);
    }

private:
    FTEPreparedLine(const FTEPreparedLine &);            /* Unique owner / Единственный владелец. */
    FTEPreparedLine &operator=(const FTEPreparedLine &); /* No copying / Без копирования. */
};

}
#endif
