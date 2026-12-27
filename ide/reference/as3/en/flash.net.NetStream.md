# flash.net.NetStream

[Русский](../ru/flash.net.NetStream.md)

A stream created on a `NetConnection` retains playback state and requests
media through the owner's existing transport. `Video.attachNetStream`
connects the decoded picture to the display list. A local connection is
opened with `connect(null)`; the owner resolves and provides the source.

## Playback

- [play](flash.net.NetStream.play.md) requests the media and replaces the previous source.
- [seek](flash.net.NetStream.seek.md) queues a position in seconds.
- `bufferTime` requests a playable lead; `bufferLength` is the available lead.
- `time` is the committed playhead in seconds, `decodedFrames` counts decoder pictures.
- `videoCodec` reports the FLV codec. 7 denotes AVC/H.264 in a MEDIA build.

Events are delivered by the shared owner poll. For progressive AVC, compressed
packets are processed in DTS order, decoded pictures are shown by PTS and
the delayed pictures are drained before `NetStream.Play.Stop`. An unsupported
codec or malformed source reports `NetStream.Play.Failed`.

[NetStream contract](../../../../flashVM/doc/AVM1_NET_STREAM.md) · [H.264 timing and availability](../../../../flashVM/doc/FLV_AVC_PLAYBACK.md) · [Runnable AS3 example](../../../../flashVM/examples/actionscript/swf10_avc_playback/README.md)
