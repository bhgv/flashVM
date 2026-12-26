# flash.media.Sound.play

[Русский](AVM2_SOUND_PLAY.ru.md) · [Dynamic source guide](AVM2_SWF10_DYNAMIC_SOUND.md) · [Tutorial](../examples/actionscript/swf10_dynamic_sound/README.md)

    public function play(startTime:Number = 0, loops:int = 0,
        sndTransform:SoundTransform = null):SoundChannel

Begin an independent channel from an available decoded external source or, from SWF 10, an empty Sound with a sampleData listener and a streaming audio provider. Import flash.media.Sound, SoundChannel and SoundTransform.

| Argument | Meaning |
|---|---|
| startTime | Milliseconds from the beginning of a loaded source; default zero. Ignored for dynamic production. |
| loops | Further plays of a finite decoded source, default zero. Runtime clamps to its native 65535-play ceiling. Ignored for dynamic production. |
| sndTransform | Optional gain/pan transform, default normal unity volume and centered pan. Copied to the channel; not retained as a live alias. |

Returns a separately owned managed SoundChannel, or null if no admissible PCM source/provider is available. The dynamic first request is deferred until the next owner poll. Bounds, allocation, host and event errors propagate through the normal VM result. Source, channel and callback data are kept by the VM until completion/cancellation; callers may hold their own channel to change gain or stop. No synchronous audio device wait; host adoption may allocate or open its native output. Use only from the VM owner, not a device callback. Natural completion is reported on the channel; cancelling does not fire it.

See the [source-specific dynamic contract](AVM2_SWF10_DYNAMIC_SOUND.md), including limits and unverified historical edges, and [Sound.extract](AVM2_SOUND_EXTRACT.md). [Example](../examples/actionscript/swf10_dynamic_sound/SoundDynamicTutorial.as).
