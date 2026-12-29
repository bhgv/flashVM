/* Copyright (c) 2026 bhgv
 * EN: Check AST source spans, precedence, hierarchy and collector recovery.
 * RU: Проверить диапазоны AST, приоритеты, иерархию и восстановление сборщика.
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

static const char source[] = /* UTF-8 and ASI are intentional here. */
    "package p { import p.q.Foo; function runner(a:int):void {\n"
    "var é:int=1 + 2 * 3 - 4;\n"
    "if (a) { é = -é } else é = new Foo().value[2];\n"
    "try { throw <x>{é + 1}</x>; } catch (e:Error) { return; }\n"
    "var tail:Array = [1,, /foo/i, ];\n"
    "for (var key in tail) { é++; }\n"
    "é = a = key ? 1 : 2;\n"
    "do { xml.@[key]; } while (a);\n"
    "a?.child ?? é ?? 0;\n"
    "}}";


/* EN: Borrow node at index in tree, or return null if it is absent.
 * RU: Получить узел дерева по индексу либо null при его отсутствии. */
static const As3SyntaxNode *node(const As3SyntaxTree *tree, size_t index)
{
    return index < tree->count ? &tree->items[index] : NULL;
}


/* EN: Borrow the first child of parent in tree.
 * RU: Получить первого потомка parent из дерева. */
static const As3SyntaxNode *child(const As3SyntaxTree *tree, const As3SyntaxNode *parent)
{
    return parent ? node(tree, parent->first_child) : NULL;
}


/* EN: Borrow the next sibling of current in tree.
 * RU: Получить следующий соседний узел для current из дерева. */
static const As3SyntaxNode *next(const As3SyntaxTree *tree, const As3SyntaxNode *current)
{
    return current ? node(tree, current->next_sibling) : NULL;
}


/* EN: Compare the exact source span and grammatical kind of current with text and kind.
 * RU: Сравнить точный диапазон исходника и вид узла current с text и kind. */
static int span(const As3SyntaxNode *current, As3SyntaxKind kind, const char *text)
{
    const size_t size = strlen(text);
    return current && current->kind == kind && current->end == current->begin + size &&
           current->end < sizeof(source) && !memcmp(source + current->begin, text, size);
}


/* EN: Compare the optional recorded token of current with text.
 * RU: Сравнить необязательный записанный токен узла current со строкой text. */
static int token(const As3SyntaxNode *current, const char *text)
{
    const size_t size = strlen(text);
    return current && current->token_size == size && current->token + size < sizeof(source) &&
           !memcmp(source + current->token, text, size);
}


/* EN: Validate all links and ranges against source. Check one incoming sibling or parent edge per node.
 * RU: Сверить ссылки и диапазоны с source. Проверить одно входящее ребро для каждого узла. */
static int validate(const As3SyntaxTree *tree)
{
    size_t reached = 0;
    for (size_t parent = 0; parent <= tree->count; ++parent)
    {
        const As3SyntaxNode *owner = node(tree, parent);
        const size_t expected = owner ? parent : AS3_SYNTAX_NONE;
        size_t index = owner ? owner->first_child : tree->first_root;
        size_t prior_end = owner ? owner->begin : 0;
        const size_t end = owner ? owner->end : sizeof(source) - 1;
        while (index != AS3_SYNTAX_NONE)
        {
            const As3SyntaxNode *current = node(tree, index);
            CHECK(current && index != parent && current->parent == expected);
            CHECK(current->begin >= prior_end && current->begin <= current->end && current->end <= end);
            CHECK(!current->token_size || (current->token >= current->begin &&
                  current->token <= current->end && current->token_size <= current->end - current->token));
            CHECK(++reached <= tree->count);
            prior_end = current->end;
            index = current->next_sibling;
        }
    }
    CHECK(reached == tree->count);
    return 1;
}


/* EN: Verify precedence, right-associative assignment and UTF-8 declaration tokens in tree.
 * RU: Проверить приоритеты, правую ассоциативность присваивания и токены UTF-8 в дереве. */
