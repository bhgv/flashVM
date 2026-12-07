# LoadVars.toString

[Русский](../ru/LoadVars.toString.md)

Serialize enumerable data fields in URL-encoded form. Use the output as a request body or query string.

## Syntax

```actionscript
toString():String
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

```actionscript
var form = new LoadVars();
form.message = "Tea and milk";
trace(form.toString());
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.decode](LoadVars.decode.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#toString%28%29)
