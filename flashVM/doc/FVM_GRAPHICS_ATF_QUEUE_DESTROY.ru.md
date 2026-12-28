# fvm_graphics_atf_queue_destroy

[English](FVM_GRAPHICS_ATF_QUEUE_DESTROY.md) · [ATF](GRAPHICS_ATF.ru.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Остановить поток, отбросить оставшиеся работы и освободить очередь.

```c
#include <flashvm/graphics_atf_queue.h>
void fvm_graphics_atf_queue_destroy(FVM_GraphicsAtfQueue *queue);
```

| Параметр | Значение |
|---|---|
| queue | Собственная живая очередь либо NULL (нет действий). |

Возвращаемого значения нет. Новые ожидающие запросы не берутся, поток join, непрочитанные результаты и служебные ресурсы удаляются. Может ждать один текущий decode; для чувствительного к задержке обработчика учитывать ожидание. Без вызовов гостя/устройства. Все предыдущие обращения должны завершиться, после удаления указатель недействителен. Уже переданные изображения остаются собственностью вызывающего.

Пример: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.ru.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) · [submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_destroy` | function | [include/flashvm/graphics_atf_queue.h:102](../include/flashvm/graphics_atf_queue.h#L102) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
<!-- source-links:end -->
