# String.concat

[Русский](../ru/String.concat.md)

Append the string representation of each argument to the receiver.

## Syntax

```actionscript
text.concat([first:Object[, ...values]]):String
```

## Parameters

- `first, ...values` — Optional values converted in argument order using the active SWF’s string rules.

## Result and errors

Returns the concatenated String. Strings are immutable, so the input remains available with its original value. Conversion and resource errors can propagate. To join an Array with separators, use [Array.join](Array.join.md).

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `size=42` and then `size`.

```actionscript
var prefix = "size";
trace(prefix.concat("=", 42));
trace(prefix);
```

[String](String.md) · [Array.join](Array.join.md) · [Provider guide](../../../flashVM/doc/STANDARD_STRING.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#concat%28%29)
