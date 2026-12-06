# Array.toString

[Русский](../ru/Array.toString.md)

Create the default comma-separated string representation of an Array.

## Syntax

```actionscript
values.toString():String
```

## Result and errors

Returns the result of the array’s default conversion using commas. Element conversion follows the active SWF version and may invoke a value’s string conversion. Use [join](Array.join.md) to choose the separator. This changes neither indices nor length.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `6,7`.

```actionscript
var pair = [6, 7];
trace(pair.toString());
```

[Array.join](Array.join.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_JOIN.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#toString%28%29)
