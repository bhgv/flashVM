# Sound.start

[Русский](../ru/Sound.start.md)

Start playing the attached or loaded source. A completion callback can run after the latest start and its repeats finish.

## Syntax

```actionscript
start([secondOffset:Number], [loops:Number]):Void
```

## Parameters

- `secondOffset` — Time offset in seconds from the beginning of the source. Defaults to zero.
- `loops` — Total play count, default one.

## Availability

- Classic Flash Player 5–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Use an authored sound linkage called Bell in the current movie and a player with PCM output.

```actionscript
var sound = new Sound();
sound.attachSound("Bell");
sound.onSoundComplete = function() { trace("Finished"); };
sound.start(0, 2);
```

## See also

[Sound](Sound.md) · [Sound.stop](Sound.stop.md) · [Sound.position](Sound.position.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#start%28%29)
