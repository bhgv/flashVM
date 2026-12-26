# Sound extraction: decoded audio for applications (SWF 10)

[Русский](AVM2_SWF10_SOUND_EXTRACT.ru.md) · [Sound.extract](AVM2_SOUND_EXTRACT.md) · [C API](FVM_SOUND_PCM_EXTRACT.md) · [SampleDataEvent](AVM2_SWF10_SAMPLE_DATA_EVENT.md)

Audio analysis, waveform display and later dynamic audio processing need a sample stream independent of the output mixer. The historical Player 10 method reads a loaded source as interleaved stereo floating-point PCM. It is not a recording of SoundMixer and does not remove samples from the decoder. A source may be read repeatedly, regardless of whether an audio device is available.

## Architecture

The existing Sound GET and completion path decodes MP3 into owned S16 PCM. The native AVM2 method uses that storage and calls the stateless [C89 converter](../include/flashvm/sound_pcm_extract.h) for count and conversion. Interpreter and native JIT dispatch the same method. After argument coercion it checks the loaded source and final response origin against both the loading and current caller origins, queries count, bounds output and work and writes into the managed caller ByteArray. The two cursors (source frames and destination bytes) advance after successful extraction.

The Sound and managed ByteArray stay rooted during operations which can invoke guest code. The converter borrows immutable source storage after coercion; output has no callback or GC transition. ByteArray growth follows existing capacity and domain-memory rules. Mono is duplicated, rates are converted with rational phase and linear interpolation, last fractional positions hold the last sample. Output is 44,100 stereo frames/s (8 bytes/frame), float32 in the ByteArray's endian order, normalized by 32768.

The host permission boundary is preserved even in an autonomous application. Successful decoding or permitted playback is not itself a grant to read raw samples. A foreign or missing confirmed response location raises SecurityError. A stand-alone trusted media policy or cross-origin policy grant for extraction is a separate capability, not an automatic bypass.

## Reproduce

See the [AS3 tutorial](../examples/actionscript/swf10_sound_extract/README.md) and [C89 tutorial](../examples/embedding/sound_pcm_extract/README.md). The [analytical MP3 runner](../tests/avm2_sound_extract.cpp) uses original project-generated MP3 vectors, a real VM data callback and explicit GC between responses. No mixer or device is installed.

- [PCM C test](../tests/sound_pcm_extract.c): independent wire bytes, interpolation, endian, chunk and seek equivalence, EOF, invalid geometry and size.
- [SoundExtractMovie](../tests/fixtures/avm2/swf10/SoundExtractMovie.as): real mono 11.025 kHz and stereo 48 kHz sources, golden positions, overwrite, continuation, explicit seek, EOF and reload.
- [Denied source](../tests/fixtures/avm2/swf10/SoundExtractDeniedMovie.as): cross-origin and unconfirmed response refuse PCM without changing the array.
- [SWF 9 gate](../tests/fixtures/avm2/swf9_spatial_gate/SoundExtractGateMovie.as): absent member, read/write/call rejection.
- [MP3 decode](../src/swf/external_sound_pcm.cpp), [AVM2 adapter](../src/avm2/library_sound_extract.cpp), [media origin gate](../src/avm2/library_sound_id3.cpp), [C implementation](../src/swf/sound_pcm_extract.cpp).

Historical contract: [Flex 3.2 Sound reference (FP10)](https://dione.scoolaid.net/doc/swf/flex3_documentation/langref/flash/media/Sound.html) and [HARMAN reference](https://airsdk.dev/reference/actionscript/3.0/flash/media/Sound.html). We return the number of complete stereo frames written, not scalar channel samples. The old Flex return description is ambiguous; the later reference describes frames actually written. Numeric edge cases, linear resampling and endian behavior are specified for FlashVM and have not yet been independently compared with Adobe Player.

## Current scope

Completed external MP3 sources only; an empty or pending source returns zero. Progressive extraction before completion, linked embedded AS3 Sound sources, Speex, microphone and physical audio acceptance remain separate work. There is no browser dependency or audio device requirement for extraction.

[Dynamic Sound](AVM2_SWF10_DYNAMIC_SOUND.md) can consume separately extracted data through its event buffer.
