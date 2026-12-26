# flash.media.Sound.play

[Русский](../ru/flash.media.Sound.play.md) · [API](../../../../flashVM/doc/AVM2_SOUND_PLAY.md)

`play(startTime:Number = 0, loops:int = 0, sndTransform:SoundTransform = null):SoundChannel`

Begin a decoded source or, from SWF 10, a dynamic Sound with a sampleData listener and a streaming host. Dynamic blocks are requested on the VM owner, first after play returns, not on the native audio thread. Stop the channel to cancel; a final short block drains and dispatches SOUND_COMPLETE. Null indicates no admitted source or host.

[Open runnable tutorial](../../../../flashVM/examples/actionscript/swf10_dynamic_sound/README.md)
