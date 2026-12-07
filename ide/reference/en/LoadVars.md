# LoadVars

[Русский](../ru/LoadVars.md)

Collect named fields and exchange URL-encoded form data. The same object can also decode a response and expose its fields directly.

## Syntax

```actionscript
LoadVars()
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

Use SWF 7 or 8 for the public decode method.

```actionscript
var form = new LoadVars();
form.decode("message=Tea+and+milk");
trace(form.message); // Tea and milk
```

## See also

[LoadVars.decode](LoadVars.decode.md) · [LoadVars.load](LoadVars.load.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html)
