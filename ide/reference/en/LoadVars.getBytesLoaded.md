# LoadVars.getBytesLoaded

[Русский](../ru/LoadVars.getBytesLoaded.md)

Return response bytes received so far for this object.

## Syntax

```actionscript
getBytesLoaded():Number
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM exposes LoadVars in SWF 6–8. Decoding syntax is local. For I/O the player needs a host data provider.

## Example

Put message.txt beside the movie with URL-encoded fields, such as message=Hello+world, and enable resource loading.

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { trace(form.getBytesLoaded()); };
form.load("message.txt");
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.load](LoadVars.load.md) · [LoadVars.getBytesTotal](LoadVars.getBytesTotal.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#getBytesLoaded%28%29)
