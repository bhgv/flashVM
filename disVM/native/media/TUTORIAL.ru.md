# Урок: маунт аудиоустройства в DisVM

[English](TUTORIAL.md) · [Обзор](README.ru.md) · [C API](REFERENCE.ru.md)

Используем [приложение Limbo](tests/mounted.b) и
[скрипт запуска](tests/mounted.py) в исходниках. Маршрут проверяется без
звуковой карты или микрофона: демонстрационный драйвер повторяет байты
0..255 и проверяет записанные байты. Это тест службы, не звуковой пример.

1. Соберите hosted StyxRPC SDK и нативный Linux64 DisVM с соответствующим
   bootstrap-компилятором Limbo. Установите SDK, запомните его префикс.
2. В пустом каталоге сборки сконфигурируйте CMake-проект устройства:

   ```sh
   cmake /path/to/flashVM/disVM/native/media \
     -DDVM_MEDIA_HOSTED=ON -DCMAKE_PREFIX_PATH=/path/to/sdk \
     -DDVM_MEDIA_DISVM=/path/to/build-disvm/disvm \
     -DDVM_MEDIA_LIMBO=/path/to/build-disvm/bootstrap/limbo-bootstrap
   cmake --build .
   ctest --output-on-failure
   ```

3. CTest компилирует Limbo-исходник bootstrap-компилятором во время теста.
   Скрипт запускает отдельный C-провайдер, выдаёт пару сокетов,
   монтирует её в `/media` через `--raw` и проверяет оба режима VM.
   Ожидается `PASS mounted PCM capture and playback` (см. `ctest -V`).
4. Limbo-приложение читает `/media/audioctl`, дважды открывает
   `/media/audio` (OREAD / OWRITE), читает блоки по 257 байт, проверяет
   непрерывность и пишет обратно. Обычные дескрипторы Sys сохраняют свои
   позиции. Провайдер проверяет точное число кадров и закрытия.

Для физического устройства выберите [команду PCM](reference/device.ru.md);
хост должен выдать подключённый дескриптор. Маунт:
`disvm --styx-mount-fd FD --raw --at /media -- application.dis`.
Не запускайте тест байтовой последовательности на реальном выводе:
он ожидает точные байты искусственного драйвера, а не является аудиомонитором.
Используйте реальный аудиоисточник согласованного формата. Не предполагается
фиксированный гостевой путь или fallback к нативному аудио из гостя.
