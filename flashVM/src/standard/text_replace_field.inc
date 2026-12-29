/* Copyright (c) 2026 bhgv
 * EN: Transactional native TextField range replacement.
 * RU: Транзакционная замена диапазона нативного TextField.
 */

/* [GC:] EN: Replace a UTF-16 range and stage its geometry, text and optional formatted insertion together.
 * RU: Заменить диапазон UTF-16, одновременно подготовив раскладку, текст и оформление вставки. */
static FVM_Result replace_field_text(FVM_Context *c, FVM_Object *self, unsigned int n,
    const FVM_Value *args, FVM_Value *out, const fvm_detail::vector<FVM_TextHTMLRun> *insert_runs)
{
    if (!self || self->resource_kind != TEXT_FIELD || !self->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (n != 3 || args[2].type != FVM_VALUE_STRING)
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    Field *field = (Field *)self->resource;
    size_t begin, end, length;
    FVM_Result result = text_range(c, field->text, field->text_size, 2, args, begin, end, length);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Value scalar;
    result = text_scalar_string(c, args[2], FVM_TEXT_FIELD_MAX_BYTES, FVM_UNSUPPORTED, scalar);
    if (result != FVM_OK)
    {
        return result;
    }
    const char *replacement = scalar.string;
    size_t bytes = field->text_size, inserted = fvm_string_size(scalar), count;
    /* Rich insertion spans refer to canonical bytes supplied by the markup adapter. */
    if (insert_runs && inserted != fvm_string_size(args[2]))
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t total = bytes - (end - begin) + inserted;
    if (total > FVM_TEXT_FIELD_MAX_BYTES)
    {
        return FVM_UNSUPPORTED;
    }
    if (begin == end && !inserted)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    try
    {
        fvm_detail::vector<char> joined;
        joined.resize(total + 1);
        std::memcpy(joined.begin(), field->text, begin);
        std::memcpy(joined.begin() + begin, replacement, inserted);
        std::memcpy(joined.begin() + begin + inserted, field->text + end, bytes - end);
        joined[total] = 0;
        if (fvm_utf8_validate(joined.begin(), total, &count) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (count > FVM_TEXT_FIELD_MAX_SCALARS)
        {
            return FVM_UNSUPPORTED;
        }
        /* Preserve the base current format, using the future format for an empty field.
         * The managed HTML edit below handles formatting at the insertion boundary. */
        Style next = length ? field->current : field->future;


        PreparedGeometry geometry(*field);
        result = fvm_text_html_replace(c, self, bytes, begin, end, inserted, geometry.html, insert_runs);
        if (result != FVM_OK)
        {
            return result;
        }
        result = prepare_field_geometry(c, next, joined.begin(), total, geometry);
        if (result != FVM_OK)
        {
            return result;
        }


        GeometryNotification notification(c, self);
        result = notification.prepare(geometry, next, joined.begin(), total);
        if (result != FVM_OK)
        {
            return result;
        }
        char *owned = new (std::nothrow) char[total + 1];
        if (!owned)
        {
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(owned, joined.begin(), total + 1);
        try
        {
            /* [GC:] Register owned bytes and their counted length together; failed insertion leaves
             * caller cleanup active. */
            fvm_context_adopt_string(c, owned, total);
        }
        catch (...)
        {
            delete[] owned;
            return FVM_OUT_OF_MEMORY;
        }
        if (geometry.html)
        {
            FVM_Value value;
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = geometry.html;
            self->properties[FVM_TEXT_HTML_STATE] = value;
        }
        /* All validation/allocation completes before changing the field. Old
         * context-owned text snapshots and aliased replacement strings survive. */
        field->text = owned;
        field->text_size = total;
        field->current.swap(next);
        fvm_value_undefined(out);
        result = notification.commit(geometry);
        return result == FVM_OK ? fvm_textfield_push(c, self) : result;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Apply a plain native replaceText call. / RU: Выполнить нативный replaceText без оформления. */
static FVM_Result replace_text(FVM_Context *context, FVM_Object *field,
    unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    return replace_field_text(context, field, count, args, out, 0);
}
