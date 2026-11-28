# Vfsnative.moduledeclaration

[Русский](VFSNATIVE-MODULEDECLARATION.ru.md) · [Declaration](vfsnative.m#L174) · [Implementation](../runtime/vfs/module_info.c#L80) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
moduledeclaration: fn(info: array of byte): (string, string);
```

`info` contains one raw description block from a local anchor, a mounted DisVM, or a compatible C provider. Leave the array unchanged while the native function copies and checks it. Load `Vfsnative` before calling.

## Result and lifetime

Returns `(name, source)` with the complete public Limbo declaration. Nil, oversized or invalid input yields `(nil, nil)`. Reading uses local heap storage with no peer I/O. The returned strings survive release of the input array and the original module.

## Example

```limbo
(name, source) := natives->moduledeclaration(info);
```

[See also](VFSNATIVE-MODULESYMBOL.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
