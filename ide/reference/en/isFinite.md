# isFinite

[Русский](../ru/isFinite.md)

Convert the value to a number and check for a finite result. The test returns false for NaN and both infinities.

## Syntax

```actionscript
isFinite(expression:Object) : Boolean
```

## Parameters

- `expression` — Value to convert and test.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 5 through 8. The implementation is shared by the standalone and DisVM-paired players.

## Example

```actionscript
trace(isFinite("42")); // true
trace(isFinite(1 / 0)); // false
```

## See also

[isNaN](isNaN.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#isFinite%28%29)
