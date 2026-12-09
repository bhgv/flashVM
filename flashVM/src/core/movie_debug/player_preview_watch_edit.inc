/* Copyright (c) 2026 bhgv
 * EN: Apply an existing Watch field's scalar replacement in the paused movie owner.
 * RU: Менять скалярное значение существующего поля Watch у остановленного владельца.
 */


/* [GC:] EN: Resolve only a materialized activation or a rooted stop-local object.
 * RU: Разрешать только существующую активацию или удержанный объект остановки. */
FVM_Object *editable_parent(FVM_Context *context, FVM_DebugWatchIndex &index, const MovieValueEdit &edit)
{
    if (edit.kind == 'o')
    {
        return edit.parent && edit.parent <= index.count ? index.objects[edit.parent - 1] : 0;
    }
    FVM_CrashActivation *frame = context->crash.active;
    for (unsigned long depth = 0; frame && depth < edit.parent; ++depth)
    {
        frame = frame->previous;
    }
    return frame ? frame->activation : 0;
}


/* EN: Find an existing data cell, preserving readonly attributes and rejecting ambiguous labels.
 * RU: Найти существующее поле данных, соблюдая атрибуты и отклоняя неоднозначные подписи. */
FVM_Value *editable_cell(FVM_Context *context, FVM_Object *parent, const MovieValueEdit &edit)
{
    if (!parent || parent->owner != context ||
        (edit.kind == 'f' && (!std::strcmp(edit.name, "target") || !std::strcmp(edit.name, "$return") ||
                              !std::strncmp(edit.name, "arg[", 4))))
    {
        return 0;
    }
    typedef fvm_detail::map<fvm_detail::string, FVM_Value> Named;
    typedef fvm_detail::map<unsigned long, FVM_Value> Indexed;
    fvm_detail::string name(edit.name, edit.name_size);
    if (name == "__proto__" || name == "length" || parent->accessors.find(name) != parent->accessors.end())
    {
        return 0;
    }
    unsigned int flags = 0;
    if (fvm_object_property_flags_bytes(context, parent, name.data(), name.size(), &flags) != FVM_OK ||
        (flags & FVM_PROPERTY_READ_ONLY))
    {
        return 0;
    }
    Named::iterator named = parent->properties.find(name);
    Indexed::iterator indexed = parent->indexed.end();
    if (edit.kind == 'o' && edit.name[0] == '[' && edit.name[1] >= '0' && edit.name[1] <= '9')
    {
        char *end = 0;
        const unsigned long key = std::strtoul(edit.name + 1, &end, 10);
        if (end == edit.name + edit.name_size - 1 && *end == ']' && key <= 4294967294UL)
        {
            indexed = parent->indexed.find(key);
            if (indexed != parent->indexed.end() &&
                (fvm_object_property_flags_bytes(context, parent, edit.name + 1, end - edit.name - 1, &flags) != FVM_OK ||
                 (flags & FVM_PROPERTY_READ_ONLY)))
            {
                return 0;
            }
        }
    }
    if (named != parent->properties.end())
    {
        return indexed == parent->indexed.end() ? &named->second : 0;
    }
    return indexed != parent->indexed.end() ? &indexed->second : 0;
}


/* [GC:] EN: Parse a scalar of the existing type and replace the same stored cell.
 * RU: Прочитать скаляр существующего типа и заменить значение в том же поле. */
bool apply_value_edit(FVM_Context *context, FVM_DebugWatchIndex &index, const MovieValueEdit &edit)
{
    try
    {
        FVM_Value *cell = editable_cell(context, editable_parent(context, index, edit), edit);
        if (!cell)
        {
            return false;
        }
        FVM_Value replacement = *cell;
        switch (cell->type)
        {
        case FVM_VALUE_NUMBER:
        {
            char *end = 0;
            const double value = std::strtod(edit.value, &end);
            if (end == edit.value || end != edit.value + edit.value_size ||
                !(value >= -DBL_MAX && value <= DBL_MAX))
            {
                return false;
            }
            replacement.number = value;
            break;
        }
        case FVM_VALUE_BOOLEAN:
            if (std::strcmp(edit.value, "true") && std::strcmp(edit.value, "false"))
            {
                return false;
            }
            replacement.boolean = !std::strcmp(edit.value, "true");
            break;
        case FVM_VALUE_STRING:
            if (fvm_native_result(context, fvm_value_string_bytes(&replacement, edit.value, edit.value_size),
                                  &replacement) != FVM_OK)
            {
                return false;
            }
            break;
        default:
            return false;
        }
        *cell = replacement;
        return true;
    }
    catch (...)
    {
        return false;
    }
}
