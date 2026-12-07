# Error.name

[Русский](../ru/Error.name.md)

Read or change the error category. The inherited name for Error is Error.

## Syntax

```actionscript
name:String
```

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 7 through 8. The implementation is shared by the standalone and DisVM-paired players. FlashVM implementation was introduced in [0.9](../../../flashVM/doc/ERROR_CHECKPOINT.md).

## Example

```actionscript
var err = new Error("Invalid width");
err.name = "LayoutError";
trace(err.name);
```

## See also

[Error](Error.md) · [Error.message](Error.message.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Error.html#name)
