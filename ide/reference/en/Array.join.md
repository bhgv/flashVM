# Array.join

[Русский](../ru/Array.join.md)

Build a String from the array’s entries with a separator between positions.

## Syntax

```actionscript
values.join([delimiter:String = ","]):String
```

## Parameters

- `delimiter` — Optional string separator, a comma by default. An empty string joins adjacent parts directly. Explicit `undefined` follows loaded SWF string conversion rules.

## Result and errors

Returns a String and leaves the array’s indices untouched. FlashVM’s loaded-SWF path converts parts according to the movie version. For example, an undefined part is empty before SWF 7 and becomes `undefined` from SWF 7. A value’s conversion can fail or run its own script.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `left / right`.

```actionscript
var parts = ["left", "right"];
trace(parts.join(" / "));
```

[Array.toString](Array.toString.md) · [Array.concat](Array.concat.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_JOIN.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#join%28%29)
