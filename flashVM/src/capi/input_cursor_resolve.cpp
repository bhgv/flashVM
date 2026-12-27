/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve a presentation cursor against the current AVM2 scene.
 * RU: Выбирать курсор отображения по текущей сцене AVM2.
 */
#include "../core/mouse_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../avm2/graphics.hpp"
#include "../avm2/input_target.hpp"
#include "../avm2/stage.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_button.hpp"
#include "../standard/text_edit.hpp"
#include <new>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;


/* EN: Read a previously published Boolean field without guest accessors.
 * owner is a borrowed live object; missing/non-Boolean fields use fallback.
 * RU: Прочитать сохранённое логическое поле без гостевых аксессоров.
 * owner — заимствованный живой объект; иначе используется fallback. */
bool stored_flag(FVM_Object &owner, const char *name, bool fallback)
{
    FVM_Value value;
    return field(&owner, name, value) == FVM_OK && value.type == FVM_VALUE_BOOLEAN ?
        value.boolean : fallback;
}


/* [GC:] EN: Choose from the rooted hit and its attached ancestors. Text
 * selection wins over button mode. Nearest button-like ancestor controls
 * its hand preference. Charge every visited ancestor to work.
 * RU: Выбрать форму по удерживаемой цели и её предкам на сцене.
 * Выделение текста важнее buttonMode; ближайшая кнопка задаёт useHandCursor.
 * Учесть каждого предка в бюджете work. */
FVM_Result target_kind(FVM_Object &stage, FVM_Object *hit, FVM_ExecutionWorkScope &work,
                       FVM_CursorKind &kind)
{
    FVM_Value hand_name;
    fvm_value_string(&hand_name, "useHandCursor");
    for (unsigned int depth = 0; hit && hit != &stage; hit = parent(hit), ++depth)
    {
        if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Object *text = fvm_movieclip_text_field(hit);
        if (text && (fvm_textfield_is_input(text) || stored_flag(*text, "selectable", true)))
        {
            kind = FVM_CURSOR_IBEAM;
            return FVM_OK;
        }
        if (fvm_movieclip_is_as3_button(hit) ||
            (display_matches(hit, SpriteType) && stored_flag(*hit, "buttonMode", false)))
        {
            const char *key = input_property(hand_name, hit);
            kind = key && input_enabled(hit, key) ? FVM_CURSOR_HAND : FVM_CURSOR_ARROW;
            return FVM_OK;
        }
    }
    kind = FVM_CURSOR_ARROW;
    return FVM_OK;
}
}


/* [GC:] EN/RU: Public contract in flashvm/mouse.h. / Контракт в flashvm/mouse.h. */
extern "C" FVM_Result fvm_input_resolve_cursor(FVM_Context *context, double x, double y,
                                                FVM_CursorKind *out)
{
    if (!fvm_mouse_context_usable(context) || !out ||
        !fvm_mouse_event_valid(FVM_MOUSE_EVENT_MOVE, x, y))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_CursorKind kind = context->cursor_kind;
    if (kind != FVM_CURSOR_AUTO)
    {
        *out = kind;
        return FVM_OK;
    }
    try
    {
        FVM_Object *stage = 0;
        FVM_Result result = fvm_avm2::main_stage(context, false, stage);
        if (result != FVM_OK)
        {
            return result;
        }
        if (stage)
        {
            FVM_ObjectRootScope stage_root(context, stage);
            FVM_ExecutionWorkScope work(context);
            FVM_Object *target = 0;
            result = fvm_avm2::pointer_target(*stage, x, y, work, target);
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_ObjectRootScope target_root(context, target);
            result = target_kind(*stage, target, work, kind);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        *out = kind;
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
