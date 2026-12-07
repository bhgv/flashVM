# Sound.getPan

[Русский](../ru/Sound.getPan.md)

Read stereo balance from −100 for left through zero for center to 100 for right.

## Syntax

```actionscript
getPan():Number
```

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

[Sound](Sound.md) · [Sound.setPan](Sound.setPan.md) · [Sound.getTransform](Sound.getTransform.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getPan%28%29)
