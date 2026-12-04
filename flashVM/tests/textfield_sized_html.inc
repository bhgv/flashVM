/* Copyright (c) 2026 bhgv
 * EN: Check mixed HTML font sizes through metrics, editing and graph transport.
 * RU: Проверить размеры шрифтов HTML по метрикам, правкам и переносу графа.
 */


/* EN: Set raw HTML through the script property. / RU: Задать HTML через свойство скрипта. */
static void put_sized_html(FVM_Context *context, FVM_Object *field, const char *html)
{
    FVM_Value value;
    fvm_value_string(&value, html);
    check_paint(fvm_object_set(context, field, "htmlText", &value) == FVM_OK, "assign sized HTML");
}


/* EN: Read size at a UTF-16 position, or null for mixed whole-field sizes.
 * RU: Прочитать размер в позиции UTF-16 либо null для смешанных размеров всего поля. */
static void expect_size(FVM_Context *context, FVM_Object *field, int index, double size)
{
    FVM_Value arg, format, actual;
    fvm_value_number(&arg, index);
    check_paint(fvm_object_call(context, field, "getTextFormat", index < 0 ? 0 : 1, &arg, &format) == FVM_OK &&
        format.type == FVM_VALUE_OBJECT && fvm_object_get(context, format.object, "size", &actual) == FVM_OK &&
        (size ? actual.type == FVM_VALUE_NUMBER && actual.number == size : actual.type == FVM_VALUE_NULL),
        "read the effective size of a plain-text range");
}


/* EN: Read bounds of the shaped field path, retaining no snapshots.
 * RU: Прочитать границы контура раскладки, не удерживая снимок. */
static FVM_PathBounds sized_html_bounds(FVM_Context *context, FVM_Object *field)
{
    FVM_Path *path = 0;
    FVM_PathBounds bounds;
    check_paint(fvm_textfield_path(context, field, &path) == FVM_OK && fvm_path_count(path) != 0 &&
        fvm_path_bounds(path, &bounds) == FVM_OK, "export the positioned outlines");
    fvm_path_destroy(path);
    return bounds;
}


/* EN: Check joined sizes against independently shaped glyph metrics and a restored graph.
 * RU: Сверить общую строку с отдельными метриками глифов и восстановленным графом. */
