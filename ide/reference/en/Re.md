# Re

[Русский](../ru/Re.md)

Construct a bounded, case-sensitive byte regex from the String `pattern`. Supported operators are `^`, `$`, `.`, `*`, `+`, `?` and backslash-escaped ASCII literals. A dot consumes one byte. Literal Unicode text is encoded in UTF-8. Quantifiers apply to single-byte atoms. Backslash quotes the following ASCII byte. Flags, character classes, groups and alternation are outside this profile.

## Syntax

```actionscript
new Re(pattern:String):Re
```

## Example

```actionscript
var re = new Re("^ab+c$");
trace(re.test("abbbc"));
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Re.source](Re.source.md) · [Re.test](Re.test.md) · [Re.exec](Re.exec.md) · [Implementation](../../../flashVM/src/standard/regex_as.cpp)
