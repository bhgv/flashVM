# String.scalarCount

[Русская версия](STRING_SCALAR_COUNT.ru.md) · [String](STANDARD_STRING.md)

`text.scalarCount(first, last)` is a FlashVM extension to ActionScript `String`. The UTF-16 indices `first` and `last` default to zero and `text.length`. The method counts characters in `[first, last)`, clamping the indices to the string and returning zero for a reversed range. A complete surrogate pair counts as one character. A surrogate without its partner in the range counts as one.

The method returns a number and uses ActionScript index conversion. The call runs on the VM owner thread within the native execution limit. Conversion errors propagate to the caller. The receiver is available for subsequent calls.

```actionscript
var text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(text.scalarCount(1, 3));   // 1
```

The indices surround the complete supplementary character.

In SWF 9 with AVM2, access this extension through a dynamic receiver when
compiling against the original Flash Player declarations.
[SWF 9 implementation](../src/avm2/string_members.cpp) · [Flex test](../tests/fixtures/avm2/demo/TextNumericMovie.as)

[String.scalarOffset](STRING_SCALAR_OFFSET.md) · [Implementation](../src/standard/string_indexed.inc) · [UTF-16 regression](../tests/standard_utf16.c)
