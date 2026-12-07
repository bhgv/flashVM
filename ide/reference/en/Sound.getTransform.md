# Sound.getTransform

[Русский](../ru/Sound.getTransform.md)

Return a fresh object with the four stereo routing percentages ll, lr, rl and rr.

## Syntax

```actionscript
getTransform():Object
```

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
var mix = sound.getTransform();
trace(mix.ll);
trace(mix.rr);
```

## See also

[Sound](Sound.md) · [Sound.setTransform](Sound.setTransform.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#getTransform%28%29)
