# SharedObject.data

[Русский](../ru/SharedObject.data.md)

Access the mutable record object. Write properties on it, then flush to request persistence.

## Syntax

```actionscript
data:Object
```

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Available in the FlashVM local-record implementation. Persistence across runs requires a host store.

## Example

```actionscript
var prefs = SharedObject.getLocal("help-demo");
if (prefs) { prefs.data.speed = 8; trace(prefs.data.speed); }
```

## See also

[SharedObject.getLocal](SharedObject.getLocal.md) · [SharedObject.flush](SharedObject.flush.md) · [SharedObject.clear](SharedObject.clear.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SHARED_OBJECT.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/SharedObject.html#data)
