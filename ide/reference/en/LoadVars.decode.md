# LoadVars.decode

[Русский](../ru/LoadVars.decode.md)

Read URL-encoded name/value pairs directly into the receiver. Plus represents a space and percent escapes encode bytes.

## Syntax

```actionscript
decode(queryString:String):Void
```

## Parameters

- `queryString` — Encoded fields separated by &, without a leading URL path.

## Result and behavior

Decoding updates named properties. Values from the input arrive as strings.

## Availability

- Classic Flash Player 7–8 in the AVM1 reference range.
- FlashVM makes decode public in SWF 7–8. It runs locally in both players.

## Example

```actionscript
var form = new LoadVars();
form.decode("title=Tea+and+milk&count=2");
trace(form.title); // Tea and milk
trace(form.count); // 2
```

## See also

[LoadVars](LoadVars.md) · [LoadVars.toString](LoadVars.toString.md) · [LoadVars.load](LoadVars.load.md) · [escape](escape.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_XML_DATA.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#decode%28%29)
