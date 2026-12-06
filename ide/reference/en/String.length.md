# String.length

[Русский](../ru/String.length.md)

Read the length of a string in UTF-16 code units.

## Syntax

```actionscript
text.length:Number
```

## Result and errors

For primitive strings, length describes the stored text. One supplementary character contributes two units. In a loaded FlashVM movie a boxed String has an own length property. Assigning to an unprotected boxed property changes that property, while the stored text and character methods continue to use their original units.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `4` because the middle character uses a surrogate pair.

```actionscript
var smile = String.fromCharCode(55357, 56898);
var text = "A" + smile + "B";
trace(text.length);
```

[String.scalarCount](String.scalarCount.md) · [String.charAt](String.charAt.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_LENGTH.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#length)
