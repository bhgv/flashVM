# Фоновое декодирование текстуры ATF

[English](README.md) · [Руководство ATF](../../../doc/GRAPHICS_ATF.ru.md) · [Исходник](main.c)

CPU-декодирование выполняется в рабочем потоке, не получающем VM, гостевой ByteArray или графическое устройство. Пример строит оригинальную старую текстуру BC1 размером 2×2, создаёт очередь на один запрос с точным резервом 27+16 байтов, отправляет префикс и немедленно обнуляет исходный массив. Поток имеет собственную копию. Владелец опрашивает очередь до готовности, проверяет ID и статус кодека, затем удаляет очередь. Переданное изображение остаётся живым. На владельце создать CPU-устройство и текстуру с одним mip, опубликовать изображение, прочитать и проверить все четыре пикселя. При любой ошибке join потока и удаление устройства/изображения.

Из корня репозитория (Linux, GCC, POSIX threads):

```sh
gcc -std=c90 -IflashVM/include -IflashVM/ports -pthread \
    flashVM/examples/embedding/graphics_atf_queue/main.c \
    flashVM/src/capi/graphics_async/atf_queue.c \
    flashVM/ports/linux/thread.c flashVM/ports/linux/channel_sync.c \
    flashVM/src/capi/graphics*.c flashVM/src/capi/agal*.c -lm -o /tmp/fvm-atf-queue
/tmp/fvm-atf-queue
```

Ожидается: `ATF queue: 4 pixels 255 0 0 255`. CMake при FVM_BUILD_EXAMPLES обнаруживает пример. В графическом хосте вызывать poll из существующего цикла событий вместо короткой внутренней паузы CLI. При таймауте удаление дожидается активного decode. Нет callback из рабочего потока, доступа к GPU до публикации владельцем, событий гостя и асинхронной передачи GPU.

| API | Назначение |
|---|---|
| [fvm_graphics_atf_queue_create](../../../doc/FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) | Создать постоянный поток с лимитами количества и байтов, владеть очередью. |
| [fvm_graphics_atf_queue_submit](../../../doc/FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) | Проверить/скопировать префикс, вернуть ID, не ожидая decode. |
| [fvm_graphics_atf_queue_poll](../../../doc/FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) | Получить результат без ожидания, передать владение изображением при успехе. |
| [fvm_graphics_atf_queue_cancel](../../../doc/FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) | При необходимости отменить непрочитанный ID, без доставки; активный кодек доработает приватно. |
| [fvm_graphics_atf_queue_destroy](../../../doc/FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md) | Отбросить непрочитанные работы и join даже при ошибке. |
| [fvm_graphics_device_config_init](../../../doc/FVM_GRAPHICS_DEVICE_CONFIG_INIT.md) | Инициализировать настройки устройства владельца. |
| [fvm_graphics_device_create_cpu](../../../doc/FVM_GRAPHICS_DEVICE_CREATE_CPU.md) | Создать собственное эталонное устройство. |
| [fvm_graphics_texture_create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.ru.md) | Создать хранилище текстуры устройства. |
| [fvm_graphics_texture_upload_atf_image](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md) | Заимствовать изображение, атомарно опубликовать владельцем; здесь без scratch. |
| [fvm_graphics_texture_read](../../../doc/FVM_GRAPHICS_TEXTURE_READ.ru.md) | Скопировать точные RGBA-байты в буфер вызывающего. |
| [fvm_graphics_device_destroy](../../../doc/FVM_GRAPHICS_DEVICE_DESTROY.md) | Удалить своё устройство вместе с текстурами. |
| [fvm_graphics_atf_image_destroy](../../../doc/FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) | Независимо удалить переданное CPU-изображение. |

[Тест очереди](../../../tests/graphics_atf_queue.c) также проверяет отказ декодера, лимиты, отмену и повторное использование FIFO.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_image_destroy` | function | [include/flashvm/graphics_atf.h:120](../../../include/flashvm/graphics_atf.h#L120) |
| `fvm_graphics_atf_queue_cancel` | function | [include/flashvm/graphics_atf_queue.h:90](../../../include/flashvm/graphics_atf_queue.h#L90) |
| `fvm_graphics_atf_queue_create` | function | [include/flashvm/graphics_atf_queue.h:45](../../../include/flashvm/graphics_atf_queue.h#L45) |
| `fvm_graphics_atf_queue_destroy` | function | [include/flashvm/graphics_atf_queue.h:102](../../../include/flashvm/graphics_atf_queue.h#L102) |
| `fvm_graphics_atf_queue_poll` | function | [include/flashvm/graphics_atf_queue.h:76](../../../include/flashvm/graphics_atf_queue.h#L76) |
| `fvm_graphics_atf_queue_submit` | function | [include/flashvm/graphics_atf_queue.h:62](../../../include/flashvm/graphics_atf_queue.h#L62) |
| `fvm_graphics_device_config_init` | function | [include/flashvm/graphics_device.h:115](../../../include/flashvm/graphics_device.h#L115) |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:130](../../../include/flashvm/graphics_device.h#L130) |
| `fvm_graphics_device_destroy` | function | [include/flashvm/graphics_device.h:136](../../../include/flashvm/graphics_device.h#L136) |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:53](../../../include/flashvm/graphics_texture.h#L53) |
| `fvm_graphics_texture_read` | function | [include/flashvm/graphics_texture.h:143](../../../include/flashvm/graphics_texture.h#L143) |
| `fvm_graphics_texture_upload_atf_image` | function | [include/flashvm/graphics_atf.h:134](../../../include/flashvm/graphics_atf.h#L134) |
<!-- source-links:end -->
