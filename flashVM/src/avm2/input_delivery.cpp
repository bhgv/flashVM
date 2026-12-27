/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared rooted event preparation and stage access.
 * RU: Общая подготовка удерживаемых событий и доступ к сцене.
 */
#include "input_delivery.hpp"
#include "input_event_fields.hpp"
#include "domain_resource.hpp"
#include "stage.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
/* EN: Retain the state common to both input event classes.
 * RU: Сохранить модификаторы, общие для двух классов событий ввода. */
void input_event_modifiers(FVM_Object &event, const FVM_KeyboardState &keys)
{
    fvm_value_boolean(&event.indexed[InputCtrl], keys.down[FVM_KEY_CONTROL]);
    fvm_value_boolean(&event.indexed[InputShift], keys.down[FVM_KEY_SHIFT]);
    fvm_value_boolean(&event.indexed[InputAlt], keys.down[FVM_KEY_ALT]);
}


/* [GC:] EN: Find the active Stage for input, creating one on demand for an AVM2 document.
 * RU: Найти активный Stage для ввода, при необходимости создать его для документа AVM2. */
FVM_Result find_input_stage(FVM_Context *context, FVM_Object *&stage)
{
    stage = 0;
    FVM_Object *data = 0;
    if (!context->avm2_domains || state(context->swf_root, data) != FVM_OK)
    {
        return FVM_OK;
    }
    return main_stage(context, fvm_avm2_bound_domain(data) != 0, stage);
}


/* [GC:] EN: Capture the dispatch path and create an event only if a listener uses id.
 * The caller roots target and path, and must root event before further allocation.
 * RU: Сохранить путь, создав событие только при наличии слушателя id.
 * Вызывающий удерживает target и path, а до следующего выделения удерживает event. */
FVM_Result prepare_input_event(FVM_Object &target, LoaderEvent id, fvm_detail::vector<FVM_Value> &path,
                   FVM_ExecutionWorkScope &work, FVM_Object *&event, unsigned int flags)
{
    FVM_Value name;
    fvm_value_string(&name, loader_event_name(id));
    const FVM_Result result = capture_event_path(target, path, work);
    if (result != FVM_OK || !event_path_listens(target, name, path))
    {
        return result;
    }
    return new_event(target.owner, name, id, flags, event);
}
}
