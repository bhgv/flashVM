# Array.toLocaleString

[Русский](../ru/Array.toLocaleString.md)

Use the String projection of an Array in a loaded FlashVM movie.

## Syntax

```actionscript
values.toLocaleString():String
```

## Result and errors

The loaded implementation inherits this method from Object. It calls the receiver’s current string conversion and ignores supplied formatting arguments. String conversion errors propagate. Embedded hosts without a loaded SWF retain their direct `join` alias.

## Availability

FlashVM AVM1 in a loaded movie. Inheritance and the difference from a host-only context are documented from 0.207.

## Example

Prints `6,7` for the default Array conversion.

```actionscript
var pair = [6, 7];
trace(pair.toLocaleString());
```

[Array.toString](Array.toString.md) · [Array.join](Array.join.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_LOCALE.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp)
