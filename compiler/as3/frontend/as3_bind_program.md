# as3_bind_program

[Русский](as3_bind_program.ru.md) · [Frontend](README.md) · [Implementation](binding.c)

Include `frontend.h` and link the C99 target `as3_frontend`.

```c
int as3_bind_program(const void *data, size_t size, const As3BindingOptions *options,
                     As3Program *out, As3Diagnostic *diagnostic);
```

Pass `size` UTF-8 bytes from `data` and a fresh or freed `out`.
The function parses one source file and publishes its syntax tree with a
binding record at each node index. Pass null for `options` for source-only
lookup. To include a library catalog, set `options->resolve` and supply an
optional `options->user` pointer. The callback receives a borrowed,
NUL-terminated qualified name with normalized identifier escapes and no
trivia. Return 1 and write a stable catalog ID other than `AS3_SYNTAX_NONE`
for a match, or return 0 for an absent definition. Catalog IDs and source
node indices use separate binding kinds.

The model records file, package, class, callable, catch, block and `with`
scopes. Local variables are hoisted to their declaration frame. A name in
a nested function or task can identify the outer callable's declaration
as a capture. Named imports and wildcard matches carry the import site in
`via`. Source-declared namespaces support explicit prefixes, `use namespace`
and aliases to other source namespaces. The model also distinguishes
unresolved, ambiguous and runtime lookups.

Return value 1 means syntax and binding collection succeeded. Check individual
binding kinds before using their targets. Member selection from receiver types,
access checks, namespace URI identity across compilation units and the
validity of uses in the target ABI belong to subsequent compiler passes.
On syntax, resource or allocation failure, the function returns 0, leaves
`out` empty and fills the optional diagnostic. Allocation failure uses
code `-5`.

The call is synchronous. Serialize it with other AS3 parser calls.
The source and callback data are borrowed during the call. Keep the input
separately to read source spans. Release the owned result with
[as3_program_free](as3_program_free.md).

```c
static const char data[] = "function f(x:int):int { return x; }";
As3Program program = {0};
As3Diagnostic diagnostic;
if (as3_bind_program(data, sizeof data - 1, NULL, &program, &diagnostic))
{
    for (size_t i = 0; i < program.syntax.count; ++i)
    {
        const As3Binding *binding = &program.bindings[i];
        if (program.syntax.items[i].kind == AS3_NODE_NAME && binding->kind == AS3_BINDING_LOCAL)
        {
            const As3SyntaxNode *definition = &program.syntax.items[binding->target];
            fwrite(data + definition->token, 1, definition->token_size, stdout);
        }
    }
}
else
{
    fprintf(stderr, "%s\n", diagnostic.message);
}
as3_program_free(&program);
```

The model points the reference in `return x` to the parameter definition.
The loop prints the parameter name `x`. A catalog can also supply the
two references to the type `int`.
[Binding test](tests/binding.c) · [Syntax tree](as3_collect_syntax.md)
