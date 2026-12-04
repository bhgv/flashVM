/* Current/future underline bits survive binary/channel transfer without increasing wire size. */
#define FVM_COUNTED_FIELD_FIXTURE_ONLY
#include <stdio.h>
#include <stdlib.h>
#include "textfield_counted_text.cpp"
#include "fixtures/font_bold_data.h"
#include "fixtures/font_bold_italic_data.h"
#include "flashvm/table.h"
#include "../src/capi/text_layout_internal.hpp"
#include "../src/standard/text_state.hpp"
#include "../src/standard/text_constants.h"
#include <cmath>


#ifdef FVM_HAS_FONTS
/* EN: Fail when a range format or its transported representation diverges.
 * RU: Завершить тест при расхождении формата диапазона или перенесённого поля. */
static void check_paint(bool valid, const char *description)
{
    if (!valid)
    {
        fprintf(stderr, "%s: %s\n", __FILE__, description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Read uniform color and underline at one UTF-16 position, or verify
 * mixed fields when index is null.
 * RU: Прочитать цвет и подчёркивание в позиции UTF-16 либо при null
 * проверить неоднородный формат всего поля. */
static void expect_paint(FVM_Context *context, FVM_Object *field, const FVM_Value *index, unsigned long rgb, bool line)
{
    FVM_Value format, color, underline;
    check_paint(fvm_object_call(context, field, "getTextFormat", index ? 1 : 0, index, &format) == FVM_OK &&
        format.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, format.object, "color", &color) == FVM_OK &&
        fvm_object_get(context, format.object, "underline", &underline) == FVM_OK,
        "read the formatted characters");
    if (index)
    {
        check_paint(color.type == FVM_VALUE_NUMBER && color.number == rgb &&
            underline.type == FVM_VALUE_BOOLEAN && (underline.boolean != 0) == line,
            "read effective range paint");
    }
    else
    {
        check_paint(color.type == FVM_VALUE_NULL && underline.type == FVM_VALUE_NULL,
            "read null for mixed range properties");
    }
}


/* EN: Exercise partial paint, UTF-16 boundaries, editing and graph transfer.
 * RU: Проверить оформление части строки, границы UTF-16, правки и передачу графа. */
static void verify_range_paint(FVM_Context *source, FVM_Context *receiver)
{
    FVM_Object *field = 0;
    check_paint(fvm_textfield_create(source, 0, 100, 100, &field) == FVM_OK &&
        fvm_gc_pin(source, field) == FVM_OK, "create a second field using the same font registry");
    FVM_Object *format = 0;
    FVM_Value args[3], value, returned;
    check_paint(fvm_construct(source, "TextFormat", 0, 0, &format) == FVM_OK, "create a partial format");
    fvm_value_undefined(&args[2]);
    args[2].type = FVM_VALUE_OBJECT;
    args[2].object = format;
    fvm_value_string(&value, "AB\xf0\x9f\x98\x80" "A");
    check_paint(fvm_object_set(source, field, "text", &value) == FVM_OK, "set counted content");
    fvm_value_boolean(&value, 1);
    check_paint(fvm_object_set(source, format, "underline", &value) == FVM_OK, "enable uniform underline");
    fvm_value_number(&value, 0xff0000);
    check_paint(fvm_object_set(source, format, "color", &value) == FVM_OK &&
        fvm_object_call(source, field, "setTextFormat", 1, args + 2, &returned) == FVM_OK,
        "apply uniform field paint");
    fvm_value_number(&value, 0x0000ff);
    check_paint(fvm_object_set(source, format, "color", &value) == FVM_OK, "set replacement color");
    fvm_value_boolean(&value, 0);
    check_paint(fvm_object_set(source, format, "underline", &value) == FVM_OK, "suppress underline in the range");
    fvm_value_number(&args[0], 0);
    fvm_value_number(&args[1], 1);
    check_paint(fvm_object_call(source, field, "setTextFormat", 3, args, &returned) == FVM_OK,
        "format one UTF-16 half-open range");
    expect_paint(source, field, args, 0x0000ff, false);
    fvm_value_number(&args[0], 4);
    expect_paint(source, field, args, 0xff0000, true);
    expect_paint(source, field, 0, 0, false);
    fvm_value_number(&args[1], 3);
    check_paint(fvm_object_call(source, field, "setTextFormat", 2, args + 1, &returned) == FVM_UNSUPPORTED,
        "a boundary inside a supplementary scalar leaves the spans intact");
    fvm_value_number(&args[1], 4);
    check_paint(fvm_object_call(source, field, "setTextFormat", 2, args + 1, &returned) == FVM_OK,
        "apply the one-character format overload");
    expect_paint(source, field, args + 1, 0x0000ff, false);
    fvm_value_number(&value, 14);
    check_paint(fvm_object_set(source, format, "size", &value) == FVM_OK &&
        fvm_object_call(source, field, "setTextFormat", 2, args + 1, &returned) == FVM_UNSUPPORTED,
        "reject a partial geometry change without replacing paint");
    expect_paint(source, field, args + 1, 0x0000ff, false);
    fvm_value_number(&args[1], 1);
    args[0] = args[1];
    fvm_value_string(&args[2], "A");
    check_paint(fvm_object_call(source, field, "replaceText", 3, args, &returned) == FVM_OK,
        "insert text at a paint boundary");
    expect_paint(source, field, args + 1, 0xff0000, true);
    fvm_value_number(&args[0], 6);
    args[1] = args[0];
    check_paint(fvm_object_call(source, field, "replaceText", 3, args, &returned) == FVM_OK,
        "append text after a paint override");
    expect_paint(source, field, args + 1, 0x0000ff, false);

    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = field;
    unsigned char *wire = 0;
    size_t size = 0;
    check_paint(fvm_value_serialize(source, &value, &wire, &size) == FVM_OK &&
        fvm_value_deserialize(receiver, wire, size, &returned) == FVM_OK &&
        returned.type == FVM_VALUE_OBJECT, "round trip paint overrides");
    fvm_serialized_free(wire);
    FVM_Object *copy = returned.object;
    check_paint(fvm_gc_pin(receiver, copy) == FVM_OK && fvm_gc_collect(receiver, 0) == FVM_OK,
        "retain the transported format graph");
    fvm_value_number(&args[1], 0);
    expect_paint(receiver, copy, args + 1, 0x0000ff, false);
    fvm_value_number(&args[1], 1);
    expect_paint(receiver, copy, args + 1, 0xff0000, true);

    fvm_value_number(&value, 0x00ff00);
    check_paint(fvm_object_set(receiver, copy, "textColor", &value) == FVM_OK,
        "overwrite the color spans without changing their underlines");
    expect_paint(receiver, copy, args + 1, 0x00ff00, true);
    fvm_value_number(&args[1], 0);
    expect_paint(receiver, copy, args + 1, 0x00ff00, false);
}
#include "textfield_sized_html.inc"
#endif


int main()
{
#ifdef FVM_HAS_FONTS
    FVM_Config cfg;
    FVM_Runtime *rt = 0;
    FVM_Context *c = 0, *other = 0;
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &rt) == FVM_OK &&
          fvm_context_create(rt, &c) == FVM_OK && fvm_context_create(rt, &other) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Object *field = counted_field(c), *format = 0;
    FVM_Value arg, value, out, root;
    if (!(fvm_construct(c, "TextFormat", 0, 0, &format) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(&value, 40);
    if (!(fvm_object_set(c, format, "size", &value) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_boolean(&value, 1);
    if (!(fvm_object_set(c, format, "underline", &value) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_undefined(&arg);
    arg.type = FVM_VALUE_OBJECT;
    arg.object = format;
    if (!(fvm_value_string(&value, "AV") == FVM_OK && fvm_object_set(c, field, "text", &value) == FVM_OK &&
          fvm_object_call(c, field, "setTextFormat", 1, &arg, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_TextFieldState state;
    if (!(fvm_textfield_snapshot(field, state) == FVM_OK && (state.current.alignment & FVM_TEXT_STYLE_UNDERLINE) &&
          !(state.future.alignment & FVM_TEXT_STYLE_UNDERLINE)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Path *path = 0;
    if (!(fvm_textfield_path(c, field, &path) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    size_t decorated = fvm_path_count(path);
    fvm_path_destroy(path);
    fvm_value_undefined(&root);
    root.type = FVM_VALUE_OBJECT;
    root.object = field;
    if (!(fvm_standard_text_install(other) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    unsigned char *wire = 0;
    size_t size = 0;
    if (!(fvm_value_serialize(c, &root, &wire, &size) == FVM_OK &&
          fvm_value_deserialize(other, wire, size, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_serialized_free(wire);
    FVM_Object *copy = out.object;
    if (!(fvm_gc_pin(other, copy) == FVM_OK && fvm_textfield_path(other, copy, &path) == FVM_OK &&
          fvm_path_count(path) == decorated))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_path_destroy(path);
    if (!(fvm_object_call(other, copy, "getNewTextFormat", 0, 0, &out) == FVM_OK &&
          fvm_object_get(other, out.object, "underline", &value) == FVM_OK && value.type == FVM_VALUE_BOOLEAN &&
          !value.boolean))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_Channel *channel = 0;
    if (!(fvm_channel_create(&channel) == FVM_OK && fvm_channel_send_value(c, channel, &root, 0) == FVM_OK &&
          fvm_channel_recv_value(other, channel, &out, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_channel_destroy(channel);
    if (!(fvm_textfield_path(other, out.object, &path) == FVM_OK && fvm_path_count(path) == decorated))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_path_destroy(path);
    fvm_value_boolean(&value, 0);
    if (!(fvm_object_set(c, format, "underline", &value) == FVM_OK &&
          fvm_object_call(c, field, "setTextFormat", 1, &arg, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    size_t plain_size = 0;
    if (!(fvm_value_serialize(c, &root, &wire, &plain_size) == FVM_OK && plain_size == size))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_serialized_free(wire);
    /* A separate round trip carries the opposite current/future selection. */
    fvm_value_boolean(&value, 1);
    if (!(fvm_object_set(c, format, "underline", &value) == FVM_OK &&
          fvm_object_call(c, field, "setNewTextFormat", 1, &arg, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_value_serialize(c, &root, &wire, &plain_size) == FVM_OK &&
          fvm_value_deserialize(other, wire, plain_size, &out) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_serialized_free(wire);
    FVM_Object *future_copy = out.object;
    if (!(fvm_gc_pin(other, future_copy) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_call(other, future_copy, "getTextFormat", 0, 0, &out) == FVM_OK &&
          fvm_object_get(other, out.object, "underline", &value) == FVM_OK && !value.boolean))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_object_call(other, future_copy, "getNewTextFormat", 0, 0, &out) == FVM_OK &&
          fvm_object_get(other, out.object, "underline", &value) == FVM_OK && value.boolean))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_value_string(&value, "AVA") == FVM_OK && fvm_object_set(other, future_copy, "text", &value) == FVM_OK &&
          fvm_object_call(other, future_copy, "getTextFormat", 0, 0, &out) == FVM_OK &&
          fvm_object_get(other, out.object, "underline", &value) == FVM_OK && value.boolean))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    /* Legacy record has no underline bit and restores undecorated current geometry. */
    state.current.alignment &= ~FVM_TEXT_STYLE_UNDERLINE;
    FVM_Object *legacy = 0;
    if (!(fvm_object_create(other, &legacy) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    legacy->resource_kind = copy->resource_kind;
    legacy->accessors = copy->accessors;
    legacy->methods = copy->methods;
    if (!(fvm_textfield_restore(other, legacy, state) == FVM_OK && fvm_textfield_path(other, legacy, &path) == FVM_OK &&
          fvm_path_count(path) + 5 == decorated))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_path_destroy(path);
    verify_range_paint(c, other);
    verify_sized_html(c, other);
    verify_html_faces(c, other);
    verify_bidi_html(c);
    fvm_context_destroy(c);
    if (!(fvm_gc_collect(other, 0) == FVM_OK && fvm_textfield_path(other, copy, &path) == FVM_OK &&
          fvm_path_count(path) == decorated))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_path_destroy(path);
    if (!(fvm_value_string(&value, "AVA") == FVM_OK && fvm_object_set(other, copy, "text", &value) == FVM_OK &&
          fvm_object_call(other, copy, "getTextFormat", 0, 0, &out) == FVM_OK &&
          fvm_object_get(other, out.object, "underline", &value) == FVM_OK && !value.boolean))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_context_destroy(other);
    fvm_runtime_destroy(rt);
#endif
    return 0;
}
