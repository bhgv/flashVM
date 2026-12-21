/* Copyright (c) 2026 bhgv
 * EN: Check wildcard signatures and return lowering through the public compiler API.
 * RU: Сверять сигнатуры со звёздочкой и понижение возврата через внешний API компилятора.
 */
#include "fir_abc_class.h"
#include <stdlib.h>


/* EN: Lower borrowed text to borrowed output. Copy the metadata and any error message.
 * RU: Понизить заимствованный текст в поток. Скопировать метаданные и сообщение ошибки. */
static int lower(const char *text, FILE *output, FirAbcSourceUnit *unit,
    FirAbcClassSource *declarations, char *error, size_t capacity)
{
    FILE *source = fir_temporary();
    FirSourceDiagnostic diagnostic = {0};
    if (!source)
    {
        return 0;
    }
    const int ok = fputs(text, source) >= 0 && !fseek(source, 0, SEEK_SET) &&
        fir_source_abc_class(source, output, unit, declarations, error, capacity, &diagnostic);
    fclose(source);
    return ok;
}


/* EN: Rewind borrowed FIR and count returns of explicit undefined in its verified graph.
 * RU: Перемотать заимствованный FIR и сосчитать возвраты undefined в проверенном графе. */
static int undefined_returns(FILE *input, FirModule *module, char *error, size_t capacity,
    unsigned expected)
{
    if (fseek(input, 0, SEEK_SET) || !fir_parse(input, module, error, capacity) ||
        !fir_verify(module, error, capacity))
    {
        return 0;
    }
    unsigned count = 0;
    for (int i = 0; i < module->count; ++i)
    {
        const FirInstruction *ins = &module->instructions[i];
        if (ins->op == O_RETURN && ins->a >= 0)
        {
            const FirInstruction *value = &module->instructions[module->values[ins->a].definition];
            if (value->op == O_ABC_NULLISH && !strcmp(value->text, "undefined"))
            {
                ++count;
            }
        }
    }
    return count == expected;
}


/* EN: Check a defaulted wildcard formal, bare return and fallthrough from borrowed source.
 * RU: Сверить параметр с умолчанием, пустой возврат и выход в конце заимствованного исходника. */
static int package_function(FILE *output, FirModule *module, char *error, size_t capacity)
{
    FirAbcSourceUnit unit = {0};
    const char *text = "package demo { public function choose(value = false) {"
        "if (value) { return; } } }";
    return lower(text, output, &unit, NULL, error, capacity) &&
        unit.parameters == 1 && unit.parameter_types[0].kind == T_ANY && !unit.result_is_void &&
        unit.result.kind == T_ANY && unit.optional_parameters == 1 &&
        unit.parameter_defaults[0].kind == FIR_ABC_DEFAULT_FALSE &&
        undefined_returns(output, module, error, capacity, 2);
}


/* EN: Check method, setter and constructor defaults in a single borrowed class.
 * RU: Сверить типы метода, сеттера и конструктора в одном заимствованном классе. */
static int class_signatures(FILE *output, FirModule *module, char *error, size_t capacity)
{
    FirAbcSourceUnit unit = {0};
    FirAbcClassSource declarations = {0};
    const char *text = "package demo { public class Example { public function Example(value = null) {}"
        "public function read() { return; } public function set amount(next) {} } }";
    const int ok = lower(text, output, &unit, &declarations, error, capacity) &&
        declarations.constructor && declarations.constructor_parameters == 1 &&
        declarations.constructor_types[0].kind == T_ANY &&
        declarations.constructor_defaults.count == 1 &&
        declarations.constructor_defaults.values[0].kind == FIR_ABC_DEFAULT_NULL &&
        declarations.count == 2 && declarations.members[0].type.kind == T_ANY &&
        declarations.members[0].body &&
        undefined_returns(declarations.members[0].body, module, error, capacity, 1) &&
        declarations.members[1].type.kind == T_VOID &&
        declarations.members[1].parameter_types[0].kind == T_ANY;
    fir_abc_class_dispose(&declarations);
    return ok;
}


/* EN: Check that the implicit visibility before asinc leaves the task prefix
 * for the method parser, preserving the package launcher and private worker.
 * RU: Проверить, что неявная видимость оставляет префикс asinc разбору метода
 * и сохраняет метод запуска в пакете и закрытый рабочий метод. */
