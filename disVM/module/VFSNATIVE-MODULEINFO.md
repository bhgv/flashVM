# Vfsnative.moduleinfo

[Русский](VFSNATIVE-MODULEINFO.ru.md) · [Declaration](vfsnative.m#L173) · [Implementation](../runtime/vfs/module_info.c#L34) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
moduleinfo: fn(anchor: Scalarloadedanchor): array of byte;
```

Load `Vfsnative` from `Vfsnative->PATH`. `anchor` is the exact native link returned by `scalarloadanchor(path)`. Keep it live while reading. The function takes the declaration from the same loaded `Module` as this anchor.

## Result and lifetime

Returns a new local byte array with the description, or `nil` if the anchor has no description. A module loaded from a replacement image uses its own metadata. The old snapshot and anchor retain the old interface. The copy uses the current owner's allocations and requires no Styx reads.

## Example

```limbo
anchor := natives->scalarloadanchor("catalogue.dis");
info := natives->moduleinfo(anchor);
```

[See also](VFSNATIVE-MODULEDECLARATION.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
