# String.charCodeAt

[Русский](../ru/String.charCodeAt.md)

Read the numeric code of one UTF-16 unit.

## Syntax

```actionscript
text.charCodeAt([index:Number = 0]):Number
```

## Parameters

- `index` — Zero-based UTF-16 position, default zero in FlashVM.

## Result and errors

A valid position returns an integer from 0 to 65,535. Outside the range returns `NaN`, except the loaded SWF 5 profile gives zero for nonnegative positions at or past the end. Use [fromCharCode](String.fromCharCode.md) to create a string from units.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `90`, the code unit for `Z`.

```actionscript
var text = "AZ";
trace(text.charCodeAt(1));
```

[String.charAt](String.charAt.md) · [String.fromCharCode](String.fromCharCode.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#charCodeAt%28%29)
