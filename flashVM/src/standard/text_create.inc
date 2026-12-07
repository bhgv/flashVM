/* Copyright (c) 2026 bhgv
 * EN: Construct device and embedded text fields and load the owner VFS default on demand.
 * RU: Создание текстовых полей и загрузка стандартного шрифта из VFS владельца по запросу.
 */


/* [GC:] EN: Read the default from the context's mounted namespace on the text owner.
 * Register the complete file through the normal font cache and close the descriptor.
 * Return the mount, read or font validation error before creating a field.
 * RU: Прочитать стандартный шрифт из пространства имён context у владельца текста.
 * Зарегистрировать целый файл в штатном кэше и закрыть дескриптор.
 * Вернуть ошибку монтирования, чтения или шрифта до создания поля. */
static FVM_Result load_device_font(FVM_Context *context)
{
#ifndef FVM_HAS_FONTS
    (void)context;
    return FVM_UNSUPPORTED;
#else
    if (context->gc_collecting)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_filesystem_mounted(context, FVM_TEXT_VFS_DEFAULT_FONT))
    {
        return FVM_NOT_FOUND;
    }
    FVM_PortFile *file = 0;
    FVM_Result result = fvm_filesystem_open(context, FVM_TEXT_VFS_DEFAULT_FONT, "r", &file);
    if (result != FVM_OK)
    {
        return result;
    }

    size_t size;
    unsigned char *bytes = 0;
    result = fvm_port_file_size(file, &size);
    if (result == FVM_OK)
    {
        if (!size || size > FVM_TEXT_FONT_MAX_BYTES)
        {
            result = size ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        }
        else
        {
            bytes = static_cast<unsigned char *>(std::malloc(size));
            result = bytes ? FVM_OK : FVM_OUT_OF_MEMORY;
        }
    }
    if (result == FVM_OK)
    {
        size_t used;
        result = fvm_port_file_read(file, bytes, size, &used);
        if (result == FVM_OK && used != size)
        {
            result = FVM_ERROR;
        }
    }
    fvm_port_file_close(file);
    if (result == FVM_OK)
    {
        result = fvm_standard_text_register_font(context, FVM_TEXT_DEVICE_FAMILY, bytes, size, 0);
    }
    std::free(bytes);
    return result;
#endif
}


/* [GC:] EN: Publish a live TextField using the device or private outline slot.
 * RU: Опубликовать живой TextField с системным или встроенным шрифтом. */
