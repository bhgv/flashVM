# SharedObject.getLocal

[Русский](../ru/SharedObject.getLocal.md)

Open or create the local record with that name and scope. Calls with the same scope return the same live object within a context.

## Syntax

```actionscript
getLocal(name:String, [localPath:String], [secure:Boolean]):SharedObject
```

## Parameters

- `name` — Record name within the source scope.
- `localPath` — Optional scope path. Use the movie's path or an ancestor, or omit it for the default movie scope.
- `secure` — True needs an HTTPS source and selects a separate secure scope.

## Result and behavior

Returns a SharedObject or null when the scope or storage cannot be opened. A missing record starts with empty data.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM maintains local records in SWF 6–8. Persistence between runs requires host storage, which the desktop player supplies per profile.

## Example

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { trace(prefs.data.volume); }
```

## See also

[SharedObject](SharedObject.md) · [SharedObject.flush](SharedObject.flush.md) · [SharedObject.clear](SharedObject.clear.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SHARED_OBJECT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#getLocal%28%29)