static int implicit_asinc_visibility(char *error, size_t capacity)
{
    FirAbcSourceUnit unit = {0};
    FirAbcClassSource declarations = {0};
    FILE *output = fir_temporary();
    const char *text = "package demo { public class Example {"
        "asinc function compute():int { return 7; } } }";
    const int ok = output && lower(text, output, &unit, &declarations, error, capacity) &&
        declarations.count == 2 && !strcmp(declarations.members[0].name, "compute") &&
        declarations.members[0].visibility == FIR_ABC_INTERNAL &&
        declarations.members[0].body && declarations.members[1].visibility == FIR_ABC_PRIVATE &&
        declarations.members[1].body;
    fir_abc_class_dispose(&declarations);
    if (output)
    {
        fclose(output);
    }
    return ok;
}


/* EN: Accept a namespace qualifier even if its spelling is a shared Limbo token.
 * RU: Принять имя пространства, даже если общий сканер считает его лексемой Limbo. */
static int shared_namespace_qualifier(char *error, size_t capacity)
{
    FirAbcSourceUnit unit = {0};
    FirAbcClassSource declarations = {0};
    FILE *output = fir_temporary();
    const char *text = "package demo { public class Example {"
        "namespace value = \"urn:members\"; value function read():int { return 7; } } }";
    const int ok = output && lower(text, output, &unit, &declarations, error, capacity) &&
        declarations.count == 1 && strstr(declarations.members[0].name, "urn:members") &&
        declarations.members[0].body;
    fir_abc_class_dispose(&declarations);
    if (output)
    {
        fclose(output);
    }
    return ok;
}


/* EN: Lower nested collection literals and verify the printed FIR can be read back.
 * RU: Понизить вложенные литералы коллекций и проверить чтение напечатанного FIR. */
static int literal_roundtrip(FirModule *module, char *error, size_t capacity)
{
    FirAbcSourceUnit unit = {0};
    FILE *lowered = fir_temporary();
    FILE *printed = fir_temporary();
    const char *text = "package demo { public function choose() { return [1,,{key: []},{}]; } }";
    const int ok = lowered && printed &&
        lower(text, lowered, &unit, NULL, error, capacity) &&
        !fseek(lowered, 0, SEEK_SET) && fir_parse(lowered, module, error, capacity) &&
        fir_verify(module, error, capacity) && fir_print(printed, module) &&
        !fseek(printed, 0, SEEK_SET) && fir_parse(printed, module, error, capacity) &&
        fir_verify(module, error, capacity);
    if (lowered)
    {
        fclose(lowered);
    }
    if (printed)
    {
        fclose(printed);
    }
    return ok;
}


/* EN: Require the expected diagnostic and an empty output for invalid source.
 * RU: Потребовать указанную диагностику и пустой вывод при ошибке исходника. */
static int rejects(const char *text, const char *message)
{
    FirAbcSourceUnit unit = {0};
    FILE *output = fir_temporary();
    char error[512] = "";
    if (!output)
    {
        return 0;
    }
    const int ok = !lower(text, output, &unit, NULL, error, sizeof(error)) &&
        strstr(error, message) != NULL && !ftell(output);
    fclose(output);
    return ok;
}


/* EN: Exercise successful and rejected units and release compiler scratch before returning.
 * RU: Проверить принятые и отклонённые единицы и освободить временные данные компилятора. */
int main(void)
{
    FirModule *module = malloc(sizeof(*module));
    FILE *function = fir_temporary();
    FILE *klass = fir_temporary();
    char error[512] = "";
    const int ok = module && function && klass &&
        package_function(function, module, error, sizeof(error)) &&
        class_signatures(klass, module, error, sizeof(error)) &&
        implicit_asinc_visibility(error, sizeof(error)) &&
        shared_namespace_qualifier(error, sizeof(error)) &&
        literal_roundtrip(module, error, sizeof(error)) &&
        rejects("package demo { bogus public function unused():void {} }", "public") &&
        rejects("package demo { public function typed():Number {} }",
            "may finish without returning its declared value") &&
        rejects("package demo { public function typed():Number { return; } }",
            "requires a return value") &&
        rejects("package demo { public function typed():void { return 1; } }",
            "void method cannot return a value") &&
        rejects("package demo { public function typed(first = null, second) {} }",
            "required AS3 parameter follows an optional parameter");
    if (function)
    {
        fclose(function);
    }
    if (klass)
    {
        fclose(klass);
    }
    free(module);
    if (!ok)
    {
        fprintf(stderr, "AS3 signature checks failed: %s\n", error);
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
