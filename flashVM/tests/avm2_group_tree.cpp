/* Copyright (c) 2026 bhgv
 * [GC:] EN: Direct C-entry regression for atomic FTE ownership and UTF-16.
 * RU: Прямая проверка C-входов атомарного владения FTE и UTF-16.
 */
#include "../src/avm2/content_group.hpp"
#include "../src/avm2/content_text.h"
#include "../src/avm2/fte_config.hpp"
#include "../src/core/value_vector_root_scope.hpp"
#include "flashvm/gc.h"
#include <cstdio>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;


/* EN: Compare exact counted UTF-16, not C string termination.
 * RU: Сравнить точные UTF-16 с длиной, а не конец строки C. */
bool same(const FVM_Value &value, const unsigned short *expected, size_t count)
{
    unsigned short units[16];
    size_t written = 0;
    if (count > sizeof(units) / sizeof(*units) ||
        fvm_value_get_utf16(&value, units, sizeof(units) / sizeof(*units), &written) != FVM_OK ||
        written != count)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (units[i] != expected[i])
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Root all constructed values, verify reject/commit/collect semantics.
 * RU: Удержать создаваемые значения, проверить отказ, публикацию и сборку мусора. */
bool checks(FVM_Context *context)
{
    enum Slot
    {
        Group,    /* Root group / Корневая группа. */
        First,    /* First text / Первый текст. */
        Second,   /* Second text / Второй текст. */
        Graphic,  /* Inline marker / Встроенный маркер. */
        Input,    /* Input Vector / Входной вектор. */
        Output,   /* Result / Результат. */
        Nested,   /* Nested group / Подгруппа. */
        BlockOwner, /* Paragraph owner / Владелец абзаца. */
        OtherBlock, /* Rejected second owner / Второй владелец. */
        Slots
    };
    fvm_detail::vector<FVM_Value> values(Slots);
    FVM_ValueVectorRootScope roots(context, values);
    const FVM_Value nil = object(0);
    const unsigned short left[] = {65, 0xD83D, 0};
    const unsigned short right[] = {0xDE00, 66};
    const unsigned short joined[] = {65, 0xD83D, 0, 0xDE00, 66, FVM_FTE_GRAPHIC_ELEMENT};
    for (size_t i = 0; i < Slots; ++i)
    {
        values[i] = nil;
    }
    if (make_group_node(context, nil, NativeGroupElement, 0, values[Group]) != FVM_OK ||
        make_group_node(context, nil, NativeTextElement, 0, values[First]) != FVM_OK ||
        make_group_node(context, nil, NativeTextElement, 0, values[Second]) != FVM_OK ||
        make_group_node(context, nil, NativeGraphicElement, 0, values[Graphic]) != FVM_OK)
    {
        return false;
    }
    FVM_Value raw;
    if (fvm_value_string_utf16(context, left, 3, &raw) != FVM_OK)
    {
        return false;
    }
    content_store(*values[First].object, Raw, raw);
    if (fvm_value_string_utf16(context, right, 2, &raw) != FVM_OK)
    {
        return false;
    }
    content_store(*values[Second].object, Raw, raw);
    const unsigned short marker = FVM_FTE_GRAPHIC_ELEMENT;
    if (fvm_value_string_utf16(context, &marker, 1, &raw) != FVM_OK)
    {
        return false;
    }
    content_store(*values[Graphic].object, Raw, raw);
    FVM_Object *group = values[Group].object;
    if (group_vector(context, &values[First], 3, values[Input]) != FVM_OK ||
        fvm_fte_group_replace(context, group, 0, 0, &values[Input], &values[Output]) != FVM_OK ||
        content_parent(*values[First].object) != group || group_count(*group) != 3 ||
        fvm_fte_group_text(context, group, 0, &values[Output]) != FVM_OK ||
        !same(values[Output], joined, 6) ||
        fvm_fte_group_text(context, group, 1, &values[Output]) != FVM_OK ||
        !same(values[Output], joined, 5))
    {
        return false;
    }
    // EN: A repeated owned element is rejected without changing result or links.
    // RU: Повторное присоединение занятого элемента отклоняется без изменений.
    fvm_value_number(&values[Output], 123);
    if (fvm_fte_group_replace(context, group, 0, 3, &values[Input], &values[Output]) != FVM_INVALID_ARGUMENT ||
        values[Output].number != 123 || group_count(*group) != 3 ||
        fvm_fte_group_at_char(context, group, 6, &values[Output]) != FVM_INVALID_ARGUMENT ||
        values[Output].number != 123)
    {
        return false;
    }
    if (fvm_fte_group_edit(context, group, FVM_FTE_GROUP_NEST, 0, 2, &values[Nested]) != FVM_OK ||
        fvm_fte_group_at_char(context, group, 4, &values[Output]) != FVM_OK ||
        values[Output].object != values[Nested].object ||
        content_parent(*values[First].object) != values[Nested].object ||
        fvm_fte_group_edit(context, group, FVM_FTE_GROUP_UNNEST, 0, 0, &values[Output]) != FVM_OK ||
        content_parent(*values[Nested].object) || group_count(*values[Nested].object))
    {
        return false;
    }
    if (fvm_fte_group_edit(context, group, FVM_FTE_GROUP_MERGE, 0, 2, &values[Output]) != FVM_OK ||
        values[Output].object != values[First].object || content_parent(*values[Second].object) ||
        !same(content_slot(*values[First].object, Raw), joined, 5) ||
        fvm_fte_group_edit(context, group, FVM_FTE_GROUP_SPLIT, 0, 2, &values[Output]) != FVM_OK ||
        !same(content_slot(*values[Output].object, Raw), joined + 2, 3) ||
        !same(content_slot(*values[First].object, Raw), joined, 2))
    {
        return false;
    }
    // [GC:] EN: Index a nested paragraph in UTF-16, then reject a second owner.
    // RU: Индексировать вложенный абзац в UTF-16, затем отклонить второго владельца.
    if (new_library_value(context, NativeTextBlock, values[BlockOwner]) != FVM_OK ||
        new_library_value(context, NativeTextBlock, values[OtherBlock]) != FVM_OK)
    {
        return false;
    }
    values[BlockOwner].object->indexed[LibraryFirst + BlockContent] = nil;
    values[OtherBlock].object->indexed[LibraryFirst + BlockContent] = nil;
    long index = -1;
    FVM_Value owner;
    if (fvm_fte_block_content(context, values[BlockOwner].object, &values[Group]) != FVM_OK ||
        fvm_fte_content_location(context, values[Graphic].object, &owner, &index) != FVM_OK ||
        owner.object != values[BlockOwner].object || index != 5 ||
        fvm_fte_block_content(context, values[OtherBlock].object, &values[Group]) != FVM_INVALID_ARGUMENT ||
        fvm_fte_block_content(context, values[OtherBlock].object, &values[First]) != FVM_INVALID_ARGUMENT)
    {
        return false;
    }
    // [GC:] Keep only the first leaf, and collect parent/siblings as a cyclic graph.
    // RU: Оставить только первый лист; сборщик видит циклический граф родителя/соседей.
    for (size_t i = 0; i < Slots; ++i)
    {
        if (i != First)
        {
            values[i] = nil;
        }
    }
    unsigned long reclaimed = 0;
    if (fvm_gc_collect(context, &reclaimed) != FVM_OK)
    {
        return false;
    }
    group = content_parent(*values[First].object);
    if (!group || fvm_fte_group_text(context, group, 0, &values[Output]) != FVM_OK ||
        !same(values[Output], joined, 6))
    {
        return false;
    }
    if (fvm_fte_content_location(context, values[First].object, &owner, &index) != FVM_OK ||
        owner.type != FVM_VALUE_OBJECT || index != 0 ||
        load_slot(owner.object, LibraryFirst + BlockContent).object != group ||
        fvm_fte_block_content(context, owner.object, &nil) != FVM_OK ||
        fvm_fte_content_location(context, values[First].object, &owner, &index) != FVM_OK ||
        owner.type != FVM_VALUE_NULL || index != -1)
    {
        return false;
    }
    // EN: Work exhaustion cannot publish a partially edited/returned tree.
    // RU: Исчерпание бюджета не публикует частично изменённое дерево.
    context->runtime->config.instruction_limit = 1;
    fvm_value_number(&values[Output], 456);
    const FVM_Result limited = fvm_fte_group_text(context, group, 0, &values[Output]);
    context->runtime->config.instruction_limit = 0;
    return limited == FVM_ERROR && values[Output].number == 456 &&
        fvm_fte_group_replace(context, group, 0, 3, &nil, &values[Output]) == FVM_OK &&
        !content_parent(*values[First].object) && group_count(*group) == 0;
}
}


/* EN: Create one owner-thread context, exercise real managed slots and clean up.
 * RU: Создать контекст потока владельца, проверить реальные поля и очистить. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.instruction_limit = 0;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        fvm_runtime_destroy(runtime);
        return 1;
    }
    const bool passed = checks(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        std::fprintf(stderr, "FTE grouped tree regression failed\n");
    }
    return passed ? 0 : 1;
}
