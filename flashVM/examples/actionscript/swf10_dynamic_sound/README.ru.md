# Урок: выдача двух блоков динамического звука

[English](README.md) · [Исходник](SoundDynamicTutorial.as) · [Sound.play](../../../doc/AVM2_SOUND_PLAY.ru.md) · [Архитектура](../../../doc/AVM2_SWF10_DYNAMIC_SOUND.ru.md)

Приложение само производит данные — без файла, декодера и сети. Короткий оригинальный калибровочный сигнал низкого уровня передаётся общему нативному микшеру. В тестовом хосте физический выход не открывается; каждая входная пара и смешанный кадр сравниваются с независимым целочисленным эталоном.

## Сборка и запуск

Из корня репозитория используйте CMake, инструменты C/C++, включённый JIT и Java. Существующий закреплённый репозиторий Ruffle ASC версии 02ba23c03a2c777d05ccc74af0cd5d733a23aebd нужен для объявлений и компилятора, не его runtime.

```sh
cmake -S flashVM -B build-audio -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_BUILD_TESTS=ON
cmake --build build-audio --target flashvm_tests_avm2_sound_dynamic
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-audio/flashvm_tests_avm2_sound_dynamic flashVM/examples/actionscript/swf10_dynamic_sound/SoundDynamicTutorial.as
```

Тест компилирует оба варианта ASC в SWF 10 и запускает оба настоящих режима VM. Ожидаемая трасса:

```text
queued
block 0 4096
block 4096 32
complete true
```

1. Создать Sound без URLRequest, подписаться на SampleDataEvent.SAMPLE_DATA и вызвать play. Если хост не поддерживает потоковый PCM, канал равен null.
2. Подписаться на SOUND_COMPLETE полученного канала. Первый запрос происходит при следующем опросе владельца. Event.position — позиция кадра, а не байтов и не миллисекунд.
3. Записывать ровно два float32 на кадр через event.data.writeFloat: амплитуда ±0,125, оба канала одинаковы. Сначала выдать 4096 кадров. Общий хост/микшер владеет собственной копией и воспроизводит её.
4. В позиции 4096 записать последние 32 кадра. Менее 2048 кадров закрывают генерацию. Дождаться естественного завершения канала, снять подписки. Для отмены использовать channel.stop: естественного завершения не будет.

| API | Назначение |
|---|---|
| [Sound.play](../../../doc/AVM2_SOUND_PLAY.ru.md) | Создать канал с отложенным первым событием; null при отсутствии возможностей. |
| [SampleDataEvent](../../../doc/AVM2_SWF10_SAMPLE_DATA_EVENT.ru.md) | Новый управляемый ByteArray и позиция кадра. |
| ByteArray.writeFloat / endian | Записать значение канала в заданном порядке; два на кадр. |
| SoundChannel.stop / Event.SOUND_COMPLETE | Отмена или естественное доигрывание. |
| [Общий C-конвертер](../../../doc/FVM_SOUND_SAMPLE_DATA_PCM.ru.md) | Ограниченный float32 в S16; общий путь JIT и интерпретатора. |

Настоящий автономный проигрыватель должен установить потоковый аудиохост и достаточно часто опрашивать контекст. Этот пример не доказывает задержку звукового устройства; текущие границы в руководстве.
