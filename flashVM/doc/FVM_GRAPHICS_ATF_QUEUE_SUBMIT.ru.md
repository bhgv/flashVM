# fvm_graphics_atf_queue_submit

[English](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.md) · [ATF](GRAPHICS_ATF.ru.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Проверить разметку ATF, скопировать префикс и запланировать CPU-декодирование.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_submit(FVM_GraphicsAtfQueue *queue,
    const void *data, size_t available_bytes, unsigned long *ticket);
```

| Параметр | Значение |
|---|---|
| queue | Живая очередь последовательного владельца. |
| data | Стабильные доступные байты от сигнатуры ATF; нужны только до возврата. |
| available_bytes | Доступные байты входа; хвост вне объявленного префикса игнорируется и не копируется. |
| ticket | Выходной уникальный ненулевой unsigned long в пределах очереди. |

OK означает допуск, не завершение. Probe может вернуть INVALID_ARGUMENT или UNSUPPORTED; неверные биты кодека могут дать ошибку позже при доставке. OUT_OF_MEMORY: суммарный лимит, число записей, переполнение размера либо отказ выделения. ERROR: исчерпан ULONG_MAX без повторного использования ID. При отказе нет запроса, *ticket прежний. Владелец проверяет разметку и делает одну копию, не ждёт decode. До запуска резервируются и вход, и точный RGBA даже при сильном разворачивании. Без удержания устройства и гостя.

Пример: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.ru.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_submit` | function | [include/flashvm/graphics_atf_queue.h:62](../include/flashvm/graphics_atf_queue.h#L62) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
