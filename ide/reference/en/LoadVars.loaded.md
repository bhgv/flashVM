# LoadVars.loaded

[Русский](../ru/LoadVars.loaded.md)

Read the load state of a form response. Set a completion callback to react to the result.

## Syntax

```actionscript
loaded:Boolean
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Available in FlashVM SWF 6–8 with a data provider for external requests.

## Example

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { trace(form.loaded); };
form.load("message.txt");
```

## See also

[LoadVars.load](LoadVars.load.md) · [LoadVars.getBytesLoaded](LoadVars.getBytesLoaded.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#loaded)
