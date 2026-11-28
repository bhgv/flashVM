# Styxmodule.init

[Русский](STYXMODULE-INIT.ru.md) · [Declaration](styxmodule.m#L14) · [Implementation](../limbo/styxmodule.b#L21) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
init: fn();
```

Load `Styxmodule` from `Styxmodule->PATH`. Call `init()` on that loaded instance, once before making calls to it. It loads the standard Sys module into the instance. Call during setup, before sharing the loader with another process.

## Result and lifetime

The call takes no arguments and returns no value. Later operations that need Sys raise on an uninitialized instance.

## Example

```limbo
loader := load Styxmodule Styxmodule->PATH;
loader->init();
```

[See also](STYXMODULE-BIND.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