static int check_expression(const As3SyntaxTree *tree, const As3SyntaxNode *body)
{
    const As3SyntaxNode *group = child(tree, body);
    const As3SyntaxNode *binding = child(tree, group);
    const As3SyntaxNode *type = child(tree, binding);
    const As3SyntaxNode *minus = next(tree, type);
    const As3SyntaxNode *plus = child(tree, minus);
    const As3SyntaxNode *two = next(tree, child(tree, plus));
    CHECK(span(group, AS3_NODE_VARIABLE_GROUP, "var é:int=1 + 2 * 3 - 4") && token(group, "var"));
    CHECK(token(binding, "é") && binding->token_size == 2 && span(type, AS3_NODE_TYPE, "int"));
    CHECK(span(minus, AS3_NODE_BINARY, "1 + 2 * 3 - 4") && token(minus, "-"));
    CHECK(span(plus, AS3_NODE_BINARY, "1 + 2 * 3") && token(plus, "+"));
    CHECK(span(child(tree, plus), AS3_NODE_LITERAL, "1"));
    CHECK(span(two, AS3_NODE_BINARY, "2 * 3") && token(two, "*"));
    CHECK(span(next(tree, plus), AS3_NODE_LITERAL, "4"));
    const As3SyntaxNode *branch = next(tree, group);
    const As3SyntaxNode *guard = next(tree, branch);
    const As3SyntaxNode *array_group = next(tree, guard);
    const As3SyntaxNode *loop = next(tree, array_group);
    const As3SyntaxNode *statement = next(tree, loop);
    const As3SyntaxNode *outer = child(tree, statement);
    const As3SyntaxNode *inner = next(tree, child(tree, outer));
    const As3SyntaxNode *conditional = next(tree, child(tree, inner));
    CHECK(span(outer, AS3_NODE_ASSIGNMENT, "é = a = key ? 1 : 2"));
    CHECK(span(inner, AS3_NODE_ASSIGNMENT, "a = key ? 1 : 2"));
    CHECK(span(conditional, AS3_NODE_CONDITIONAL, "key ? 1 : 2") && token(conditional, "?"));
    return 1;
}


/* EN: Verify statement nesting, implicit termination, constructor arguments and E4X interpolation.
 * RU: Проверить вложенность операторов, ASI, аргументы конструктора и подстановку E4X. */
static int check_statements(const As3SyntaxTree *tree, const As3SyntaxNode *body)
{
    const As3SyntaxNode *branch = next(tree, child(tree, body));
    const As3SyntaxNode *condition = child(tree, branch);
    const As3SyntaxNode *yes = next(tree, condition);
    const As3SyntaxNode *no = next(tree, yes);
    CHECK(branch && branch->kind == AS3_NODE_IF && span(condition, AS3_NODE_NAME, "a"));
    CHECK(span(child(tree, yes), AS3_NODE_EXPRESSION_STATEMENT, "é = -é"));
    CHECK(span(no, AS3_NODE_EXPRESSION_STATEMENT, "é = new Foo().value[2];"));
    const As3SyntaxNode *assignment = child(tree, no);
    const As3SyntaxNode *subscript = next(tree, child(tree, assignment));
    const As3SyntaxNode *member = child(tree, subscript);
    const As3SyntaxNode *constructor = child(tree, member);
    CHECK(span(subscript, AS3_NODE_SUBSCRIPT, "new Foo().value[2]"));
    CHECK(span(member, AS3_NODE_MEMBER, "new Foo().value"));
    CHECK(span(constructor, AS3_NODE_NEW, "new Foo()") && token(constructor, "new"));
    CHECK(span(child(tree, constructor), AS3_NODE_NAME, "Foo"));
    const As3SyntaxNode *guard = next(tree, branch);
    const As3SyntaxNode *protected_block = child(tree, guard);
    const As3SyntaxNode *xml = child(tree, child(tree, protected_block));
    CHECK(span(xml, AS3_NODE_XML, "<x>{é + 1}</x>"));
    CHECK(span(child(tree, xml), AS3_NODE_BINARY, "é + 1"));
    CHECK(token(next(tree, protected_block), "e"));
    const As3SyntaxNode *array_group = next(tree, guard);
    const As3SyntaxNode *array_binding = child(tree, array_group);
    const As3SyntaxNode *array = next(tree, child(tree, array_binding));
    CHECK(span(array, AS3_NODE_ARRAY, "[1,, /foo/i, ]"));
    const As3SyntaxNode *hole = next(tree, child(tree, array));
    CHECK(span(hole, AS3_NODE_ARRAY_HOLE, ""));
    CHECK(span(next(tree, hole), AS3_NODE_LITERAL, "/foo/i"));
    const As3SyntaxNode *loop = next(tree, array_group);
    const As3SyntaxNode *initializer = child(tree, loop);
    CHECK(span(initializer, AS3_NODE_FOR_INITIALIZER, "var key"));
    CHECK(span(next(tree, initializer), AS3_NODE_FOR_ITERABLE, "tail"));
    const As3SyntaxNode *post_loop = next(tree, next(tree, loop));
    const As3SyntaxNode *selection = child(tree, child(tree, child(tree, post_loop)));
    const As3SyntaxNode *selector = next(tree, child(tree, selection));
    CHECK(span(post_loop, AS3_NODE_DO, "do { xml.@[key]; } while (a);"));
    const As3SyntaxNode *fallback = child(tree, next(tree, post_loop));
    const As3SyntaxNode *first = child(tree, fallback);
    const As3SyntaxNode *optional = child(tree, first);
    CHECK(span(fallback, AS3_NODE_BINARY, "a?.child ?? é ?? 0") && token(fallback, "??"));
    CHECK(span(first, AS3_NODE_BINARY, "a?.child ?? é") && token(first, "??"));
    CHECK(span(optional, AS3_NODE_MEMBER, "a?.child") && token(optional, "?."));
    CHECK(span(next(tree, optional), AS3_NODE_NAME, "é"));
    CHECK(span(selector, AS3_NODE_SELECTOR, "@[key]"));
    CHECK(span(child(tree, selector), AS3_NODE_NAME, "key"));
    return 1;
}


