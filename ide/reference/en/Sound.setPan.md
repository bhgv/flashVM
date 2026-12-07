# Sound.setPan

[Русский](../ru/Sound.setPan.md)

Set left/right stereo balance. The setting affects later mixing for the sound group.

## Syntax

```actionscript
setPan(value:Number):Void
```

## Parameters

- `value` — Balance from −100 left to 100 right. Use zero for centered output.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.setPan(25);
trace(sound.getPan());
```

## See also

[Sound](Sound.md) · [Sound.getPan](Sound.getPan.md) · [Sound.setTransform](Sound.setTransform.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#setPan%28%29)
