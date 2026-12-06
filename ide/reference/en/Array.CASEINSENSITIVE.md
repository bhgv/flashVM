# Array.CASEINSENSITIVE

[Русский](../ru/Array.CASEINSENSITIVE.md)

Compare strings with the AVM1 case mapping.

## Syntax

```actionscript
Array.CASEINSENSITIVE:Number = 1
```

## Result and errors

With loaded SWFs, comparison uses the Flash mapping for individual 16-bit code units. Use [NUMERIC](Array.NUMERIC.md) when the ordering is by number.

## Availability

Classic Flash Player from 7 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `apple,Zoo`.

```actionscript
var words = ["Zoo", "apple"];
words.sort(Array.CASEINSENSITIVE);
trace(words.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_CASE.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#CASEINSENSITIVE)
