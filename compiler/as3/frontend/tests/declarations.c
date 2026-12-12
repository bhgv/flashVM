/* Copyright (c) 2026 bhgv
 * EN: Verify that the Coco/R declaration tree reports source names, ranges and lexical parents.
 * RU: Проверить имена, диапазоны и лексических родителей в дереве Coco/R.
 */
#include "frontend.h"
#include <stdio.h>
#include <string.h>

static const char Source[] =
    "package demo.deep { import a.b.*; namespace channel; public class C {"
    "var x:int=1, y:uint; public function get extent():int { const κ:int=2; return κ; } }"
    " public interface I { function set extent(v:int):void; } }"; /* Valid nested declarations. */


/* EN: Match one declaration's name span, kind and lexical parent to the expected source.
 * RU: Сверить диапазон имени, вид и лексического родителя с ожидаемыми. */
static int matches(const As3Declaration *decl, As3DeclarationKind kind, const char *name, size_t parent)
{
    const size_t length = strlen(name);
    return decl->kind == kind && decl->parent == parent && decl->name_size == length &&
        decl->begin <= decl->name && decl->name <= decl->end && decl->end < sizeof(Source) &&
        length <= decl->end - decl->name && !memcmp(Source + decl->name, name, length);
}


/* EN: Check one complete tree and verify malformed or later input is isolated.
 * RU: Проверить полное дерево и изоляцию повреждённого и последующего входа. */
int main(void)
{
    As3Declarations declarations = {0, 0};
    As3Diagnostic diagnostic;
    const int accepted = as3_collect_declarations(Source, sizeof(Source) - 1, &declarations, &diagnostic);
    int passed = accepted && declarations.count == 10;
    if (passed)
    {
        const As3Declaration *item = declarations.items;
        passed = matches(item + 0, AS3_DECL_PACKAGE, "demo.deep", AS3_DECL_NO_PARENT) &&
            matches(item + 1, AS3_DECL_IMPORT, "a.b.*", 0) &&
            matches(item + 2, AS3_DECL_NAMESPACE, "channel", 0) &&
            matches(item + 3, AS3_DECL_CLASS, "C", 0) &&
            matches(item + 4, AS3_DECL_VARIABLE, "x", 3) &&
            matches(item + 5, AS3_DECL_VARIABLE, "y", 3) &&
            matches(item + 6, AS3_DECL_FUNCTION, "extent", 3) &&
            matches(item + 7, AS3_DECL_VARIABLE, "κ", 6) &&
            matches(item + 8, AS3_DECL_INTERFACE, "I", 0) &&
            matches(item + 9, AS3_DECL_FUNCTION, "extent", 8) &&
            item[0].begin == 0 && item[0].end == sizeof(Source) - 1;
    }
    if (!passed)
    {
        fprintf(stderr, "Declaration tree differs (%zu items) %s\n", declarations.count, diagnostic.message);
    }
    as3_declarations_free(&declarations);
    if (!passed || as3_collect_declarations("class C {", 9, &declarations, &diagnostic) ||
        declarations.items || declarations.count || !diagnostic.message[0])
    {
        return 1;
    }
    passed = as3_collect_declarations("package {}", 10, &declarations, NULL) && declarations.count == 1 &&
        declarations.items[0].name_size == 0 && declarations.items[0].parent == AS3_DECL_NO_PARENT;
    as3_declarations_free(&declarations);
    return passed ? 0 : 1;
}
