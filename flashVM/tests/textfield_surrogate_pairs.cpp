/* Copyright (c) 2026 bhgv
 * EN: Admit adjacent UTF-16 surrogate units as strict TextField scalars without losing counted data.
 * RU: Принимать соседние единицы суррогатной пары как скаляр TextField без потери данных.
 */
#define FVM_COUNTED_FIELD_FIXTURE_ONLY
#include "textfield_counted_text.cpp"

#ifdef FVM_HAS_FONTS
namespace
{

const char Pair[] = "\xed\xa0\xbd\xed\xb8\x80"; /* U+D83D U+DE00 represented as adjacent WTF-8 units. */
const char Scalar[] = "\xf0\x9f\x98\x80"; /* U+1F600 in strict UTF-8. */
const char Lone[] = "\xed\xa0\xbd"; /* Isolated high surrogate. */


/* EN: Fail with the purpose of the current validation.
 * RU: Завершить тест с описанием выполняемой проверки. */
void check(bool valid, const char *description)
{
    if (!valid)
    {
        fprintf(stderr, "TextField surrogate pairs: %s\n", description);
        exit(EXIT_FAILURE);
    }
}


/* EN: Set a counted value, retaining embedded NUL and noncanonical UTF-16 units.
 * RU: Установить строку заданной длины с NUL и неканоническими единицами UTF-16. */
FVM_Result assign(FVM_Context *c, FVM_Object *field, const char *name, const char *bytes, size_t count)
{
    FVM_Value value;
    check(fvm_value_string_bytes(&value, bytes, count) == FVM_OK, "borrow counted VM string");
    return fvm_object_set(c, field, name, &value);
}


/* EN: Replace a UTF-16 range using a counted VM value.
 * RU: Заменить диапазон UTF-16 строкой заданной длины. */
FVM_Result replace(FVM_Context *c, FVM_Object *field, unsigned first, unsigned last,
    const char *bytes, size_t count)
{
    FVM_Value args[3], out;
    fvm_value_number(args, first);
    fvm_value_number(args + 1, last);
    check(fvm_value_string_bytes(args + 2, bytes, count) == FVM_OK, "borrow replacement");
    return fvm_object_call(c, field, "replaceText", 3, args, &out);
}
}
#endif


/* EN: Verify text, HTML, range edit, restrict, byte limits and transactional refusal.
 * RU: Проверить text, HTML, замену, restrict, лимиты и отказ без изменения состояния. */
int main()
{
#ifdef FVM_HAS_FONTS
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *c = 0;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &c) == FVM_OK, "runtime");
    FVM_Object *field = counted_field(c);
    check(assign(c, field, "text", Pair, sizeof(Pair) - 1) == FVM_OK, "admit adjacent surrogate pair");
    counted_text(c, field, Scalar, sizeof(Scalar) - 1);
    check(counted_metric(c, field, "length") == 2, "UTF-16 length is two");
    const char counted[] = "A\0\xed\xa0\xbd\xed\xb8\x80" "B";
    const char expected[] = "A\0\xf0\x9f\x98\x80" "B";
    check(assign(c, field, "text", counted, sizeof(counted) - 1) == FVM_OK, "normalize after NUL");
    counted_text(c, field, expected, sizeof(expected) - 1);
    check(assign(c, field, "text", Lone, sizeof(Lone) - 1) == FVM_INVALID_ARGUMENT, "reject lone surrogate");
    counted_text(c, field, expected, sizeof(expected) - 1);
    check(replace(c, field, 2, 4, Pair, sizeof(Pair) - 1) == FVM_OK, "normalize replacement pair");
    counted_text(c, field, expected, sizeof(expected) - 1);
    check(replace(c, field, 2, 4, Lone, sizeof(Lone) - 1) == FVM_INVALID_ARGUMENT, "reject lone replacement");
    counted_text(c, field, expected, sizeof(expected) - 1);
    check(replace(c, field, 3, 4, "X", 1) == FVM_UNSUPPORTED, "refuse split boundary");
    counted_text(c, field, expected, sizeof(expected) - 1);
    const char html[] = "<b>\xed\xa0\xbd\xed\xb8\x80</b>";
    check(assign(c, field, "htmlText", html, sizeof(html) - 1) == FVM_OK, "normalize before HTML parser");
    counted_text(c, field, Scalar, sizeof(Scalar) - 1);
    check(assign(c, field, "restrict", Pair, sizeof(Pair) - 1) == FVM_OK, "normalize restrict");
    FVM_Value restriction;
    check(fvm_object_get(c, field, "restrict", &restriction) == FVM_OK &&
        fvm_value_string_size(&restriction) == sizeof(Scalar) - 1 &&
        !std::memcmp(restriction.string, Scalar, sizeof(Scalar) - 1), "restrict retains scalar");
    check(assign(c, field, "restrict", Lone, sizeof(Lone) - 1) == FVM_INVALID_ARGUMENT, "reject lone restriction");
    fvm_detail::vector<char> maximum;
    maximum.resize(4096 * (sizeof(Pair) - 1));
    for (size_t i = 0; i < maximum.size(); i += sizeof(Pair) - 1)
    {
        std::memcpy(maximum.begin() + i, Pair, sizeof(Pair) - 1);
    }
    check(assign(c, field, "text", maximum.begin(), maximum.size()) == FVM_OK &&
        counted_metric(c, field, "length") == 8192, "admit canonical 16384 byte maximum");
    check(fvm_object_get(c, field, "text", &restriction) == FVM_OK &&
        fvm_value_string_size(&restriction) == 16384, "canonical maximum byte length");
    maximum.push_back('A');
    check(assign(c, field, "text", maximum.begin(), maximum.size()) == FVM_INVALID_ARGUMENT &&
        counted_metric(c, field, "length") == 8192, "reject over-limit source without alteration");
    fvm_context_destroy(c);
    fvm_runtime_destroy(runtime);
    puts("TextField surrogate pairs: passed");
#else
    puts("TextField surrogate pairs: skipped (NO_FONTS)");
#endif
    return 0;
}
