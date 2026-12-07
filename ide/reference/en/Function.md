# Function

[Русский](../ru/Function.md)

A callable value with parameters and a captured lexical environment. Keep the value to reuse the callback or install it on a receiver.

## Syntax

```actionscript
Function
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var twice = function(value) { return value * 2; };
trace(twice(21)); // 42
```

## See also

[Function.call](Function.call.md) · [Function.apply](Function.apply.md) · [setTimeout](setTimeout.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_FUNCTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Function.html)
