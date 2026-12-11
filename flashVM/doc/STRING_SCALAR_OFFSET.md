# String.scalarOffset

[Русская версия](STRING_SCALAR_OFFSET.ru.md) · [String](STANDARD_STRING.md)

`text.scalarOffset(count)` is a FlashVM extension to ActionScript `String`. `count` is the character offset from the beginning and defaults to zero. The result is the corresponding UTF-16 index. A complete surrogate pair advances two units and a lone surrogate one. Negative counts return zero. Counts beyond the string return `text.length`.

The method returns a number and uses ActionScript index conversion. The call runs on the VM owner thread within the native execution limit. Conversion errors propagate to the caller. The receiver is available for subsequent calls.

```actionscript
var text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(text.scalarOffset(2));   // 3
```

The first two characters occupy three UTF-16 code units.

In SWF 9 with AVM2, access this extension through a dynamic receiver when
compiling against the original Flash Player declarations.
[SWF 9 implementation](../src/avm2/string_members.cpp) · [Flex test](../tests/fixtures/avm2/demo/TextNumericMovie.as)

[String.scalarCount](STRING_SCALAR_COUNT.md) · [Implementation](../src/standard/string_indexed.inc) · [UTF-16 regression](../tests/standard_utf16.c)
