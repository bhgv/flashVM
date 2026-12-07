# Sound.setVolume

[Русский](../ru/Sound.setVolume.md)

Set playback amplitude for the targeted group. Active voices use the new volume as subsequent audio is mixed.

## Syntax

```actionscript
setVolume(value:Number):Void
```

## Parameters

- `value` — Percentage on a 0–100 scale. Zero is silent and 100 is full gain.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.setVolume(60);
trace(sound.getVolume());
```

## See also

[Sound](Sound.md) · [Sound.getVolume](Sound.getVolume.md) · [Sound.setPan](Sound.setPan.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#setVolume%28%29)
