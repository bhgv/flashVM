# SharedObject

[Русский](../ru/SharedObject.md)

Keep a named record in the local movie scope. Update data fields and flush when changes should be saved immediately.

## Syntax

```actionscript
SharedObject
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM maintains local records in SWF 6–8. Persistence between runs requires host storage, which the desktop player supplies per profile.

## Example

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.volume = 60; trace(prefs.flush()); }
```

## See also

[SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.flush](SharedObject.flush.md) · [SharedObject.getSize](SharedObject.getSize.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SHARED_OBJECT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html)
