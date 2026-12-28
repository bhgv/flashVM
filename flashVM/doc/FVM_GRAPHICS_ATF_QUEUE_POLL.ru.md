# fvm_graphics_atf_queue_poll

[English](FVM_GRAPHICS_ATF_QUEUE_POLL.md) · [ATF](GRAPHICS_ATF.ru.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Забрать старейший неотменённый результат на потоке владельца.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_poll(FVM_GraphicsAtfQueue *queue,
    FVM_GraphicsAtfCompletion *out);
```

| Параметр | Значение |
|---|---|
| queue | Живая очередь последовательного владельца. |
| out | Доступная для записи структура результата; struct_size = sizeof(*out). |

OK передаёт один результат, включая отказ кодека: проверить out->ticket и out->result. При успехе декодера image — собственное неизменяемое изображение, при отказе NULL. NOT_FOUND — результата пока нет; INVALID_ARGUMENT — отсутствует очередь/выход или неверен struct_size. При не-OK все поля прежние. Poll не ждёт кодек, mutex защищает короткую операцию списка. Не публикует в устройство и не вызывает callback. Переданное изображение не учитывается в лимите очереди, переживает её удаление, освобождается вызывающим. Публиковать только владельцем графики в совпадающую живую текстуру.

Пример: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.ru.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) · [submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_poll` | function | [include/flashvm/graphics_atf_queue.h:76](../include/flashvm/graphics_atf_queue.h#L76) |
| `FVM_GraphicsAtfCompletion` | struct | [include/flashvm/graphics_atf_queue.h:20](../include/flashvm/graphics_atf_queue.h#L20) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
