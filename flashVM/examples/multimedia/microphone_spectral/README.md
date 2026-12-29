# Microphone FFT band isolation offline (C++98)

[Русский](README.ru.md) · [Source](main.cpp) · [DSP/API contract](../../../doc/MICROPHONE_SPECTRAL.md)

Run the same filter as the owner microphone PCM path on an existing mono
native-endian signed 16-bit raw file. Supported sample rates: 5512, 11025,
22050 and 44100 Hz. The converter discards the initial window delay and
flushes that many zero samples to preserve total sample count. It refuses
an existing output file; an I/O failure may leave partial output.
It does not open a capture or playback device.

```sh
cmake --build . --target flashvm_examples_multimedia_microphone_spectral_main
./flashvm_examples_multimedia_microphone_spectral_main
ffmpeg -i voice.wav -ac 1 -ar 22050 -f s16le voice.raw
./flashvm_examples_multimedia_microphone_spectral_main 22050 voice.raw filtered.raw
ffmpeg -f s16le -ar 22050 -ac 1 -i filtered.raw filtered.wav
```

The example is automatically registered with FVM_BUILD_EXAMPLES=ON; no
external codec is required for raw input. The FFmpeg commands above use
little-endian PCM (Linux/Android x64 and arm64). On big-endian use s16be.

For native live capture use [fvm_avm1_microphone_set_spectral_mode](../../../doc/FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.md)
after an explicit grant; [fvm_avm1_microphone_get_spectral_mode](../../../doc/FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.md)
reports mode/delay. Continue delivering [fvm_avm1_microphone_frame](../../../doc/FVM_AVM1_MICROPHONE_FRAME.md).
The offline utility uses the same internal implementation solely for
comparison. This is an experimental frequency-isolation scheme, not adaptive AEC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../../../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_get_spectral_mode` | function | [include/flashvm/microphone_spectral.h:38](../../../include/flashvm/microphone_spectral.h#L38) |
| `fvm_avm1_microphone_set_spectral_mode` | function | [include/flashvm/microphone_spectral.h:29](../../../include/flashvm/microphone_spectral.h#L29) |
<!-- source-links:end -->