static void verify_sized_html(FVM_Context *source, FVM_Context *receiver)
{
    FVM_Object *field = 0;
    check_paint(fvm_textfield_create(source, 0, 100, 100, &field) == FVM_OK && fvm_gc_pin(source, field) == FVM_OK,
        "create the size fixture field");
    put_sized_html(source, field, "A");
    const double small = counted_metric(source, field, "textWidth");
    put_sized_html(source, field, "<font size='24'>A</font>");
    const double medium = counted_metric(source, field, "textWidth");
    put_sized_html(source, field, "<font size='36'>A</font>");
    const double large = counted_metric(source, field, "textWidth");
    const double height = counted_metric(source, field, "textHeight");
    const FVM_PathBounds large_bounds = sized_html_bounds(source, field);
    check_paint(small < medium && medium < large, "distinct sizes shape distinct advances");

    put_sized_html(source, field, "A<font size='24'>A<font size='36' color='#336600'>A</font>A</font>A");
    const double width = small * 2 + medium * 2 + large;
    const FVM_PathBounds joined = sized_html_bounds(source, field);
    check_paint(counted_metric(source, field, "textWidth") == width &&
        counted_metric(source, field, "textHeight") == height && joined.y_min == large_bounds.y_min &&
        joined.y_max == large_bounds.y_max && joined.x_max > large_bounds.x_max, "join runs on a shared baseline");
    expect_size(source, field, -1, 0);
    expect_size(source, field, 0, 12);
    expect_size(source, field, 1, 24);
    expect_size(source, field, 2, 36);
    expect_size(source, field, 3, 24);
    expect_size(source, field, 4, 12);

    FVM_Value value, out, args[3];
    fvm_value_boolean(&value, 1);
    check_paint(fvm_object_set(source, field, "multiline", &value) == FVM_OK, "enable multiple hard lines");
    put_sized_html(source, field, "A");
    const double small_height = counted_metric(source, field, "textHeight");
    put_sized_html(source, field, "<font size='24'>A</font><br><br><font size='36' color='#336600'>A</font>");
    const FVM_PathBounds stacked = sized_html_bounds(source, field);
    check_paint(counted_metric(source, field, "textWidth") == large &&
        counted_metric(source, field, "textHeight") >= height + small_height * 2 &&
        stacked.y_min < stacked.y_max && stacked.y_max > large_bounds.y_max,
        "stack independently sized lines and retain the empty line");
    expect_size(source, field, 0, 24);
    expect_size(source, field, 3, 36);
    put_sized_html(source, field, "<font size='24'>A</font>\r\n<font size='36'>A</font>");
    check_paint(counted_metric(source, field, "textWidth") == large &&
        counted_metric(source, field, "textHeight") < height + small_height * 3,
        "treat CRLF as one hard break");
    expect_size(source, field, 3, 36);
    put_sized_html(source, field, "A<font size='24'>A<font size='36' color='#336600'>A</font>A</font>A");
    fvm_value_boolean(&value, 1);
    check_paint(fvm_object_set(source, field, "autoSize", &value) == FVM_OK &&
        counted_metric(source, field, "_width") == width + 4, "fit the field to styled advances");
    fvm_value_number(&args[0], 1);
    args[1] = args[0];
    fvm_value_string(&args[2], "A");
    check_paint(fvm_object_call(source, field, "replaceText", 3, args, &out) == FVM_OK &&
        counted_metric(source, field, "textWidth") == width + medium &&
        fvm_object_get(source, field, "htmlText", &value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        std::strstr(value.string, "size=\"24\""), "inherit the following size and retain markup after editing");

    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = field;
    unsigned char *wire = 0;
    size_t size = 0;
    check_paint(fvm_value_serialize(source, &value, &wire, &size) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &out) == FVM_OK && out.type == FVM_VALUE_OBJECT,
        "transport the resized field and its runs");
    fvm_serialized_free(wire);
    FVM_Object *copy = out.object;
    check_paint(fvm_gc_pin(receiver, copy) == FVM_OK &&
        counted_metric(receiver, copy, "_width") == width + medium + 4 &&
        counted_metric(receiver, copy, "textWidth") == width + medium, "restore mixed-size layout and geometry");
    expect_size(receiver, copy, 1, 24);
    fvm_value_number(&value, 0x123456);
    check_paint(fvm_object_set(receiver, copy, "textColor", &value) == FVM_OK &&
        counted_metric(receiver, copy, "textWidth") == width + medium, "repaint mixed text without changing sizes");
    FVM_Object *format = 0;
    check_paint(fvm_construct(receiver, "TextFormat", 0, 0, &format) == FVM_OK, "create a whole-field format");
    fvm_value_number(&value, 18);
    check_paint(fvm_object_set(receiver, format, "size", &value) == FVM_OK, "set the uniform size");
    args[0].type = FVM_VALUE_OBJECT;
    args[0].object = format;
    check_paint(fvm_object_call(receiver, copy, "setTextFormat", 1, args, &out) == FVM_OK,
        "overwrite all HTML sizes with a uniform size");
    expect_size(receiver, copy, -1, 18);
    fvm_gc_unpin(receiver, copy);

    put_sized_html(source, field, "A\xcc\x81");
    const double grapheme = counted_metric(source, field, "textWidth");
    put_sized_html(source, field, "A<font size='80'>\xcc\x81</font>");
    check_paint(counted_metric(source, field, "textWidth") == grapheme,
        "do not split a base glyph from its combining mark at a style boundary");
    put_sized_html(source, field, "A<font size='+5'>A<font size='-4'>A</font>A</font>A");
    expect_size(source, field, 0, 12);
    expect_size(source, field, 1, 17);
    expect_size(source, field, 2, 13);
    expect_size(source, field, 3, 17);
    expect_size(source, field, 4, 12);

    put_sized_html(source, field, "<font size='24'>A<font size='+3'>A</font>A</font>"
        "<font size='  +5  '>A</font><font size='-3px'>A</font><font size='19.5'>A</font>");
    expect_size(source, field, 0, 24);
    expect_size(source, field, 1, 27);
    expect_size(source, field, 2, 24);
    expect_size(source, field, 3, 5);
    expect_size(source, field, 4, 9);
    expect_size(source, field, 5, 19);

    put_sized_html(source, field, "<font size='0'>A</font><font size='bad'>A</font><font size='9999'>A</font>"
        "<font size='+99999999999999999999999999'>A</font><font size='-99999999999999999999999999'>A</font>");
    expect_size(source, field, 0, 1);
    expect_size(source, field, 1, 12);
    expect_size(source, field, 2, 127);
    expect_size(source, field, 3, 1);
    expect_size(source, field, 4, 127);

    check_paint(fvm_construct(source, "TextFormat", 0, 0, &format) == FVM_OK, "create an insertion format");
    fvm_value_number(&value, 32);
    check_paint(fvm_object_set(source, format, "size", &value) == FVM_OK, "set the insertion size");
    args[0].object = format;
    check_paint(fvm_object_call(source, field, "setNewTextFormat", 1, args, &out) == FVM_OK,
        "apply the insertion size to the field");
    put_sized_html(source, field, "A<font size='+3'>A</font>A");
    expect_size(source, field, 0, 32);
    expect_size(source, field, 1, 35);
    expect_size(source, field, 2, 32);
    fvm_gc_unpin(source, field);
}


