# Sound.setTransform

[Русский](../ru/Sound.setTransform.md)

Set the stereo routing matrix, in percentages. The mixer combines this routing with the volume setting.

## Syntax

```actionscript
setTransform(transformObject:Object):Void
```

## Parameters

- `transformObject` — Object with own fields ll for left-to-left, lr for right input to left output, rl for left input to right output and rr for right-to-right routing.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
var routing = sound.getTransform();
routing.ll = 0;
routing.lr = 100;
routing.rl = 100;
routing.rr = 0;
sound.setTransform(routing);
```

## See also

[Sound](Sound.md) · [Sound.getTransform](Sound.getTransform.md) · [Sound.setVolume](Sound.setVolume.md) · [Sound.setPan](Sound.setPan.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#setTransform%28%29)
