/* Copyright (c) 2026 bhgv
 * EN: Check source scopes, catalog imports, namespaces and task captures.
 * RU: Проверить области исходника, импорт из каталога, пространства имён и захваты задач.
 */
#include "frontend.h"
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                \
    do                                                                  \
    {                                                                   \
        if (!(condition))                                               \
        {                                                               \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 0;                                                   \
        }                                                               \
    } while (0) /* Return failure from the current test on a false condition. */

static const char source[] = /* Separate package, external names and nested scopes in one unit. */
    "package data { public class A {} }\n"
    "package demo {\n"
    "  import data /* package trivia */ . A;\n"
    "  import flash.display.Sprite; import one.*; import two.*; import sdk.NoSuch;\n"
    "  public namespace feature = 'urn:as3'; namespace alias = feature;\n"
    "  use namespace alias;\n"
    "  public class Main extends Sprite {\n"
    "    feature var shared:int = 1;\n"
    "    function read(p:A, ...extra):void {\n"
    "      const task = asinc { shared; alias::shared; local; p; missing; };\n"
    "      var local:int = 0;\n"
    "      try { throw p; } catch (problem:Error) {\n"
    "        var fn = function rec() { return [rec, problem, local]; };\n"
    "      }\n"
    "      { const inner:int = 2; } inner;\n"
    "      with (p) { scratch; }\n"
    "      var entry:Entry, alternate:Widget, unknown:NoSuch;\n"
    "      var \\u0066irst:int = 0; first;\n"
    "      this; super;\n"
    "    }\n"
    "  }\n"
    "}\n";

static const char *const catalog[] = /* Names served by the test callback, indexed from zero. */
{
    "flash.display.Sprite",
    "Error",
    "int",
    "one.Entry",
    "two.Entry",
    "two.Widget"
};


/* EN: Match a borrowed name against the fixture catalog and return its index.
 * RU: Сопоставить заимствованное имя с каталогом примера и вернуть индекс. */
static int external(void *user, const char *name, size_t *definition)
{
    size_t *calls = user;
    ++*calls;
    for (size_t i = 0; i < sizeof(catalog) / sizeof(*catalog); ++i)
    {
        if (!strcmp(catalog[i], name))
        {
            *definition = i;
            return 1;
        }
    }
    return 0;
}


/* EN: Find a syntax node by its kind and exact range, or return AS3_SYNTAX_NONE.
 * RU: Найти узел по виду и точному диапазону либо вернуть AS3_SYNTAX_NONE. */
static size_t site(const As3Program *program, As3SyntaxKind kind, const char *range)
{
    const size_t size = strlen(range);
    for (size_t i = 0; i < program->syntax.count; ++i)
    {
        const As3SyntaxNode *node = &program->syntax.items[i];
        if (node->kind == kind && node->end - node->begin == size && !memcmp(source + node->begin, range, size))
        {
            return i;
        }
    }
    return AS3_SYNTAX_NONE;
}


/* EN: Compare the binding at index with the expected kind and target.
 * RU: Сверить привязку по индексу с ожидаемыми видом и целью. */
static int bound(const As3Program *program, size_t index, As3BindingKind kind, size_t target)
{
    return index < program->syntax.count && program->bindings[index].kind == kind &&
           program->bindings[index].target == target;
}


/* EN: Verify package aliases, explicit imports and unique or ambiguous wildcard hits.
 * RU: Проверить полные имена пакетов, явный импорт и однозначный либо неоднозначный поиск по звёздочке. */
static int check_imports(const As3Program *program)
{
    const size_t class_a = site(program, AS3_NODE_CLASS, "class A {}");
    const size_t import_a = site(program, AS3_NODE_IMPORT, "import data /* package trivia */ . A;");
    const size_t imported_a = site(program, AS3_NODE_QUALIFIED_NAME, "A");
    const size_t base = site(program, AS3_NODE_QUALIFIED_NAME, "Sprite");
    CHECK(bound(program, import_a, AS3_BINDING_LOCAL, class_a));
    CHECK(bound(program, imported_a, AS3_BINDING_LOCAL, class_a));
    CHECK(program->bindings[imported_a].via == import_a);
    CHECK(bound(program, base, AS3_BINDING_EXTERNAL, 0));
    const size_t ambiguous = site(program, AS3_NODE_QUALIFIED_NAME, "Entry");
    const size_t wildcard = site(program, AS3_NODE_QUALIFIED_NAME, "Widget");
    CHECK(bound(program, ambiguous, AS3_BINDING_AMBIGUOUS, AS3_SYNTAX_NONE));
    CHECK(bound(program, wildcard, AS3_BINDING_EXTERNAL, 5));
    CHECK(program->bindings[wildcard].via == site(program, AS3_NODE_IMPORT, "import two.*;"));
    const size_t missing = site(program, AS3_NODE_QUALIFIED_NAME, "NoSuch");
    CHECK(bound(program, missing, AS3_BINDING_UNRESOLVED, AS3_SYNTAX_NONE));
    CHECK(program->bindings[missing].via == site(program, AS3_NODE_IMPORT, "import sdk.NoSuch;"));
    return 1;
}


