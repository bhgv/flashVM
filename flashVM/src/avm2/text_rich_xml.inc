/* Copyright (c) 2026 bhgv
 * [GC:] EN: Export an AS3 text range as counted FlashRichText markup.
 * RU: Экспортировать диапазон текста AS3 как разметку FlashRichText с заданной длиной.
 */
namespace
{


/* EN: Match FlashRichText attribute order and defaults for an empty TextFormat field.
 * RU: Сохранить порядок атрибутов FlashRichText и значения пустых полей TextFormat. */
struct RichAttribute
{
    const char *name;     /* Attribute name and native TextFormat property. */
    const char *fallback; /* Serialized default when the field is null. */
};

const RichAttribute RichAttributes[] = {
    {"font", "Times"}, {"size", "12"}, {"color", "0"}, {"bold", "false"}, {"italic", "false"},
    {"underline", "false"}, {"url", ""}, {"target", ""}, {"align", "left"}, {"leftMargin", "0"},
    {"rightMargin", "0"}, {"indent", "0"}, {"leading", "0"}, {"blockIndent", "0"},
    {"kerning", "false"}, {"letterSpacing", "0"}, {"display", "block"}
};


/* EN: Bound markup assembly independently of the size of one input string.
 * RU: Ограничить размер сборки разметки независимо от длины отдельной строки. */
class RichMarkup
{
    fvm_detail::vector<char> bytes_; /* Encoded output, including any embedded UTF-8 bytes. */
    size_t limit_;                 /* Output memory budget, in bytes. */

  public:


    /* EN: Assign the release profile's output budget. / RU: Назначить предел памяти вывода профиля. */
    explicit RichMarkup(size_t limit) : limit_(limit) {}


    /* EN: Append counted bytes or report that the output would exceed the budget.
     * RU: Добавить байты заданной длины либо сообщить о превышении предела. */
    bool append(const char *text, size_t count)
    {
        const size_t start = bytes_.size();
        if (count > limit_ - start)
        {
            return false;
        }
        if (count)
        {
            bytes_.resize(start + count);
            std::memcpy(bytes_.begin() + start, text, count);
        }
        return true;
    }


    /* EN: Append a NUL-terminated markup literal. / RU: Добавить литерал разметки с завершающим NUL. */
    bool literal(const char *text)
    {
        return append(text, std::strlen(text));
    }


    /* EN: Escape markup delimiters while keeping UTF-8 and paragraph boundaries counted.
     * RU: Экранировать разделители разметки, сохраняя UTF-8 и границы абзацев. */
    bool escape(const FVM_Value &text, bool attribute)
    {
        size_t start = 0;
        const size_t length = fvm_value_string_size(&text);
        for (size_t i = 0; i < length; ++i)
        {
            const char ch = text.string[i];
            const char *entity = ch == '&' ? "&amp;" : ch == '<' ? "&lt;" : ch == '>' ? "&gt;" :
                ch == '"' && attribute ? "&quot;" : ch == '\r' && !attribute ? "\n" : 0;
            if (entity)
            {
                if (!append(text.string + start, i - start) || !literal(entity))
                {
                    return false;
                }
                if (!attribute && ch == '\r' && i + 1 < length && text.string[i + 1] == '\n')
                {
                    ++i;
                }
                start = i + 1;
            }
        }
        return append(text.string + start, length - start);
    }


    /* [GC:] EN: Return independent VM-owned markup. / RU: Вернуть независимую строку VM. */
    FVM_Result publish(FVM_Context *context, FVM_Value &out)
    {
        return fvm_text_owned_bytes(context, bytes_.begin(), bytes_.size(), out);
    }
};


/* [GC:] EN: Append the effective style and source slice of a rooted TextRun entry.
 * RU: Добавить действующий стиль и часть исходного текста удерживаемой записи TextRun. */
FVM_Result append_rich_run(FVM_Object &run, const fvm_detail::vector<unsigned short> &units, RichMarkup &markup)
{
    FVM_Value first, last, format, name;
    fvm_value_string(&name, "beginIndex");
    FVM_Result result = read_record(run.owner, object(&run), name, first);
    fvm_value_string(&name, "endIndex");
    if (result == FVM_OK)
    {
        result = read_record(run.owner, object(&run), name, last);
    }
    fvm_value_string(&name, "textFormat");
    if (result == FVM_OK)
    {
        result = read_record(run.owner, object(&run), name, format);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!markup.literal("\n  <textformat"))
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (size_t i = 0; i < sizeof(RichAttributes) / sizeof(*RichAttributes); ++i)
    {
        const RichAttribute &attribute = RichAttributes[i];
        FVM_Value value, text;
        result = fvm_object_get(run.owner, format.object, attribute.name, &value);
        if (result == FVM_NOT_FOUND || (result == FVM_OK &&
            (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)))
        {
            result = fvm_value_string(&text, attribute.fallback);
        }
        else if (result == FVM_OK)
        {
            result = fvm_value_to_string(run.owner, &value, &text);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!markup.literal(" ") || !markup.literal(attribute.name) || !markup.literal("=\"") ||
            !markup.escape(text, true) || !markup.literal("\""))
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    const size_t offset = static_cast<size_t>(first.number);
    const size_t end = static_cast<size_t>(last.number);
    if (offset > end || end > units.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value slice;
    result = fvm_value_string_utf16(run.owner, units.begin() + offset, end - offset, &slice);
    if (result != FVM_OK)
    {
        return result;
    }
    return markup.literal(">(") && markup.escape(slice, false) && markup.literal(")</textformat>") ?
        FVM_OK : FVM_OUT_OF_MEMORY;
}


/* [GC:] EN: Export one snapshot in FlashRichText version 1 without mutating its field.
 * RU: Экспортировать снимок в FlashRichText версии 1 без изменения поля. */
FVM_Result text_rich_xml(FVM_Object &field, size_t count, const FVM_Value *args, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Value runs;
    FVM_Result result = text_runs(field, count, args, work, runs);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(field.owner, runs.object);
    const Slots &entries = runs.object->indexed;
    const unsigned long configured = field.owner->runtime->config.memory_limit_bytes;
    RichMarkup markup(configured ? configured : FVM_SWF_DEFAULT_LIMIT);
    if (!markup.literal("<flashrichtext version=\"1\""))
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (entries.empty())
    {
        return markup.literal("/>") ? markup.publish(field.owner, out) : FVM_OUT_OF_MEMORY;
    }
    FVM_Value source;
    result = fvm_object_get(field.owner, &field, "text", &source);
    size_t length = 0;
    if (result == FVM_OK)
    {
        result = fvm_value_get_utf16(&source, 0, 0, &length);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_detail::vector<unsigned short> units(length);
    result = fvm_value_get_utf16(&source, units.begin(), length, &length);
    if (!markup.literal(">"))
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (Slots::const_iterator i = entries.begin(); result == FVM_OK && i != entries.end(); ++i)
    {
        result = append_rich_run(*i->second.object, units, markup);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    return markup.literal("\n</flashrichtext>") ? markup.publish(field.owner, out) : FVM_OUT_OF_MEMORY;
}
}
