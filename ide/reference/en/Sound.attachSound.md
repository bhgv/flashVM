# Sound.attachSound

[Русский](../ru/Sound.attachSound.md)

Select an exported sound by its library linkage and read its duration. Call start to begin playback.

## Syntax

```actionscript
attachSound(id:String):Void
```

## Parameters

- `id` — Linkage identifier of an exported sound in the selected movie library.

## Result and behavior

A reachable Sound can retain an attached source from a loaded library even after that clip is unloaded.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
trace(sound.duration);
```

## See also

[Sound](Sound.md) · [Sound.duration](Sound.duration.md) · [Sound.start](Sound.start.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#attachSound%28%29)
