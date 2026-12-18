/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep a host composition within its original keyboard focus revision.
 * RU: Сохранять системную композицию в пределах исходной версии фокуса клавиатуры.
 */

namespace
{
/* EN: Block a second input delivery while an AS3 text listener runs.
 * RU: Блокировать повторную доставку ввода во время работы слушателя AS3. */
class TextDispatchScope
{
    FVM_Context &context_; /* Owner for the duration of the commit. */
    TextDispatchScope(const TextDispatchScope &); /* A live scope cannot be copied. */
    TextDispatchScope &operator=(const TextDispatchScope &); /* Nor can it be assigned. */

public:


    /* EN: Mark text input as active. / RU: Отметить активную доставку текста. */
    explicit TextDispatchScope(FVM_Context &context) : context_(context)
    {
        context_.clip_input_dispatching = true;
    }


    /* EN: Restore input delivery on any exit. / RU: Восстановить доставку при выходе. */
    ~TextDispatchScope()
    {
        context_.clip_input_dispatching = false;
    }
};


/* EN: Validate a counted UTF-8 packet before reading or changing the focus state.
 * RU: Проверить пакет UTF-8 до чтения или изменения состояния фокуса. */
bool valid_text_dispatch(FVM_Context *context, const char *bytes, size_t size)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing &&
        !context->clip_input_dispatching && (bytes || !size) && size <= FVM_TEXT_FIELD_MAX_BYTES &&
        (!size || fvm_utf8_validate(bytes, size, 0) == FVM_UTF8_OK);
}


/* [GC:] EN: Deliver cancelable textInput before applying the ordinary editor rules.
 * RU: Доставить отменяемое textInput до применения штатных правил редактирования. */
FVM_Result commit_text(FVM_Context *context, FVM_Object &field, const char *bytes, size_t size)
{
    FVM_Object *target = context->keyboard_focus;
    FVM_ObjectRootScope target_root(context, target), field_root(context, &field);
    const unsigned long revision = context->keyboard_focus_revision;
    FVM_Value value;
    FVM_Result result = fvm_text_owned_bytes(context, bytes, size, value);
    bool allowed = true;
    if (result == FVM_OK)
    {
        result = fvm_avm2::text_input_event(*target, value, allowed);
    }
    FVM_Object *current = 0;
    if (result == FVM_OK && allowed)
    {
        result = focused(context, current);
    }
    return result == FVM_OK && current == &field && revision == context->keyboard_focus_revision ?
        insert(context, &field, bytes, size) : result;
}


/* [GC:] EN: Retain the latest reading after checking focus, without editing the field.
 * RU: Сохранить строку чтения после проверки фокуса, не меняя текст поля. */
FVM_Result update_composition(FVM_Context *context, const char *bytes, size_t size)
{
    FVM_Object *field = 0;
    FVM_Result result = focused(context, field);
    if (result != FVM_OK || !field)
    {
        context->global->properties.erase(CompositionKey);
        return result;
    }
    FVM_Object *pending = 0;
    if (private_object(context->global, CompositionKey.c_str(), pending) != FVM_OK)
    {
        result = fvm_object_create(context, &pending);
    }
    else if (!current_composition(context))
    {
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, pending);
    FVM_Value reading;
    result = fvm_text_owned_bytes(context, bytes, size, reading);
    if (result == FVM_OK)
    {
        pending->indexed[Reading] = reading;
        pending->indexed[FocusRevision] = number(context->keyboard_focus_revision);
        context->global->attributes[CompositionKey] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        context->global->properties[CompositionKey] = object(pending);
    }
    return result;
}


/* [GC:] EN: Consume the pending reading and apply the candidate only to that focus.
 * RU: Изъять строку чтения и применить выбранный вариант только к прежней цели фокуса. */
FVM_Result finish_composition(FVM_Context *context, const char *bytes, size_t size)
{
    FVM_Object *field = 0;
    FVM_Result result = focused(context, field);
    FVM_Object *pending = current_composition(context);
    FVM_ObjectRootScope retained(context, pending);
    context->global->properties.erase(CompositionKey);
    const unsigned long revision = context->keyboard_focus_revision;
    if (result != FVM_OK || !pending || !field || !size)
    {
        return result;
    }
    FVM_ObjectRootScope kept_field(context, field);
    result = fvm_avm2::ime_composition_event(context, pending->indexed[Reading]);
    FVM_Object *current = 0;
    if (result == FVM_OK)
    {
        result = focused(context, current);
    }
    return result == FVM_OK && current == field && revision == context->keyboard_focus_revision ?
        commit_text(context, *field, bytes, size) : result;
}
}


/* [GC:] EN/RU: See flashvm/input.h. / См. flashvm/input.h. */
extern "C" FVM_Result fvm_input_accepts_text(FVM_Context *context, int *enabled)
{
    if (!context || !enabled)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *field = 0;
        const FVM_Result result = focused(context, field);
        if (result == FVM_OK)
        {
            *enabled = field != 0;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/input.h. / См. flashvm/input.h. */
extern "C" FVM_Result fvm_input_dispatch_text(FVM_Context *context, const char *bytes, size_t size)
{
    if (!valid_text_dispatch(context, bytes, size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        TextDispatchScope delivery(*context);
        FVM_Object *field = 0;
        const FVM_Result result = focused(context, field);
        if (result == FVM_OK && field && size)
        {
            context->global->properties.erase(CompositionKey);
            return commit_text(context, *field, bytes, size);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/input.h. / См. flashvm/input.h. */
extern "C" FVM_Result fvm_input_dispatch_composition(FVM_Context *context, unsigned int phase,
                                                      const char *bytes, size_t size)
{
    if (!valid_text_dispatch(context, bytes, size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        TextDispatchScope delivery(*context);
        switch (phase)
        {
        case FVM_TEXT_COMPOSITION_UPDATE:
            return size ? update_composition(context, bytes, size) : FVM_INVALID_ARGUMENT;
        case FVM_TEXT_COMPOSITION_COMMIT:
            return finish_composition(context, bytes, size);
        case FVM_TEXT_COMPOSITION_CANCEL:
            if (size)
            {
                return FVM_INVALID_ARGUMENT;
            }
            context->global->properties.erase(CompositionKey);
            return FVM_OK;
        }
        return FVM_INVALID_ARGUMENT;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
