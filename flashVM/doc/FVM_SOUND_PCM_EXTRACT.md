# fvm_sound_pcm_extract

[Русский](FVM_SOUND_PCM_EXTRACT.ru.md) · [Sound extraction](AVM2_SWF10_SOUND_EXTRACT.md) ·
[Declaration](../include/flashvm/sound_pcm_extract.h) · [Implementation](../src/swf/sound_pcm_extract.cpp)

## Syntax

    #include <flashvm/sound_pcm_extract.h>
    FVM_Result fvm_sound_pcm_extract(const short *pcm, size_t frames,
        unsigned int rate, unsigned int channels, size_t first,
        size_t length, int little, unsigned char *destination,
        size_t capacity, size_t *written);

Available in the portable FlashVM C89 library (no context, codec or renderer required). Convert an already authorized S16 span to stereo float32 at 44,100 frames/s. The function neither obtains data from a host nor grants access.

| Parameter | Meaning |
|---|---|
| pcm | Caller-owned, aligned readable S16 samples, frames × channels; null only for zero frames. |
| frames | Number of source frames, not scalar values or bytes. |
| rate | Source clock in Hz, 1..192000. |
| channels | 1 (duplicated mono) or 2 (interleaved left/right). |
| first | Zero-based output frame position at 44.1 kHz. |
| length | Maximum requested output frames; truncated at source EOF. Zero allowed. |
| little | 0 = big-endian, 1 = little-endian float wire bytes. |
| destination | Writable caller buffer (unaligned allowed); null with capacity=0 queries actual frames. |
| capacity | Byte capacity, at least returned frames × 8 for a non-null destination. |
| written | Required independent size_t output, cleared before validation. Result counts output pairs. |

## Results, arithmetic and lifetime

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): query returns the extent available for the request; an output call writes exactly the returned frame count, potentially zero at EOF. Bytes after the written range remain unchanged.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): missing result pointer, bad geometry, unrepresentable source/converted extent, invalid endian, invalid null pointer/capacity or insufficient destination. Destination is not touched; written is zero if present.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): incompatible native S16 or float representation. Supported targets use 8-bit bytes, signed 16-bit short and IEEE binary32.
- Length of a converted source is ceil(frames × 44100 / rate). Each output position maps to an integer source frame and exact rational phase; linear interpolation uses the adjacent sample when available and holds the last sample at EOF. Values are divided by 32768, so -32768 becomes -1 and +32767 is below +1.
- No allocations, locks, I/O, VM or callback. Source, output and written must be mutually disjoint. They remain owned by the caller and must remain alive and protected from concurrent modification over the call. Independent buffers may be processed on separate threads. No implicit cancellation; bound each request externally or charge work via the VM adapter before calling. Query costs constant work; conversion is linear in returned frames.

## Example

[Complete C89 program](../examples/embedding/sound_pcm_extract/main.c) uses two original samples at 22050 Hz. Query first, then write four stereo frames; first float bytes are BF 80 00 00 in big-endian. See the [tutorial](../examples/embedding/sound_pcm_extract/README.md) for build/run commands and error handling. Related: [AS3 Sound.extract](AVM2_SOUND_EXTRACT.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_sound_pcm_extract` | function | [include/flashvm/sound_pcm_extract.h:40](../include/flashvm/sound_pcm_extract.h#L40) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
