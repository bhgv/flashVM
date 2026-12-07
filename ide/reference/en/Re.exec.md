# Re.exec

[Русский](../ru/Re.exec.md)

Search `text`, a String, from the beginning. Return `null` when no match was found, or a fresh object with `index` (zero-based UTF-8 byte offset) and `length` (match size in bytes). The values are byte offsets. An exhausted engine budget can report an unsupported operation.

## Syntax

```actionscript
pattern.exec(text:String):Object
```

## Example

```actionscript
var re = new Re("x.y");
var hit = re.exec("zzxayzz");
trace(hit.index);
trace(hit.length);
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Re](Re.md) · [Re.test](Re.test.md) · [Implementation](../../../flashVM/src/standard/regex_as.cpp)
