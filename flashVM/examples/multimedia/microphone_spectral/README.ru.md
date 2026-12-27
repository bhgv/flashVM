# Офлайн FFT-разделение полос микрофона (C++98)

[English](README.md) · [Исходник](main.cpp) · [DSP/API](../../../doc/MICROPHONE_SPECTRAL.ru.md)

Запустить тот же фильтр, что и в нативном тракте PCM микрофона, на
существующем сыром файле моно знакового 16-битного PCM в порядке байтов
машины. Частоты: 5512, 11025, 22050, 44100 Гц. Конвертер удаляет начальную
задержку окна и подаёт столько же нулевых отсчётов для хвоста, чтобы
сохранить длину. Существующий выходной файл не заменяется; при ошибке
записи может остаться неполный выход. Устройства не открываются.

```sh
cmake --build . --target flashvm_examples_multimedia_microphone_spectral_main
./flashvm_examples_multimedia_microphone_spectral_main
ffmpeg -i voice.wav -ac 1 -ar 22050 -f s16le voice.raw
./flashvm_examples_multimedia_microphone_spectral_main 22050 voice.raw filtered.raw
ffmpeg -f s16le -ar 22050 -ac 1 -i filtered.raw filtered.wav
```

Пример регистрируется при FVM_BUILD_EXAMPLES=ON; для сырого PCM внешний
кодек не требуется. Команды FFmpeg выше используют little-endian PCM
(Linux/Android x64 и arm64), для big-endian — s16be.

Для живого нативного захвата вызовите [fvm_avm1_microphone_set_spectral_mode](../../../doc/FVM_AVM1_MICROPHONE_SET_SPECTRAL_MODE.ru.md)
после явного разрешения. [fvm_avm1_microphone_get_spectral_mode](../../../doc/FVM_AVM1_MICROPHONE_GET_SPECTRAL_MODE.ru.md)
сообщает режим/задержку. Далее подавайте [fvm_avm1_microphone_frame](../../../doc/FVM_AVM1_MICROPHONE_FRAME.ru.md).
Офлайн-утилита использует тот же внутренний фильтр для сравнения.
Это экспериментальное разделение спектров, не адаптивный AEC.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:47](../../../include/flashvm/avm1_microphone.h#L47) |
| `fvm_avm1_microphone_get_spectral_mode` | function | [include/flashvm/microphone_spectral.h:38](../../../include/flashvm/microphone_spectral.h#L38) |
| `fvm_avm1_microphone_set_spectral_mode` | function | [include/flashvm/microphone_spectral.h:29](../../../include/flashvm/microphone_spectral.h#L29) |
<!-- source-links:end -->
