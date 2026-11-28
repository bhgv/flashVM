# Styxmodule.Held.description

[Русский](STYXMODULE-HELD-DESCRIPTION.ru.md) · [Declaration](styxmodule.m#L11) · [Implementation](../limbo/styxmodule.b#L142) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
description: fn(held: self ref Held): array of byte;
```

Import `Held` from a loaded `Styxmodule` variable. Call `held.description()` for a live binding from `bind`. It reads the metadata of that generation's directory.

## Result and lifetime

Returns the optional copied bytes and can wait on Styx. A nil or closed binding raises an exception. Other conditions follow `Styxmodule.readinfo`. The bytes remain yours after `Held.close`. The operation borrows the binding. Keep it open until the read returns.

## Example

```limbo
Held: import loader;
held := loader->bind("/peer", "catalogue.dis");
info := held.description();
```

[See also](STYXMODULE-READINFO.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
