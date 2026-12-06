# Coco/R for ActionScript

[Русский](README.ru.md) · [Workspace tools](../README.md)

`cocor-as` takes a Coco/R attributed grammar and emits a scanner and LL(1) parser as ActionScript source. Use it to embed a parser and application-specific semantic actions in a SWF. The [driver](main.c) uses the grammar frontend, DFA and symbol sets of the pinned [Coco/R SDK](../coco-r-limbo/README.md). The [emitter](emit.c) preserves target-language actions and gives each parse its own state.

## Build and run the declaration example

From the repository root, with CMake 3.10 or later and a C99 compiler:

```sh
bash ./build-workspace.sh --backend cmake --projects cocor-as --tests
out/cocor-as/cocor-as --as2 out/cocor-as/examples/bindings.atg > BindingsParser.as
node out/cocor-as/tests/smoke.js out/cocor-as/cocor-as out/cocor-as/examples/bindings.atg
```

The [grammar](examples/bindings.atg) recognizes declarations such as `var item:Thing;`. Its scanner recognizes identifiers and nested comments. A production captures two matched token spellings. After the semicolon, it calls `actions.declare("item", "Thing")`. The smoke test checks two declarations, nested comments and a diagnostic for malformed input in the common AS1/AS2 syntax subset. It also checks the AS3 entry point.

## Command and generated entry points

`cocor-as --as1|--as2|--as3 grammar.atg` takes exactly one profile and a grammar file. Write stdout to the desired `.as` file. Exit status is `0` for generated source, `1` for an invalid grammar, or `2` for usage or I/O errors. Diagnostics use stderr. The [scanner template](runtime.as.in) is embedded in the generator.

| Target | Entry point for `COMPILER Bindings` |
| --- | --- |
| AS1 or AS2 | `BindingsParse(source, actions)` |
| AS3 | `BindingsParser.parse(source, actions)` |

`source` is a string in the grammar's byte character profile (code units 0–255). `actions` is an application-provided object or `null` for grammars that require none. The generated parser returns an array of diagnostics, each `[offset, line, column, actual, expected]`. `offset` is zero-based, lines and columns are one-based, and token `0` is EOF. Actions execute on the caller's thread and may run during recovery. Use the returned errors when deciding whether to commit their effects. The parser holds no file or native handles.

Write inline actions, attributes and `IF` resolvers in the selected ActionScript dialect. Each production can read `state.previous` and `state.current` in the shape `[kind, text, offset, line, column]`, and use `state.actions` to call the embedding code. The emitter handles alternation, option, repetition, `ANY`, `SYNC`, `WEAK`, and scanner pragmas. C actions in existing C-target grammars need to be rewritten in AS before generation.

AS1 and AS2 share the portable untyped source profile. AS3 receives a package and a static class entry point. For FlashVM's restricted view compiler, compile the small root methods separately and link their object files together. Full AS3 VM execution is outside the included host test.
