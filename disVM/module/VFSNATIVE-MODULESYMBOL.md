# Vfsnative.modulesymbol

[Русский](VFSNATIVE-MODULESYMBOL.ru.md) · [Declaration](vfsnative.m#L175) · [Implementation](../runtime/vfs/module_info.c#L106) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
modulesymbol: fn(info: array of byte, name: string): (int, string, int, string);
```

`info` is a raw description block. `name` is the exact case-sensitive Limbo identifier or qualified direct ADT member, for example `Entry.Initial`. Leave the array stable during the call. The name limit is 255 UTF-8 bytes.

## Result and lifetime

Returns `(kind, declaration, encoding, value)`. ASCII kinds `'c'`, `'t'`, `'f'`, `'v'` and `'e'` identify constants, types, functions, variables/fields and exceptions. Encoding is `'i'`, `'b'`, `'y'`, `'f'`, or `'s'` for a stored scalar or zero for an entry with no scalar. The value is exact numeric text or a Limbo string. A qualified field can select the text of the containing ADT. Invalid or absent entries yield `(0, nil, 0, nil)`. This is a local copy and lookup, without peer I/O.

## Example

```limbo
(kind, declaration, encoding, value) := natives->modulesymbol(info, "Entry.Initial");
```

[See also](VFSNATIVE-MODULEDECLARATION.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
