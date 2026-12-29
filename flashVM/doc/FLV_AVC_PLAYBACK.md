# H.264 (AVC) in progressive FLV playback

[Русский](FLV_AVC_PLAYBACK.ru.md) · [NetStream](AVM1_NET_STREAM.md) · [AS3 tutorial](../examples/actionscript/swf10_avc_playback/README.md)

## Architecture

A MEDIA build can decode AVC video carried by FLV codec 7 using the existing
source-built FFmpeg SDK. The generic FLV parser, the retained source buffer,
the native NetStream state and Video attachment are shared by AVM1 and AVM2,
in both interpreters and JIT. No new public ABI or independent playback loop
is required. SWF DefineVideoStream retains its existing set of codecs;
FLV codec 7 is not a new SWF video-tag codec.

```text
host/VFS -> counted sequential FLV bytes -> retained FLV index
           -> avcC + access units in DTS order -> FFmpeg decoder
           -> decoded picture retained until PTS -> RGBA -> Video
```

The private [FLV AVC parser](../src/standard/connection/flv_avc.h) validates
the configuration record, the signed 24-bit composition time and every
length-prefixed NAL unit before it reaches the SDK. It does not interpret
slice content or replace the H.264 decoder. The [FLV index](../src/standard/connection/flv_playback.hpp)
uses offsets, not pointers into relocatable storage. The [timed backend](../src/multimedia/video/avc_decoder.hpp)
copies configuration and packets into the SDK, receives decoded frames in
presentation order and shares the existing RGBA conversion.

## Timing and ownership

- DTS is the unsigned FLV tag timestamp, milliseconds. PTS is DTS plus
  the signed composition offset, also in milliseconds. Use DTS for compressed
  packet order and the actual decoded PTS for display. A future picture
  remains owned by the decoder until its presentation time.
- The playhead keeps the existing NetStream clock and buffer reports.
  A partial video buffer is bounded by the known presentation end and the
  last decode timestamp; when the video sequence or source ends, the
  buffered end includes the last PTS. Audio keeps the existing shared
  clock and lead calculation. Script time remains in seconds.
- At EOF, the decoder receives a null packet and delivers delayed pictures.
  `NetStream.Play.Stop` follows presentation of the retained final frame,
  not merely delivery of its compressed packet. The existing audio completion
  conditions continue to apply.
- Seek uses the indexed IDR presentation times. Decoder history is discarded,
  then rebuilt starting at the preceding independent picture. The displayed
  picture is not replaced until a decoded picture is due.
- Each owner poll performs up to eight bounded decoder operations; a
  decoded future picture does not become an unbounded RGBA queue. Existing
  source-size, packet and dimension ceilings remain in force. The
  [owner data API](../include/flashvm/avm1_data.h) retains the source copy and
  consumes borrowed response bytes synchronously.

## Availability and limits

The codec is offered only when the actual linked SDK supplies H.264.
NO_MEDIA returns unsupported and NetStream reports `NetStream.Play.Failed`.
The SDK selection is not a claim that historical Player 7 or 8 decoded AVC;
historical player-profile parity remains a separate test. The first video
access unit and seeking points require tagged IDR pictures. A repeated
identical avcC is accepted; a changed avcC during the retained source is
explicitly unsupported in this implementation. Hardware AVC decoding,
MP4-specific NetStream demux, adaptive/live configuration changes and
physical device A/V latency require separate validation.

## Reproduce the tests

Use [the runnable source example](../examples/actionscript/swf10_avc_playback/README.md).
The [AVC envelope test](../tests/flv_avc.c) exercises malformed lengths and
signed composition values in C90. The [presentation test](../tests/flv_avc_playback.cpp)
uses independently generated color frames and actual B-frame reorder, checks
every displayed color with tolerance for YUV conversion, partial input,
drain at EOF and seek to a preceding IDR. The
[AVM2 test](../tests/avm2_avc_playback.cpp) drives a real source-built movie
through the existing host API and both engines, with a stalled transfer,
decoder counters and raster output. The [generator](../tests/fixtures/avc/run_generated.py)
uses system FFmpeg only for encoding the fixture; the VM uses its pinned
SDK. No media file is committed.

The same AS3 regression copies the final presented AVC picture from two [native StageVideo planes](STAGE_VIDEO_PLANES.md), sharing one retained source across GC. It checks dimensions and exact RGBA agreement against the decoded source.

Source MP4 metadata — [fvm_avm2_net_stream_set_mp4_metadata](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
<!-- source-links:end -->
