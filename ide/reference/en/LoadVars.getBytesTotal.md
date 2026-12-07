# LoadVars.getBytesTotal

[Русский](../ru/LoadVars.getBytesTotal.md)

Return the expected response byte count when known. A zero total can indicate an unknown length.

## Syntax

```actionscript
getBytesTotal():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

Put message.txt beside the movie with URL-encoded fields, such as message=Hello+world, and enable resource loading.

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { trace(form.getBytesTotal()); };
form.load("message.txt");
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.load](LoadVars.load.md) · [LoadVars.getBytesLoaded](LoadVars.getBytesLoaded.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#getBytesTotal%28%29)
