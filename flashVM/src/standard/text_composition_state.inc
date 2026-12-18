/* Copyright (c) 2026 bhgv
 * [GC:] EN: Identify a reading that belongs to the current native focus.
 * RU: Определять строку чтения, которая принадлежит текущему нативному фокусу.
 */
const fvm_detail::string CompositionKey("_native_text_composition"); /* Pending reading with its focus revision. */

enum CompositionSlot
{
    Reading,       /* Managed UTF-8 preedit string. */
    FocusRevision  /* Keyboard focus revision on the update. */
};


/* [GC:] EN: Borrow the pending reading only while its keyboard focus is current.
 * RU: Заимствовать строку чтения, пока её фокус клавиатуры остаётся текущим. */
FVM_Object *current_composition(FVM_Context *context)
{
    FVM_Object *pending = 0;
    if (private_object(context->global, CompositionKey.c_str(), pending) != FVM_OK)
    {
        return 0;
    }
    const Slots::const_iterator revision = pending->indexed.find(FocusRevision);
    return revision != pending->indexed.end() &&
        revision->second.number == static_cast<double>(context->keyboard_focus_revision) ? pending : 0;
}
