# isNaN

[Русский](../ru/isNaN.md)

Convert the value to a number and check if the result is NaN. Use this to validate text after numeric conversion.

## Syntax

```actionscript
isNaN(expression:Object) : Boolean
```

## Parameters

- `expression` — Value to convert and test.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 5 through 8. The implementation is shared by the standalone and DisVM-paired players.

## Example

```actionscript
trace(isNaN("42")); // false
trace(isNaN("blue")); // true
```

## See also

[isFinite](isFinite.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#isNaN%28%29)
