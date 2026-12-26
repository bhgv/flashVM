# fvm_sound_sample_data_pcm

[Русский](FVM_SOUND_SAMPLE_DATA_PCM.ru.md) · [Dynamic Sound](AVM2_SWF10_DYNAMIC_SOUND.md) · [Declaration](../include/flashvm/sound_sample_data.h) · [Implementation](../src/swf/sound_sample_data.cpp)

## Syntax

    #include <flashvm/sound_sample_data.h>
    FVM_Result fvm_sound_sample_data_pcm(const unsigned char *data,
        size_t bytes, int little, short *destination, size_t capacity,
        size_t *frames, int *stream_open);

Available from the portable C89 FlashVM library, independent of the VM, mixer or device. Decode one complete stereo float32 block at 44,100 frames/s and determine whether its producer should continue. The function uses binary32 bit arithmetic, not host floating-point conversion or rounding mode.

| Argument | Contract |
|---|---|
| data | Borrowed input bytes, left float32 then right float32 per frame; null only for zero bytes. Unaligned input allowed. |
| bytes | Exact byte length, divisible by 8, range 0..65536 inclusive (0..8192 stereo frames). |
| little | 0 = big-endian, 1 = little-endian. |
| destination | Aligned writable S16 array, or null with capacity=0 to query geometry. |
| capacity | Number of signed-short **values**, at least 2 × frames, not bytes. |
| frames | Required size_t output: count of complete stereo frames returned. |
| stream_open | Required int output: 1 for 2048..8192 frames, otherwise 0 for a final short or empty block. |

## Results and lifetime

- [FVM_OK](../include/flashvm/flashvm.h#L44): values scaled by 32768, rounded to the nearest integer (ties away from zero), saturated to -32768..32767. NaN becomes zero; positive/negative infinity saturates. Zero and subnormal values smaller than half a PCM LSB become zero. A query does not read values.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid size, endian, null/capacity combination or missing result pointer. All supplied result counters are cleared, destination is untouched.
- [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48): the platform lacks 8-bit bytes or signed 16-bit short with the required range. Destination is untouched.
- The buffers and both counters must be disjoint and alive during the complete call. No ownership transfer, allocation, I/O, callback, global state or lock; independent disjoint buffers may be processed on separate threads. No implicit cancellation; maximum work is 8192 pairs.

This C API does **not** schedule events or grant audio device access. Native hosts (including future DisVM/Limbo adapters) can decode the same blocks independently, then submit their own copy to an admitted mixer.

## Example

[Working C89 example](../examples/embedding/sound_sample_data/main.c) decodes big-endian bytes for +0.25 and -0.25 as one frame (8192, -8192); stream_open=0. [Build and run](../examples/embedding/sound_sample_data/README.md). Related conversion in the other direction: [fvm_sound_pcm_extract](FVM_SOUND_PCM_EXTRACT.md).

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
| `fvm_sound_sample_data_pcm` | function | [include/flashvm/sound_sample_data.h:39](../include/flashvm/sound_sample_data.h#L39) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
