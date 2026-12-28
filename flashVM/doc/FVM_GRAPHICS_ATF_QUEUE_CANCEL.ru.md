# fvm_graphics_atf_queue_cancel

[English](FVM_GRAPHICS_ATF_QUEUE_CANCEL.md) · [ATF](GRAPHICS_ATF.ru.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Подавить дальнейшую доставку результата отправленного запроса.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_cancel(FVM_GraphicsAtfQueue *queue,
    unsigned long ticket);
```

| Параметр | Значение |
|---|---|
| queue | Живая очередь последовательного владельца. |
| ticket | Ненулевой ID, полученный в submit этой очереди. |

OK подавляет результат независимо от фазы работы. Ожидающий или готовый запрос удаляется сразу. Если decode активен, поток завершится приватно и удалит результат; резерв держится до очистки. Нет принудительной остановки потока, ожидания кодека, доступа к устройству или callback. NOT_FOUND: неизвестный, ранее отменённый либо переданный ID. INVALID_ARGUMENT: null или нулевой ID. Отмена не отзывает уже переданное изображение.

Пример: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.ru.md).

[create](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) · [submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_cancel` | function | [include/flashvm/graphics_atf_queue.h:90](../include/flashvm/graphics_atf_queue.h#L90) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