/* EN: Verify namespace aliases, class receiver links and lexical task and closure captures.
 * RU: Проверить псевдонимы пространств, ссылки получателей, захваты задачи и замыкания. */
static int check_scopes(const As3Program *program)
{
    const size_t ns = site(program, AS3_NODE_NAMESPACE, "namespace feature = 'urn:as3';");
    const size_t member = site(program, AS3_NODE_VARIABLE, "shared:int = 1");
    CHECK(bound(program, site(program, AS3_NODE_USE_NAMESPACE, "use namespace alias;"), AS3_BINDING_LOCAL, ns));
    CHECK(bound(program, member, AS3_BINDING_DECLARED, member));
    CHECK(program->bindings[member].via == ns);
    CHECK(bound(program, site(program, AS3_NODE_NAME, "shared"), AS3_BINDING_LOCAL, member));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "alias::shared"), AS3_BINDING_LOCAL, member));
    const size_t local = site(program, AS3_NODE_VARIABLE, "local:int = 0");
    const size_t parameter = site(program, AS3_NODE_PARAMETER, "p:A");
    CHECK(bound(program, site(program, AS3_NODE_NAME, "local"), AS3_BINDING_CAPTURE, local));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "p"), AS3_BINDING_CAPTURE, parameter));
    const size_t closure = site(program, AS3_NODE_CLOSURE, "function rec() { return [rec, problem, local]; }");
    const size_t catch_site = site(program, AS3_NODE_CATCH,
        "catch (problem:Error) {\n        var fn = function rec() { return [rec, problem, local]; };\n      }");
    CHECK(bound(program, site(program, AS3_NODE_NAME, "problem"), AS3_BINDING_CAPTURE, catch_site));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "rec"), AS3_BINDING_LOCAL, closure));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "inner"), AS3_BINDING_LOCAL,
                site(program, AS3_NODE_VARIABLE, "inner:int = 2")));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "first"), AS3_BINDING_LOCAL,
                site(program, AS3_NODE_VARIABLE, "\\u0066irst:int = 0")));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "scratch"), AS3_BINDING_DYNAMIC, AS3_SYNTAX_NONE));
    CHECK(bound(program, site(program, AS3_NODE_NAME, "missing"), AS3_BINDING_UNRESOLVED, AS3_SYNTAX_NONE));
    const size_t self = site(program, AS3_NODE_NAME, "this");
    CHECK(self < program->syntax.count && program->bindings[self].kind == AS3_BINDING_RECEIVER);
    CHECK(bound(program, site(program, AS3_NODE_NAME, "super"), AS3_BINDING_RECEIVER, program->bindings[self].target));
    return 1;
}


/* EN: Check ownership and the empty program contract through a rejected and then valid input.
 * RU: Проверить владение и пустую программу на ошибочном, затем корректном входе. */
static int check_recovery(void)
{
    As3Program program = {0};
    As3Diagnostic diagnostic;
    CHECK(!as3_bind_program("var x:", 6, NULL, &program, &diagnostic));
    CHECK(diagnostic.message[0] && !program.bindings && !program.syntax.items);
    CHECK(as3_bind_program(NULL, 0, NULL, &program, &diagnostic));
    const int empty = !program.bindings && !program.syntax.count && program.syntax.first_root == AS3_SYNTAX_NONE;
    as3_program_free(&program);
    return empty;
}


/* EN: Bind the fixture and run scope and import checks before releasing the program.
 * RU: Связать имена примера, проверить области и импорт, затем освободить программу. */
int main(void)
{
    size_t calls = 0;
    const As3BindingOptions options = {external, &calls};
    As3Program program = {0};
    As3Diagnostic diagnostic;
    if (!as3_bind_program(source, sizeof(source) - 1, &options, &program, &diagnostic))
    {
        fprintf(stderr, "%d:%d: %s\n", diagnostic.line, diagnostic.column, diagnostic.message);
        return EXIT_FAILURE;
    }
    const int passed = check_imports(&program) && check_scopes(&program) && calls;
    as3_program_free(&program);
    return passed && check_recovery() ? EXIT_SUCCESS : EXIT_FAILURE;
}
