# Re.source

[Русский](../ru/Re.source.md)

Read the original `pattern` String. The constructor retains its own copy and protects the property from assignment and deletion.

## Syntax

```actionscript
pattern.source:String
```

## Example

```actionscript
var re = new Re("a+");
trace(re.source);
```

FlashVM extension for AS1/AS2. DisVM is optional.

[Re](Re.md) · [Re.test](Re.test.md) · [Re.exec](Re.exec.md) · [Implementation](../../../flashVM/src/standard/regex_as.cpp)