/* EN: Inspect family and variant of one UTF-16 range, with negative flags for null.
 * RU: Сверить семейство и начертание диапазона UTF-16, отрицательные флаги означают null. */
static void expect_face(FVM_Context *context, FVM_Object *field, int index, const char *family,
    int bold, int italic)
{
    FVM_Value at, format, font, b, i;
    fvm_value_number(&at, index);
    check_paint(fvm_object_call(context, field, "getTextFormat", index < 0 ? 0 : 1, &at, &format) == FVM_OK &&
        format.type == FVM_VALUE_OBJECT && fvm_object_get(context, format.object, "font", &font) == FVM_OK &&
        fvm_object_get(context, format.object, "bold", &b) == FVM_OK &&
        fvm_object_get(context, format.object, "italic", &i) == FVM_OK, "read the HTML face and variant");
    check_paint((family ? font.type == FVM_VALUE_STRING && !std::strcmp(font.string, family) :
        font.type == FVM_VALUE_NULL) &&
        (bold < 0 ? b.type == FVM_VALUE_NULL : b.type == FVM_VALUE_BOOLEAN && b.boolean == bold) &&
        (italic < 0 ? i.type == FVM_VALUE_NULL : i.type == FVM_VALUE_BOOLEAN && i.boolean == italic),
        "read the inherited or mixed family and variant");
}


/* EN: Verify variant outlines, width-constrained layout and edited graph transport.
 * RU: Проверить контуры начертаний, перенос по ширине и передачу изменённого графа. */
