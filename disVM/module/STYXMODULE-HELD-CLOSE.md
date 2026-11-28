# Styxmodule.Held.close

[Русский](STYXMODULE-HELD-CLOSE.ru.md) · [Declaration](styxmodule.m#L10) · [Implementation](../limbo/styxmodule.b#L152) · [Guide](../COMPILED-INTERFACES.md)

## Syntax and parameters

```limbo
close: fn(held: self ref Held);
```

Import `Held` from a loaded `Styxmodule` variable. Call `held.close()` on the reference returned by `bind` after the last typed call. The method drops its request FD and clears the generation pathname.

## Result and lifetime

Returns no value. A repeated close leaves the binding closed. Closing the last reference to the request retires its remote generation. Keep the request inside the `Held` value and avoid concurrent calls or lookups during close. Previously copied descriptions are independent of the binding.

## Example

```limbo
Held: import loader;
catalogue = nil;
held.close();
```

[See also](STYXMODULE-HELD-DESCRIPTION.md) · [Runnable example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
