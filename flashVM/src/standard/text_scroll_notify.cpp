/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver scroll changes after the shared TextField geometry commits.
 * RU: Доставлять изменения прокрутки после фиксации геометрии TextField.
 */
#include "text_listeners.hpp"
#include "movieclip_storage.hpp"
#include "../avm2/graphics.hpp"
#include "../avm2/loader_state.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/stage.h"


/* [GC:] EN: Retain the field using the context's existing work budget.
 * RU: Удержать поле и заимствовать бюджет работы контекста. */
FVM_TextFieldScrollPlan::FVM_TextFieldScrollPlan(FVM_Context *context, FVM_Object *field)
    : context_(context), field_(field), field_root_(context, field), recipient_roots_(context, recipients_),
      enabled_(!context->swf_loaded || context->swf_info.version >= FVM_TEXT_LISTENER_MIN_VERSION),
      work_(context, enabled_), prepared_(false)
{
}


/* [GC:] EN: Snapshot legacy recipients before publishing the offset.
 * RU: Сохранить получателей AVM1 до публикации смещения. */
FVM_Result FVM_TextFieldScrollPlan::prepare()
{
    if (prepared_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (enabled_)
    {
        FVM_Object *array = 0;
        FVM_Result result = fvm_textfield_listener_registry(context_, field_, &array);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (array)
        {
            recipients_.reserve(array->indexed.size());
            for (fvm_detail::map<unsigned long, FVM_Value>::iterator i = array->indexed.begin();
                 i != array->indexed.end();
                 ++i)
            {
                result = work_.step();
                if (result != FVM_OK)
                {
                    return result;
                }
                recipients_.push_back(i->second);
            }
        }
    }
    prepared_ = true;
    return FVM_OK;
}


/* [GC:] EN: Notify legacy receivers and the AS3 wrapper after the offset is committed.
 * RU: Уведомить получателей AVM1 и обёртку AS3 после фиксации смещения. */
FVM_Result FVM_TextFieldScrollPlan::dispatch()
{
    if (!prepared_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    prepared_ = false;
    if (!enabled_)
    {
        return FVM_OK;
    }
    FVM_Value argument;
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = field_;
    FVM_Result result = work_.step();
    if (result == FVM_OK)
    {
        result = fvm_object_call_optional_args(context_, field_, "onScroller", 1, &argument);
    }
    for (size_t i = 0; result == FVM_OK && i < recipients_.size(); ++i)
    {
        result = work_.step();
        if (result == FVM_OK)
        {
            result = fvm_object_call_optional_args(context_, recipients_[i].object, "onScroller", 1, &argument);
        }
    }
    if (result == FVM_OK && context_->swf_is_avm2)
    {
        FVM_Object *owner = 0;
        if (fvm_movieclip_storage::private_object(field_, "_text_owner", owner) == FVM_OK &&
            fvm_avm2::display_role(owner) == fvm_avm2::NativeTextField)
        {
            FVM_ObjectRootScope retained(context_, owner);
            result = fvm_stage_request_update(context_);
            if (result == FVM_OK)
            {
                result = fvm_avm2::dispatch_native_event(*owner, fvm_avm2::TextScroll, work_);
            }
        }
    }
    return result;
}
