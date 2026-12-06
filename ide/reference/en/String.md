# String

[Русский](../ru/String.md)

![UTF-16 units and scalar indices](../images/string-units-en.svg)

Represent or convert text in ActionScript. Use a string literal for ordinary text and methods on that value to search, extract and transform it.

## Syntax

```actionscript
String(value:Object):String
new String([value:Object])
```

## Parameters

- `value` — Value to convert to text. A boxed String made by `new String` stores the converted text in the object.

## Result and errors

String offsets in the FlashVM class methods are zero-based UTF-16 code units. A supplementary character such as `U+1F642` occupies two units. Use [scalarCount](String.scalarCount.md) and [scalarOffset](String.scalarOffset.md) when working in Unicode scalar positions. Extracting a range returns a new string value.

When a loaded SWF 7 or 8 contains a four-byte UTF-8 literal, the historical literal reader produces `U+FFFD`. Build a supplementary character from its two units with [String.fromCharCode](String.fromCharCode.md). [Literal format notes](../../../flashVM/doc/SWF_REFERENCE_RUNNER.md#flash-78-literal-and-display-property-probes)

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `7` and then `Flash`.

```actionscript
var label = "FlashVM";
trace(label.length);
trace(label.slice(0, 5));
```

[String.length](String.length.md) · [String.indexOf](String.indexOf.md) · [String.split](String.split.md) · [String.concat](String.concat.md) · [Provider guide](../../../flashVM/doc/STANDARD_STRING.md) · [Implementation](../../../flashVM/src/standard/string.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html)
