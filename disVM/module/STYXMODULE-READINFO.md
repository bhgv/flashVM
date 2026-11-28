# Styxmodule.readinfo

[Русский](STYXMODULE-READINFO.ru.md) · [Declaration](styxmodule.m#L16) · [Implementation](../limbo/styxmodule.b#L118) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
readinfo: fn(directory: string): array of byte;
```

Pass a nonempty mounted module directory from an initialized loader. This opens its `.module-info`, stats the exact opened fid and reads that byte count. Keep the module publication or its live request in place during acquisition.

## Result and lifetime

Returns a local byte array, or nil if the description file cannot be opened. An invalid argument, invalid length (outside 1 to 262144 bytes), non-read-only file mode or length mismatch raises an exception. The operation can block on Styx. The temporary file can be released on return. Use `Vfsnative.moduledeclaration` or `Vfsnative.modulesymbol` to validate and consume the copied bytes.

## Example

```limbo
info := loader->readinfo("/peer/mounted/catalogue.dis");
```

[See also](VFSNATIVE-MODULEDECLARATION.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