static void verify_html_faces(FVM_Context *source, FVM_Context *receiver)
{
    const char family[] = "Wide \"Face&\"";
    FVM_Context *contexts[] = {source, receiver};
    for (size_t i = 0; i < sizeof(contexts) / sizeof(*contexts); ++i)
    {
        check_paint(fvm_standard_text_register_font(contexts[i], family, fvm_test_font_bold,
            sizeof(fvm_test_font_bold), 0) == FVM_OK &&
            fvm_standard_text_register_font_variant(contexts[i], family, FVM_TEXT_FONT_VARIANTS,
                fvm_test_font_bold_italic, sizeof(fvm_test_font_bold_italic), 0) == FVM_OK,
            "register alternate family and distinct bold italic outlines");
    }

    FVM_Object *field = 0;
    check_paint(fvm_textfield_create(source, 0, 100, 100, &field) == FVM_OK && fvm_gc_pin(source, field) == FVM_OK,
        "create mixed-face fixture");
    const char styled[] = "<font face='Wide &quot;Face&amp;&quot;' size='40'><b><i>A</i></b></font>";
    put_sized_html(source, field, styled);
    const double height = counted_metric(source, field, "textHeight");
    const FVM_PathBounds variant = sized_html_bounds(source, field);
    check_paint(std::fabs(counted_metric(source, field, "textWidth") - 30) < 0.02,
        "measure the independently known bold italic face at 40 pixels");
    expect_face(source, field, 0, family, 1, 1);
    put_sized_html(source, field, "<font face='Wide &quot;Face&amp;&quot;' size='40'>A</font>");
    check_paint(std::fabs(counted_metric(source, field, "textWidth") - 28) < 0.02 &&
        variant.x_max > sized_html_bounds(source, field).x_max, "use the alternate regular outlines");
    put_sized_html(source, field, "<font face='missing'>A</font>");
    const double small = counted_metric(source, field, "textWidth");
    expect_face(source, field, 0, "missing", 0, 0);
    put_sized_html(source, field, "A");
    check_paint(counted_metric(source, field, "textWidth") == small, "fall back to the field font for a missing family");

    FVM_Value value, out, args[3];
    fvm_value_number(&value, 37);
    check_paint(fvm_object_set(source, field, "_width", &value) == FVM_OK, "set a 33-pixel inner width");
    fvm_value_boolean(&value, 1);
    check_paint(fvm_object_set(source, field, "multiline", &value) == FVM_OK &&
        fvm_object_set(source, field, "wordWrap", &value) == FVM_OK, "wrap the mixed field");
    put_sized_html(source, field, "A<font face='Wide &quot;Face&amp;&quot;' size='40'><b><i>AA</i></b></font>A");
    expect_face(source, field, 0, "Geometry", 0, 0);
    expect_face(source, field, 1, family, 1, 1);
    expect_face(source, field, -1, 0, -1, -1);
    const double wrapped_height = counted_metric(source, field, "textHeight");
    const FVM_PathBounds wrapped = sized_html_bounds(source, field);
    check_paint(std::fabs(counted_metric(source, field, "textWidth") - 30) < 0.02 && wrapped_height >= height * 2 &&
        wrapped.y_max > variant.y_max + height, "wrap differently styled glyphs on separate baselines");
    fvm_value_number(&args[0], 1);
    args[1] = args[0];
    fvm_value_string(&args[2], "A");
    check_paint(fvm_object_call(source, field, "replaceText", 3, args, &out) == FVM_OK &&
        fvm_object_get(source, field, "htmlText", &value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        std::strstr(value.string, "face=\"Wide &quot;Face&amp;&quot;\"") &&
        std::strstr(value.string, "<b><i>AAA</i></b>"), "retain escaped face and variants after an edit");
    expect_face(source, field, 1, family, 1, 1);

    unsigned char *wire = 0;
    size_t size = 0;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = field;
    check_paint(fvm_value_serialize(source, &value, &wire, &size) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &out) == FVM_OK && out.type == FVM_VALUE_OBJECT,
        "transport a mixed-face field and retained markup");
    fvm_serialized_free(wire);
    FVM_Object *copy = out.object;
    check_paint(fvm_gc_pin(receiver, copy) == FVM_OK, "retain restored field");
    expect_face(receiver, copy, 1, family, 1, 1);
    check_paint(counted_metric(receiver, copy, "textHeight") > wrapped_height &&
        std::fabs(counted_metric(receiver, copy, "textWidth") - 30) < 0.02,
        "restore wrapped layout and the inserted glyph using the receiver's registered family");
    fvm_gc_unpin(receiver, copy);
    fvm_gc_unpin(source, field);
}


/* EN: Verify logical HTML ranges and visual bidi glyph order with distinct sizes.
 * RU: Сверить логические диапазоны HTML и зрительный порядок глифов разных размеров. */
