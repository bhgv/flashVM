# stopAllSounds

[Русский](../ru/stopAllSounds.md)

Stop active audio voices in this movie context. Later timeline actions and scripts can start new sounds.

## Syntax

```actionscript
stopAllSounds() : Void
```

## Availability

- Classic Flash Player 3–8 in the AVM1 reference range.
- FlashVM delegates this global to its context audio stop operation. Audio output and the keyboard example require the corresponding host services.

## Example

```actionscript
var listener = new Object();
listener.onKeyDown = function() { if (Key.isDown(Key.ESCAPE)) { stopAllSounds(); } };
Key.addListener(listener);
```

## See also

[Sound.stop](Sound.stop.md) · [Key.ESCAPE](Key.ESCAPE.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#stopAllSounds%28%29)
