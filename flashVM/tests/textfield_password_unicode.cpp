/* Copyright (c) 2026 bhgv
 * EN: Check caret, pointer and retained-selection coordinates in a masked Unicode field.
 * RU: Проверить каретку, указатель и сохранённое выделение поля с маскированным Unicode.
 */
#define FVM_COUNTED_FIELD_FIXTURE_ONLY
#include "textfield_counted_text.cpp"
#include "../src/standard/text_display.hpp"
#include "../src/standard/text_edit.hpp"
#include "../src/standard/text_constants.h"

#ifdef FVM_HAS_FONTS
namespace
{

/* EN: Stop on a failed check, reporting its purpose.
 * RU: Остановить тест на ошибке с описанием проверки. */
void check(bool valid, const char *description)
{
    if (!valid)
    {
        fprintf(stderr, "masked Unicode: %s\n", description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Prepare a multiline field containing text, optionally masked.
 * RU: Подготовить многострочное поле с текстом и необязательной маской. */
void configure(FVM_Context *c, FVM_Object *field, const char *text, bool password)
{
    FVM_Value value;
    fvm_value_boolean(&value, 1);
    check(fvm_object_set(c, field, "multiline", &value) == FVM_OK, "set multiline");
    fvm_value_boolean(&value, password);
    check(fvm_object_set(c, field, "password", &value) == FVM_OK, "set password");
    check(fvm_value_string(&value, text) == FVM_OK && fvm_object_set(c, field, "text", &value) == FVM_OK,
        "set content");
}


/* EN: Read the unscrolled caret advance at the scalar index.
 * RU: Прочитать положение каретки без прокрутки по индексу скаляра. */
double caret_x(FVM_Context *c, FVM_Object *field, size_t index)
{
    FVM_Value arg, value;
    fvm_value_number(&arg, static_cast<double>(index));
    check(fvm_object_call(c, field, "getCaretX", 1, &arg, &value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER, "getCaretX");
    return value.number;
}


/* EN: Compare every path point, including absence of a path.
 * RU: Сравнить все точки контуров, включая отсутствие контура. */
void equal_paths(FVM_Path *a, FVM_Path *b)
{
    check((a != 0) == (b != 0), "both paths present or absent");
    if (a)
    {
        check(fvm_path_count(a) == fvm_path_count(b), "same path size");
        for (size_t i = 0; i < fvm_path_count(a); ++i)
        {
            FVM_PathCommand x, y;
            check(fvm_path_get(a, i, &x) == FVM_OK && fvm_path_get(b, i, &y) == FVM_OK &&
                x.verb == y.verb, "same path verb");
            for (size_t j = 0; j < 3; ++j)
            {
                check(x.x[j] == y.x[j] && x.y[j] == y.y[j], "same path point");
            }
        }
        fvm_path_destroy(a);
        fvm_path_destroy(b);
    }
}


/* EN: Compare previews of corresponding logical selections in masked and literal fields.
 * RU: Сравнить контуры соответствующих выделений в скрытом и обычном полях. */
void compare_selection(FVM_Context *c, FVM_Object *masked, FVM_Object *plain, bool inactive)
{
    FVM_Value keep;
    fvm_value_boolean(&keep, inactive);
    masked->properties[FVM_TEXT_KEEP_SELECTION] = keep;
    plain->properties[FVM_TEXT_KEEP_SELECTION] = keep;
    check(fvm_textfield_select(c, masked, 1, 7, !inactive) == FVM_OK &&
        fvm_textfield_select(c, plain, 1, 6, !inactive) == FVM_OK, "set corresponding UTF-16 ranges");
    FVM_Path *a = 0, *b = 0, *ca = 0, *cb = 0;
    double fill_a = 0, fill_b = 0, ink_a = 0, ink_b = 0;
    check(fvm_textfield_preview_paths(c, masked, &a, &ca, fill_a, ink_a) == FVM_OK &&
        fvm_textfield_preview_paths(c, plain, &b, &cb, fill_b, ink_b) == FVM_OK,
        "create preview paths");
    check(a && fvm_path_count(a) && b && fvm_path_count(b), "nonempty selection");
    check(inactive ? !ca && !cb : ca && cb && fvm_path_count(ca) && fvm_path_count(cb),
        "caret visible only in active preview");
    check(fill_a == fill_b && ink_a == ink_b, "same preview palette");
    equal_paths(a, b);
    equal_paths(ca, cb);
}


/* EN: Compare detached range contours for two disjoint Unicode ranges and literal masks.
 * RU: Сравнить независимые контуры двух непересекающихся диапазонов Unicode и маски. */
void compare_ranges(FVM_Context *c, FVM_Object *masked, FVM_Object *plain)
{
    const FVM_TextPathRange source[] = {{1, 5}, {9, 12}};
    const FVM_TextPathRange display[] = {{1, 2}, {5, 6}};
    FVM_Path *a = 0, *b = 0;
    check(fvm_textfield_path_ranges(c, masked, source, 2, &a) == FVM_OK &&
        fvm_textfield_path_ranges(c, plain, display, 2, &b) == FVM_OK, "export two selected paths");
    check(a && b && fvm_path_count(b), "nonempty reference contours");
    equal_paths(a, b);
    const FVM_TextPathRange invalid[] = {{2, 5}};
    a = 0;
    check(fvm_textfield_path_ranges(c, masked, invalid, 1, &a) == FVM_INVALID_ARGUMENT && !a,
        "reject interior UTF-8 byte in a range");
}


/* EN: Compare whole-field geometry with retained underline on a supplementary scalar.
 * RU: Сравнить геометрию поля с сохранённым подчёркиванием дополнительного скаляра. */
void compare_markup(FVM_Context *c, FVM_Object *masked, FVM_Object *plain)
{
    FVM_Value value;
    check(fvm_value_string(&value, "A<u>\xf0\x9f\x98\x80</u>B") == FVM_OK &&
        fvm_object_set(c, masked, "htmlText", &value) == FVM_OK, "set masked markup");
    check(fvm_value_string(&value, "*<u>*</u>*") == FVM_OK &&
        fvm_object_set(c, plain, "htmlText", &value) == FVM_OK, "set reference markup");
    FVM_Path *a = 0, *b = 0;
    check(fvm_textfield_path(c, masked, &a) == FVM_OK && fvm_textfield_path(c, plain, &b) == FVM_OK,
        "export underlined markup");
    const FVM_TextPathRange all = {0, 3};
    FVM_Path *bare = 0;
    check(fvm_textfield_path_ranges(c, plain, &all, 1, &bare) == FVM_OK && bare &&
        fvm_path_count(b) > fvm_path_count(bare), "reference has real underline contours");
    fvm_path_destroy(bare);
    equal_paths(a, b);
}
}
#endif


/* EN: Exercise both ASCII masks and mixed Unicode source bytes; skip only in NO_FONTS builds.
 * RU: Проверить маску ASCII и смешанный Unicode; пропустить лишь в сборке NO_FONTS. */
int main()
{
#ifdef FVM_HAS_FONTS
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *c = 0;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &c) == FVM_OK, "runtime");
    FVM_Object *masked = counted_field(c), *plain = 0;
    check(fvm_textfield_create(c, 0, 100, 100, &plain) == FVM_OK && fvm_gc_pin(c, plain) == FVM_OK,
        "create literal reference field");
    configure(c, masked, "A\xf0\x9f\x98\x80\xd0\x96\r\n\xe4\xb8\xad" "B", true);
    configure(c, plain, "***\r\n**", false);
    check(counted_metric(c, masked, "textWidth") == counted_metric(c, plain, "textWidth"),
        "same measured mask width");
    for (size_t i = 0; i <= 7; ++i)
    {
        check(caret_x(c, masked, i) == caret_x(c, plain, i), "corresponding scalar caret advance");
    }
    check(caret_x(c, plain, 1) > caret_x(c, plain, 0), "nondegenerate mask advance");
    for (unsigned y = 2; y < 40; ++y)
    {
        for (unsigned x = 2; x < 42; ++x)
        {
            long a = -1, b = -1;
            check(fvm_textfield_scalar_at(c, masked, x, y, a) == FVM_OK &&
                fvm_textfield_scalar_at(c, plain, x, y, b) == FVM_OK && a == b,
                "same scalar insertion point at each pointer position");
        }
    }
    compare_selection(c, masked, plain, false);
    compare_selection(c, masked, plain, true);
    counted_text(c, masked, "A\xf0\x9f\x98\x80\xd0\x96\r\n\xe4\xb8\xad" "B", 13);
    compare_ranges(c, masked, plain);
    compare_markup(c, masked, plain);
    fvm_context_destroy(c);
    fvm_runtime_destroy(runtime);
    puts("masked Unicode: caret, pointer, selection, ranges and underline passed");
#else
    puts("masked Unicode: skipped (NO_FONTS)");
#endif
    return 0;
}
