# Styxfield.init

[Русский](init.ru.md) · [Guide](../STYX-NATIVE-FIELDS.md) · [Declaration](../../module/styxfield.m#L23) · [Implementation](../../limbo/styxfield.b#L20)

```limbo
init: fn();
```

Load and initialize the Sys, Styxnodes and Styxmodref modules for this
Styxfield instance. Call once in the publishing process before sharing
the instance with other processes or calling [publishint](publishint.md).
The load can wait for file operations. The function returns no value
and raises if a dependency is unavailable. Its local state includes the
loaded modules used by all field owners launched from the instance.

Include `sys.m`, `styxmodref.m` and `styxfield.m`, or use
`styxnamed.m` to bring in the Styxmodref declaration.

```limbo
fields := load Styxfield Styxfield->PATH; # Load the adapter from the current namespace.
if (fields == nil) {
    raise "missing Styxfield"; # Stop before opening any field publications.
}
fields->init();
```
