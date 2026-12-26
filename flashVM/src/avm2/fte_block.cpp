/* Copyright (c) 2026 bhgv
 * [GC:] EN: Atomic FTE paragraph-root ownership.
 * RU: Атомарное владение корнем абзаца FTE.
 */
#include "fte_line_display.hpp"
#include "fte_config.hpp"
#include "content_element.hpp"
#include "content_storage.hpp"

extern "C" FVM_Result fvm_fte_block_content(FVM_Context *context, FVM_Object *block,
    const FVM_Value *content)
{
    using namespace fvm_avm2;
    using namespace fvm_movieclip_storage;
    if (!context || !block || !content ||
        library_value_id(context, object(block)) != NativeTextBlock ||
        block->indexed.find(LibraryFirst + BlockContent) == block->indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value old = load_slot(block, LibraryFirst + BlockContent);
    FVM_Object *next = 0;
    if (content->type != FVM_VALUE_NULL)
    {
        const GlobalNative id = library_value_id(context, *content);
        if (!content_element_class(id) || id == NativeContentElement)
        {
            return FVM_INVALID_ARGUMENT;
        }
        next = content->object;
        if (content_parent(*next) || (content_slot(*next, Block).type != FVM_VALUE_NULL &&
            content_slot(*next, Block).object != block))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (old.object != next || old.type != content->type)
    {
        // [GC:] EN: All edge cells already exist. No allocation or guest code here.
        // RU: Все ячейки ссылок уже существуют. Здесь нет выделений или гостевого кода.
        if (old.type == FVM_VALUE_OBJECT)
        {
            content_store(*old.object, Block, object(0));
        }
        block->indexed[LibraryFirst + BlockContent] = *content;
        if (next)
        {
            content_store(*next, Block, object(block));
        }
        invalidate_fte_block(block);
    }
    return FVM_OK;
}