static FVM_Result create_field(FVM_Context *c, const char *font_name, const fvm_detail::string *key,
    unsigned int variant, double width, double height, FVM_Object **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    /* [GC:] Учитываем фазу освобождения ресурсов сборщиком. */
    if (!c || !c->standard_text_library || c->destroying || c->gc_releasing ||
        !finite_range(width, 0, FVM_TEXT_FIELD_MAX_EXTENT) || !finite_range(height, 0, FVM_TEXT_FIELD_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!font_name && c->default_font.empty())
    {
        const FVM_Result result = load_device_font(c);
        if (result != FVM_OK)
        {
            return result;
        }
    }

    Field *field = 0;
    try
    {
        field = new Field;
        field->current.font = font_name ? font_name : c->default_font.c_str();
        field->current.source_key = key ? *key : field->current.font;
        field->current.variant = variant;
        field->future = field->current;
        field->width = width;
        field->height = height;
        FontOwner font;
        FVM_Result result = open_font(c, field->current, &font.font);
        if (result != FVM_OK)
        {
            delete field;
            return result;
        }
        FVM_Object *object = 0;
        result = fvm_object_create(c, &object);
        if (result != FVM_OK)
        {
            delete field;
            return result;
        }
        object->resource_kind = TEXT_FIELD;
        object->resource = field;
        object->release_resource = release_field;
        field->owner = object;
        field = 0; /* The GC-owned object now owns all native resources. */
        FVM_Value klass, prototype;
        result = fvm_get_global(c, "TextField", &klass);
        if (result != FVM_OK || klass.type != FVM_VALUE_OBJECT || klass.object->resource_kind != TEXT_FIELD_CLASS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = fvm_object_get(c, klass.object, "prototype", &prototype);
        if (result != FVM_OK || prototype.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        object->prototype = prototype.object;
        const char *names[] = {"text",
                               "multiline",
                               "wordWrap",
                               "_width",
                               "_height",
                               "textColor",
                               "autoSize",
                               "_x",
                               "_y",
                               "length",
                               "textWidth",
                               "textHeight"};
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            result = fvm_object_define_accessor_rooted(c,
                                                       object,
                                                       names[i],
                                                       field_get,
                                                       i < FVM_TEXT_FIELD_WRITABLE_PROPERTIES ? field_set : 0,
                                                       (void *)names[i],
                                                       0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const char *methods[] = {"getTextFormat", "getNewTextFormat", "setTextFormat", "setNewTextFormat"};
        for (size_t i = 0; i < 4; ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = field_method;
            entry.userdata = (void *)methods[i];
            object->methods[methods[i]] = entry;
        }
        FVM_NativeEntry replace;
        replace.callback = replace_text;
        object->methods["replaceText"] = replace;
        FVM_NativeEntry preview;
        preview.callback = field_scalar_count;
        object->methods["getScalarCount"] = preview;
        preview.callback = field_selection_preview;
        object->methods["setSelectionPreview"] = preview;
        preview.callback = field_view_line_capacity;
        object->methods["getViewLineCapacity"] = preview;
        preview.callback = field_caret_x;
        object->methods["getCaretX"] = preview;
        const char *scroll_names[] = {"scroll", "hscroll", "maxscroll", "maxhscroll", "bottomScroll"};
        for (size_t i = 0; i < sizeof(scroll_names) / sizeof(scroll_names[0]); ++i)
        {
            result = fvm_object_define_accessor_rooted(c,
                                                       object,
                                                       scroll_names[i],
                                                       field_get,
                                                       i < FVM_TEXT_FIELD_SCROLL_WRITABLE_COUNT ? field_set : 0,
                                                       (void *)scroll_names[i],
                                                       0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        result = fvm_object_define_accessor_rooted(c, object, "htmlText", field_get, field_set,
            (void *)"htmlText", 0);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value property;
        fvm_value_string(&property, "dynamic");
        object->properties["type"] = property;
        const char *switches[] = {"html", "border", "background"};
        fvm_value_boolean(&property, 0);
        for (size_t i = 0; i < sizeof(switches) / sizeof(switches[0]); ++i)
        {
            object->properties[switches[i]] = property;
        }
        fvm_value_boolean(&property, 1);
        object->properties["selectable"] = property;
        object->properties["_visible"] = property;
        fvm_value_number(&property, 100);
        object->properties["_alpha"] = property;
        fvm_value_number(&property, 0);
        object->properties["maxChars"] = property;
        object->properties["borderColor"] = property;
        fvm_value_number(&property, 0xffffff);
        object->properties["backgroundColor"] = property;
        fvm_value_string(&property, "");
        object->properties["variable"] = property;
        const char *input_policy[] = {"password", "restrict", "embedFonts", "condenseWhite"};
        for (size_t i = 0; i < sizeof(input_policy) / sizeof(input_policy[0]); ++i)
        {
            result = fvm_object_define_accessor_rooted(c, object, input_policy[i], field_get, field_set,
                (void *)input_policy[i], 0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const char *unimplemented[] = {"antiAliasType", "gridFitType",
                                       "sharpness", "thickness", "filters"};
        for (size_t i = 0; i < sizeof(unimplemented) / sizeof(unimplemented[0]); ++i)
        {
            if (!std::strcmp(unimplemented[i], "filters") && fvm_clip_filters_install_textfield(c, object))
            {
                continue;
            }
            result = fvm_object_define_accessor_rooted(c, object, unimplemented[i], unsupported, unsupported, 0, 0);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        FVM_NativeEntry listener;
        listener.callback = fvm_textfield_add_listener;
        object->methods["addListener"] = listener;
        listener.callback = fvm_textfield_remove_listener;
        object->methods["removeListener"] = listener;
        FVM_NativeEntry selection;
        selection.callback = fvm_textfield_replace_selection;
        object->methods["replaceSel"] = selection;
        const char *scene_methods[] = {"removeTextField", "getDepth"};
        for (size_t i = 0; i < sizeof(scene_methods) / sizeof(scene_methods[0]); ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = field_method;
            entry.userdata = (void *)scene_methods[i];
            object->methods[scene_methods[i]] = entry;
        }
        *out = object;
        return FVM_OK;
    }
    catch (...)
    {
        delete field;
        return FVM_OUT_OF_MEMORY;
    }
}
