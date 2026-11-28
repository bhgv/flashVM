# info.symbol(name)

[Русский](STYX_RPC_INFO_SYMBOL.ru.md) · [Implementation](../src/styxrpc/module_info.c#L128) · [Guide](STYX_RPC_MODULE_INFO.md)

## Syntax and parameters

```actionscript
info.symbol(name)
```

`info` is an Object returned by a module description function. `name` is a case-sensitive String containing the exact public identifier, for example `Step`, `Entry`, or the qualified name `Entry.Initial`. Pass one String. Lookups run locally through the returned snapshot.

## Result and errors

The result is `undefined` for an absent name. For a match, the result has `kind` (`constant`, `type`, `function`, `variable`, or `exception`), `declaration` (Limbo source), `encoding` (one of `i`, `b`, `y`, `f`, `s`, or the empty String), and `value`. The value is `undefined` when no scalar value is stored. `int`, `byte`, and finite `real` produce Number. `big` produces Number in the safe integer range ±9007199254740991 and a decimal String outside that range. `string` produces a counted String. A function also has the exact unsigned 32-bit `signature` as Number. A qualified member may return the containing ADT declaration.

## Lifetime and blocking

Keep the snapshot or a reference to its `symbol` method in the owning AS context. This operation does no Styx I/O and preserves the stored description. Argument validation, allocation or an invalid advertised numeric range can fail. The result has data properties, so changing it does not change another lookup or the Dis owner.

## Example

```actionscript
var step = info.symbol("Step");
var entry = info.symbol("Entry");
var initial = info.symbol("Entry.Initial");
```

[Example module declaration](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m) · [Complete example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
