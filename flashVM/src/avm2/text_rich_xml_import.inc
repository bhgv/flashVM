/* Copyright (c) 2026 bhgv
 * [GC:] EN: Validate FlashRichText version 1 before replacing any native field content.
 * RU: Проверить FlashRichText версии 1 перед изменением содержимого поля.
 */
namespace
{


/* EN: Match an exact plain element name in the detached document.
 * RU: Сопоставить точное имя элемента во временном документе. */
bool rich_element(FVM_Context *context, FVM_Object *node, const char *name)
{
    FVM_Object *data = fvm_xml::state(context, node);
    return data && fvm_xml::kind(data) == FVM_XML_ELEMENT && core_name(fvm_xml::label(data), name);
}


/* EN: Read an optional native text size or RGB24 color from its counted attribute.
 * RU: Прочитать необязательный размер либо цвет RGB24 из атрибута с длиной. */
FVM_Result rich_integer(FVM_Object &attributes, const char *name, unsigned long limit, unsigned long &out)
{
    FVM_Value value;
    const FVM_Result read = field(&attributes, name, value);
    if (read == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    double measured;
    const FVM_Result result = fvm_value_to_number(attributes.owner, &value, &measured);
    if (result != FVM_OK || !(measured >= 0 && measured <= limit))
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    out = static_cast<unsigned long>(measured);
    return FVM_OK;
}


/* EN: Test the exact Boolean spelling used by FlashRichText.
 * RU: Проверить точное написание логического значения FlashRichText. */
bool rich_true(FVM_Object &attributes, const char *name)
{
    FVM_Value value;
    return field(&attributes, name, value) == FVM_OK && core_name(value, "true");
}


/* [GC:] EN: Convert one parenthesized run into text and the paint fields the native layout consumes.
 * RU: Преобразовать один диапазон в скобках в текст и используемые раскладкой свойства оформления. */
FVM_Result stage_rich_run(FVM_Object &node, fvm_detail::vector<char> &plain,
                         fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    FVM_Context *context = node.owner;
    if (!rich_element(context, &node, "textformat"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *attributes = fvm_xml::edge(&node, "attributes");
    const fvm_xml::Slots &children = fvm_xml::state(context, &node)->indexed;
    if (!attributes || children.size() != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *body = fvm_xml::state(context, children.begin()->second.object);
    if (!body || fvm_xml::kind(body) != FVM_XML_TEXT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value content = fvm_xml::label(body);
    const size_t size = fvm_value_string_size(&content);
    if (size < 2 || content.string[0] != '(' || content.string[size - 1] != ')')
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t first = plain.size();
    const size_t bytes = size - 2;
    if (bytes > FVM_TEXT_FIELD_MAX_BYTES - first)
    {
        return FVM_UNSUPPORTED;
    }
    if (!bytes)
    {
        return FVM_OK;
    }
    FVM_TextHTMLRun run = {first, first + bytes, FVM_TEXT_HTML_DEFAULT_RGB, FVM_TEXT_UNDERLINE_OFF,
        0, fvm_detail::string(), 0};
    FVM_Result result = rich_integer(*attributes, "size", FVM_TEXT_HTML_MAX_SIZE, run.size);
    if (result == FVM_OK)
    {
        result = rich_integer(*attributes, "color", FVM_TEXT_HTML_DEFAULT_RGB - 1, run.rgb);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value name;
    if (field(attributes, "font", name) == FVM_OK)
    {
        const size_t length = fvm_value_string_size(&name);
        if (length > FVM_TEXT_FONT_MAX_NAME || std::memchr(name.string, 0, length))
        {
            return FVM_INVALID_ARGUMENT;
        }
        run.face = fvm_detail::string(name.string, length);
    }
    run.variant = (rich_true(*attributes, "bold") ? FVM_TEXT_FONT_BOLD : 0) |
        (rich_true(*attributes, "italic") ? FVM_TEXT_FONT_ITALIC : 0);
    run.underline = rich_true(*attributes, "underline") ? FVM_TEXT_UNDERLINE_ON : FVM_TEXT_UNDERLINE_OFF;
    plain.resize(run.last);
    std::memcpy(plain.begin() + first, content.string + 1, bytes);
    runs.push_back(run);
    return FVM_OK;
}


/* [GC:] EN: Accept only a FlashRichText version 1 root and stage every paint range together.
 * RU: Принять корень FlashRichText версии 1 и подготовить все диапазоны оформления вместе. */
FVM_Result parse_rich_text(FVM_Context *context, const FVM_Value &source,
    fvm_detail::vector<char> &plain, fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    FVM_Object *doc = 0;
    FVM_Result result = fvm_xml::make_node(context, 0, 0, FVM_XML_DOCUMENT, object(0), &doc);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, doc);
    int status = 0;
    result = fvm_xml::parse_into(context, doc, 0, source, true, status);
    if (result != FVM_OK || status)
    {
        return result != FVM_OK ? result : FVM_INVALID_ARGUMENT;
    }
    const fvm_xml::Slots &children = fvm_xml::state(context, doc)->indexed;
    if (children.size() != 1 || !rich_element(context, children.begin()->second.object, "flashrichtext"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *node = children.begin()->second.object;
    FVM_Value version;
    if (field(fvm_xml::edge(node, "attributes"), "version", version) != FVM_OK || !core_name(version, "1"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_xml::Slots &parts = fvm_xml::state(context, node)->indexed;
    for (fvm_xml::Slots::const_iterator i = parts.begin(); result == FVM_OK && i != parts.end(); ++i)
    {
        result = stage_rich_run(*i->second.object, plain, runs);
    }
    return result;
}


/* [GC:] EN: Apply a fully validated FlashRichText replacement through the normal text transaction.
 * RU: Применить полностью проверенную замену FlashRichText обычной операцией редактирования. */
FVM_Result insert_text_rich_xml(FVM_Object &field, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = field.owner;
    fvm_detail::vector<char> plain;
    fvm_detail::vector<FVM_TextHTMLRun> runs;
    const FVM_Result parsed = args[2].type == FVM_VALUE_STRING ?
        parse_rich_text(context, args[2], plain, runs) : FVM_INVALID_ARGUMENT;
    if (parsed != FVM_OK)
    {
        return parsed == FVM_INVALID_ARGUMENT ?
            raise_error(context, NativeError, "Invalid FlashRichText document.", 2138) : parsed;
    }
    const size_t size = plain.size();
    plain.push_back(0);
    FVM_Value replacement[] = {args[0], args[1], number(0)};
    const FVM_Result converted = fvm_value_string_bytes(replacement + 2, plain.begin(), size);
    return converted == FVM_OK ? fvm_textfield_replace_rich(field, replacement, runs, out) : converted;
}
}
