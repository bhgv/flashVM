/* Copyright (c) 2026 bhgv
 * EN: Carry one clipboard operation from the admitted input to the editor owner.
 * RU: Передать одну операцию с буфером от принятого ввода владельцу редактора.
 */

#define CLIPBOARD_READ 1 /* Permission to capture clipboard text during input. */
#define CLIPBOARD_WRITE 2 /* Permission to reserve one asynchronous copy. */


/* EN: Capture clipboard text on the current paste gesture, or return undefined.
 * RU: Снять текст буфера по текущему жесту вставки либо вернуть undefined. */
static FVM_Result read_clipboard(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *owner)
{
    FVM_PairedView *view = owner;
    (void)receiver;
    (void)args;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    if ((view->clipboard_gesture & CLIPBOARD_READ) != 0)
    {
        view->clipboard_gesture = 0;
        view->reference_gesture = 0;
        if (fvm_desktop_window_paste_text(view->window, context, out) != FVM_OK)
        {
            fvm_value_boolean(out, 0);
        }
    }
    return FVM_OK;
}


/* EN: Return a single-use ticket for the editor worker's later reply, or zero.
 * RU: Вернуть одноразовое разрешение для будущего ответа редактора либо ноль. */
static FVM_Result reserve_clipboard_write(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *owner)
{
    FVM_PairedView *view = owner;
    unsigned ticket = 0;
    (void)context;
    (void)receiver;
    (void)args;
    if (count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((view->clipboard_gesture & CLIPBOARD_WRITE) != 0)
    {
        view->clipboard_gesture = 0;
        view->reference_gesture = 0;
        if (++view->clipboard_serial == 0)
        {
            memset(view->clipboard_writes, 0, sizeof(view->clipboard_writes));
            ++view->clipboard_serial;
        }
        ticket = view->clipboard_serial;
        view->clipboard_writes[ticket % PAIRED_CLIPBOARD_WRITES] = ticket;
    }
    fvm_value_number(out, ticket);
    return FVM_OK;
}


/* EN: Redeem a reserved ticket on the SDL owner and return whether the text was copied.
 * RU: Использовать разрешение на владельце SDL и вернуть результат копирования строки. */
static FVM_Result write_clipboard(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *owner)
{
    FVM_PairedView *view = owner;
    unsigned ticket;
    unsigned *issued;
    int copied = 0;
    (void)context;
    (void)receiver;
    if (count != 2 || args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_STRING ||
        !(args[0].number >= 1 && args[0].number <= view->clipboard_serial))
    {
        fvm_value_boolean(out, 0);
        return FVM_OK;
    }
    ticket = (unsigned)args[0].number;
    issued = view->clipboard_writes + ticket % PAIRED_CLIPBOARD_WRITES;
    if (*issued == ticket && (double)ticket == args[0].number)
    {
        *issued = 0;
        if (fvm_value_string_size(args + 1))
        {
            copied = fvm_desktop_window_copy_text(view->window, args[1].string, fvm_value_string_size(args + 1));
        }
    }
    fvm_value_boolean(out, copied);
    return FVM_OK;
}


/* EN: Install clipboard methods on this paired view's input object.
 * RU: Установить методы буфера на объекте ввода этого парного вида. */
static FVM_Result install_clipboard(FVM_Context *context, FVM_Object *input, FVM_PairedView *view)
{
    FVM_Result result = fvm_object_define_method_rooted(context, input, "readClipboard", read_clipboard, view, NULL);
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(context, input, "reserveClipboardWrite", reserve_clipboard_write, view, NULL);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(context, input, "writeClipboard", write_clipboard, view, NULL);
    }
    return result;
}


/* EN: Exchange a copied value while the paired AS3 stage handles a clipboard key. Null
 * requests a paste value (undefined on failure). A string requests a write and returns Boolean.
 * RU: Обменяться копией во время клавиатурной команды в сцене AS3. Null запрашивает
 * текст для вставки (undefined при отказе). Строка запрашивает запись и получает Boolean. */
static FVM_Result editor_clipboard(FVM_Context *context, FVM_Object *receiver, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *owner)
{
    FVM_PairedView *view = owner;
    int reading;
    (void)receiver;
    if (count != 1 || (args[0].type != FVM_VALUE_NULL && args[0].type != FVM_VALUE_STRING))
    {
        return FVM_INVALID_ARGUMENT;
    }
    reading = args[0].type == FVM_VALUE_NULL;
    if (reading)
    {
        fvm_value_undefined(out);
        if (fvm_desktop_window_clipboard_key(view->window, 1) &&
            fvm_desktop_window_paste_text(view->window, context, out) != FVM_OK)
        {
            fvm_value_undefined(out);
        }
    }
    else
    {
        fvm_value_boolean(out, fvm_desktop_window_clipboard_key(view->window, 0) &&
            fvm_desktop_window_copy_text(view->window, args[0].string, fvm_value_string_size(args)));
    }
    return FVM_OK;
}
