# LoadVars.contentType

[Русский](../ru/LoadVars.contentType.md)

Select the media type used for a request body sent from this object. Default form data uses application/x-www-form-urlencoded.

## Syntax

```actionscript
contentType:String
```

## Result and behavior

Changing the label does not change the form encoder. A declared Content-Type header can also select the request media type.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

```actionscript
var form = new LoadVars();
form.contentType = "application/x-www-form-urlencoded";
trace(form.contentType); // application/x-www-form-urlencoded
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.addRequestHeader](LoadVars.addRequestHeader.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#contentType)