static void verify_bidi_html(FVM_Context *context)
{
    FVM_TextLayoutFaceSpan spans[2] = {{2, 0, FVM_FontMetrics()}, {7, 0, FVM_FontMetrics()}};
    check_paint(fvm_font_read(fvm_test_font, sizeof(fvm_test_font), 0, 36, &spans[0].font) == FVM_OK &&
        fvm_font_read(fvm_test_font, sizeof(fvm_test_font), 0, 12, &spans[1].font) == FVM_OK &&
        fvm_font_metrics(spans[0].font, &spans[0].metrics) == FVM_OK &&
        fvm_font_metrics(spans[1].font, &spans[1].metrics) == FVM_OK, "open two distinct sizes of the bidi fixture");
    const char text[] = "\xd7\x90\xd7\x91 AB";
    FVM_TextLayoutOptions options = {0, 0, FVM_TEXT_AUTO, FVM_TEXT_ALIGN_LEFT, 0};
    FVM_TextLayout *layout = 0;
    check_paint(fvm_text_layout_create_spans(spans, 2, text, sizeof(text) - 1, &options,
        FVM_FONT_SHAPE_NO_KERNING, 0, 0, 0, 0, 0, 0, &layout) == FVM_OK, "shape a mixed RTL paragraph");
    const unsigned int clusters[] = {5, 6, 4, 2, 0};
    double rtl_width = 0;
    for (size_t i = 0; i < sizeof(clusters) / sizeof(*clusters); ++i)
    {
        FVM_TextLayoutGlyph glyph;
        check_paint(fvm_text_layout_glyph(layout, i, &glyph) == FVM_OK && glyph.shaped.cluster == clusters[i],
            "visual order reverses the two Hebrew spans while retaining logical byte offsets");
        if (glyph.shaped.cluster < 5)
        {
            rtl_width += glyph.shaped.x_advance;
        }
    }
    FVM_TextLayoutMetrics metrics;
    check_paint(fvm_text_layout_metrics(layout, &metrics) == FVM_OK, "measure the bidi row");
    fvm_text_layout_destroy(layout);

    FVM_Object *field = 0;
    check_paint(fvm_textfield_create(context, 0, 100, 100, &field) == FVM_OK && fvm_gc_pin(context, field) == FVM_OK,
        "create an HTML bidi field");
    put_sized_html(context, field, "<font size='36'>\xd7\x90</font>\xd7\x91 AB");
    check_paint(counted_metric(context, field, "textWidth") == metrics.advance_width &&
        counted_metric(context, field, "textHeight") == metrics.height, "apply the mixed bidi layout through htmlText");
    expect_size(context, field, 0, 36);
    expect_size(context, field, 1, 12);

    options.max_width = rtl_width + 1;
    check_paint(fvm_text_layout_create_spans(spans, 2, text, sizeof(text) - 1, &options,
        FVM_FONT_SHAPE_NO_KERNING, 0, 0, 0, 0, 0, 0, &layout) == FVM_OK, "wrap the bidi paragraph");
    FVM_TextLayoutLine first, second;
    check_paint(fvm_text_layout_line(layout, 0, &first) == FVM_OK && first.byte_next == 5 &&
        first.direction == FVM_TEXT_RTL && fvm_text_layout_line(layout, 1, &second) == FVM_OK &&
        second.byte_start == 5 && second.direction == FVM_TEXT_RTL && second.baseline > first.baseline,
        "retain the paragraph direction across a line starting with Latin letters");
    fvm_text_layout_destroy(layout);

    const char arabic[] = "\xd8\xa8\xd8\xa8\xd8\xa8";
    spans[1].last = sizeof(arabic) - 1;
    options.max_width = 0;
    check_paint(fvm_text_layout_create_spans(spans, 2, arabic, sizeof(arabic) - 1, &options,
        0, 0, 0, 0, 0, 0, 0, &layout) == FVM_OK, "shape contextual Arabic forms across a font-size boundary");
    const unsigned int joined_forms[] = {15, 14, 13};
    for (size_t i = 0; i < sizeof(joined_forms) / sizeof(*joined_forms); ++i)
    {
        FVM_TextLayoutGlyph glyph;
        check_paint(fvm_text_layout_glyph(layout, i, &glyph) == FVM_OK && glyph.shaped.glyph == joined_forms[i],
            "keep Arabic joining context on either side of the formatting boundary");
    }
    fvm_text_layout_destroy(layout);

    const char paragraphs[] = "\xd7\x90 \xd7\x91\tAB AB AB AB AB AB AB AB";
    spans[1].last = sizeof(paragraphs) - 1;
    const double stops[] = {50};
    const double indent = 7;
    options.max_width = 100;
    options.alignment = FVM_TEXT_ALIGN_JUSTIFY;
    check_paint(fvm_text_layout_create_spans(spans, 2, paragraphs, sizeof(paragraphs) - 1, &options,
        FVM_FONT_SHAPE_NO_KERNING, 1, 0, indent, stops, 1, 0, &layout) == FVM_OK,
        "justify a wrapped RTL paragraph with indentation, tabs, and tracking");
    check_paint(fvm_text_layout_line(layout, 0, &first) == FVM_OK && first.x == indent &&
        first.direction == FVM_TEXT_RTL && std::fabs(first.advance + indent - options.max_width) < 0.02 &&
        fvm_text_layout_line(layout, 1, &second) == FVM_OK && second.x == 0 && second.direction == FVM_TEXT_RTL,
        "fill the first RTL line and reset the indent after wrapping");
    bool tab_found = false;
    for (size_t i = 0; i < first.glyph_count; ++i)
    {
        FVM_TextLayoutGlyph glyph;
        check_paint(fvm_text_layout_glyph(layout, first.glyph_start + i, &glyph) == FVM_OK,
            "read the positioned RTL glyph");
        if (glyph.shaped.cluster == 5)
        {
            tab_found = true;
            check_paint(std::fabs(glyph.x + glyph.shaped.x_advance - stops[0]) < 0.02,
                "retain the explicit tab endpoint during justification");
        }
    }
    check_paint(tab_found, "retain the tab on the first RTL line");
    fvm_text_layout_destroy(layout);

    FVM_Object *format = 0;
    FVM_Value argument, value, out;
    check_paint(fvm_construct(context, "TextFormat", 0, 0, &format) == FVM_OK &&
        fvm_object_call(context, field, "getTextFormat", 0, 0, &out) == FVM_OK &&
        fvm_object_get(context, out.object, "tabStops", &value) == FVM_OK && value.type == FVM_VALUE_OBJECT,
        "create paragraph format and read an Array of tabStops");
    FVM_Object *tab_array = value.object;
    fvm_value_number(&value, stops[0]);
    check_paint(fvm_table_set_index(context, tab_array, 0, &value) == FVM_OK, "set an explicit 50-pixel tab");
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = tab_array;
    check_paint(fvm_object_set(context, format, "tabStops", &value) == FVM_OK, "apply the explicit tab table");
    fvm_value_number(&value, indent);
    check_paint(fvm_object_set(context, format, "indent", &value) == FVM_OK, "set the first-line indent");
    fvm_value_number(&value, 1);
    check_paint(fvm_object_set(context, format, "letterSpacing", &value) == FVM_OK, "set tracking for all faces");
    fvm_value_string(&value, "justify");
    check_paint(fvm_object_set(context, format, "align", &value) == FVM_OK, "set paragraph justification");
    fvm_value_number(&value, 104);
    check_paint(fvm_object_set(context, field, "_width", &value) == FVM_OK, "set a 100-pixel inner width");
    fvm_value_boolean(&value, 1);
    check_paint(fvm_object_set(context, field, "multiline", &value) == FVM_OK &&
        fvm_object_set(context, field, "wordWrap", &value) == FVM_OK, "enable wrapping on the HTML field");
    put_sized_html(context, field, "<font size='36'>\xd7\x90</font> \xd7\x91\tAB AB AB AB AB AB AB AB");
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_OBJECT;
    argument.object = format;
    check_paint(fvm_object_call(context, field, "setTextFormat", 1, &argument, &out) == FVM_OK &&
        std::fabs(counted_metric(context, field, "textWidth") - 100) < 0.02,
        "combine bidi HTML with paragraph geometry through the TextField methods");
    expect_size(context, field, 0, 36);
    fvm_font_destroy(spans[0].font);
    fvm_font_destroy(spans[1].font);
    fvm_gc_unpin(context, field);
}
