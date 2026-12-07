# Sound.loadSound

[Русский](../ru/Sound.loadSound.md)

Queue an MP3 resource request. Streaming playback can start as soon as the host and decoder have enough data. A nonstreaming request loads the source for an explicit start.

## Syntax

```actionscript
loadSound(url:String, isStreaming:Boolean):Void
```

## Parameters

- `url` — Path or URL resolved by the resource provider against the movie.
- `isStreaming` — True requests automatic streaming playback. False queues a resource for later start.

## Result and behavior

onLoad reports the accepted source's success or failure. A newer accepted load supersedes the older request.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- FlashVM uses its linked sound mixer and external MP3 decoder. Actual output and network loading depend on the embedding host.

## Example

Place bell.mp3 next to the movie and start the player with resource loading enabled.

```actionscript
var sound = new Sound();
sound.onLoad = function(ready) { if (ready) { sound.start(); } };
sound.loadSound("bell.mp3", false);
```

## See also

[Sound](Sound.md) · [Sound.getBytesLoaded](Sound.getBytesLoaded.md) · [Sound.getBytesTotal](Sound.getBytesTotal.md) · [Sound.start](Sound.start.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_SOUND.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Sound.html#loadSound%28%29)