/* EN: Exceed the syntax node limit with valid input, then confirm normal parsing can resume.
 * RU: Превысить предел дерева на корректном тексте и проверить последующий разбор. */
static int check_limit(void)
{
    const size_t count = 140000;
    char *text = malloc(count * 2);
    As3Diagnostic diagnostic;
    As3SyntaxTree tree = {0};
    CHECK(text);
    for (size_t i = 0; i < count; ++i)
    {
        text[i * 2] = 'x';
        text[i * 2 + 1] = ';';
    }
    const int accepted = as3_collect_syntax(text, count * 2, &tree, &diagnostic);
    free(text);
    const int empty = !tree.items && !tree.count && tree.first_root == AS3_SYNTAX_NONE;
    as3_syntax_free(&tree);
    CHECK(!accepted && empty && diagnostic.code == -5);
    CHECK(!as3_collect_syntax("function f(", 11, &tree, &diagnostic));
    CHECK(!tree.items && !tree.count && diagnostic.message[0]);
    CHECK(as3_collect_syntax(NULL, 0, &tree, NULL));
    CHECK(!tree.items && !tree.count && tree.first_root == AS3_SYNTAX_NONE);
    as3_syntax_free(&tree);
    return 1;
}


/* EN: Collect the fixture, run its AST checks and release it before testing recovery.
 * RU: Собрать дерево примера, проверить его и освободить перед проверкой восстановления. */
int main(void)
{
    As3Diagnostic diagnostic;
    As3SyntaxTree tree = {0};
    if (!as3_collect_syntax(source, sizeof(source) - 1, &tree, &diagnostic))
    {
        fprintf(stderr, "%d:%d: %s\n", diagnostic.line, diagnostic.column, diagnostic.message);
        return EXIT_FAILURE;
    }
    const As3SyntaxNode *root = node(&tree, tree.first_root);
    const As3SyntaxNode *import = next(&tree, child(&tree, root));
    const As3SyntaxNode *function = next(&tree, import);
    const As3SyntaxNode *parameter = child(&tree, function);
    const As3SyntaxNode *body = next(&tree, next(&tree, parameter));
    const int passed = validate(&tree) && token(root, "p") && token(import, "p.q.Foo") &&
                       token(function, "runner") && token(parameter, "a") &&
                       check_expression(&tree, body) && check_statements(&tree, body);
    as3_syntax_free(&tree);
    return passed && check_limit() ? EXIT_SUCCESS : EXIT_FAILURE;
}
