# String.substr

[Русский](../ru/String.substr.md)

Copy a requested number of UTF-16 units starting at a position.

## Syntax

```actionscript
text.substr(start:Number[, length:Number]):String
```

## Parameters

- `start` — First position. Negative values count back from the end.
- `length` — Count of units to take. Omit for the remainder. For normal use pass a nonnegative count.

## Result and errors

Returns the available portion. A positive count is limited by the end of the string. The loaded AVM1 profile also applies historical signed wrapping for the computed endpoint, including negative-count cases in the implementation guide.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `nde`, the three units from index `2`.

```actionscript
var text = "render";
trace(text.substr(2, 3));
```

[String.slice](String.slice.md) · [String.substring](String.substring.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#substr%28%29)
