# Re.test

[Русский](../ru/Re.test.md)

Search `text`, a String, for the first match. Return `true` on a match or `false` when absent. Each call starts at the beginning. An exhausted engine budget can report an unsupported operation.

## Syntax

```actionscript
pattern.test(text:String):Boolean
```

## Example

```actionscript
var re = new Re("^ab+c$");
trace(re.test("abbbc"));
trace(re.test("abbbx"));
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Re](Re.md) · [Re.exec](Re.exec.md) · [Implementation](../../../flashVM/src/standard/regex_as.cpp)
