# as3_collect_syntax

[Русский](as3_collect_syntax.ru.md) · [Frontend](README.md) · [Implementation](declarations.c)

Include `frontend.h` and link the C99 target `as3_frontend`.

```c
int as3_collect_syntax(const void *data, size_t size, As3SyntaxTree *out,
                       As3Diagnostic *diagnostic);
```

The function parses `size` UTF-8 bytes from `data`. Pass a fresh or freed
`out` and optionally an `As3Diagnostic`. A null input is valid for zero bytes.
An accepted parse returns 1 and publishes an owned tree. Rejection returns 0,
clears the output and reports the first diagnostic when supplied. Code `-5`
reports allocation failure or the 262,144-node limit. The parser also applies
its regular 2 MiB input, recursion and work limits.

`first_root`, `first_child` and `next_sibling` traverse the roots and children
in source order. `AS3_SYNTAX_NONE` marks the end of each list and a missing
parent. A node's index in `items` can precede its parent. All spans are byte
offsets into the input, with an inclusive start and exclusive end. The optional
`token` and `token_size` identify a name, operator or other token listed in
`frontend.h`. A compound import name can include intervening trivia. ASI
ends a statement at the last consumed token. An array elision has a zero-width
span at the comma that ends the elided element.

The call borrows source bytes during parsing and keeps only offsets. Keep the
source if you need to display or compare the recorded spelling. Release the
owned tree with [as3_syntax_free](as3_syntax_free.md). Serialize the call with
other calls to the AS3 parser. Collection is synchronous.

```c
static const char data[] = "trace(1 + 2 * 3);";
As3SyntaxTree tree = {0};
As3Diagnostic diagnostic;
if (as3_collect_syntax(data, sizeof data - 1, &tree, &diagnostic))
{
    for (size_t i = tree.first_root; i != AS3_SYNTAX_NONE;
         i = tree.items[i].next_sibling)
    {
        const As3SyntaxNode *statement = &tree.items[i];
        fwrite(data + statement->begin, 1, statement->end - statement->begin, stdout);
    }
}
else
{
    fprintf(stderr, "%s\n", diagnostic.message);
}
as3_syntax_free(&tree);
```

The loop prints the full expression statement, including its semicolon.
Its first child is a call with a callee and one argument. That argument is
an addition whose right child is a multiplication.
[Test](tests/syntax_tree.c) · [Declaration-only API](as3_collect_declarations.md)
