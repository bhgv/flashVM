# fvm_graphics_atf_queue_create

[English](FVM_GRAPHICS_ATF_QUEUE_CREATE.md) · [ATF](GRAPHICS_ATF.ru.md) · [API header](../include/flashvm/graphics_atf_queue.h) · [Implementation](../src/capi/graphics_async/atf_queue.c)

Создать постоянный нативный CPU-поток и его закрытую FIFO.

```c
#include <flashvm/graphics_atf_queue.h>
FVM_Result fvm_graphics_atf_queue_create(unsigned int max_jobs,
    size_t max_payload_bytes, FVM_GraphicsAtfQueue **out);
```

| Параметр | Значение |
|---|---|
| max_jobs | Положительный предел 1–1024 записей: ожидающие, активная, непрочитанные результаты, в том числе отменённая активная до очистки. |
| max_payload_bytes | Положительный суммарный предел в байтах: точный ATF-префикс плюс точный RGBA-префикс каждого запроса. Без фиксированных дескрипторов, стека и аллокатора. |
| out | Доступный для записи выходной указатель новой собственной очереди. При отказе неизменен. |

OK передаёт владение очередью. INVALID_ARGUMENT: null out, нулевые пределы либо больше 1024 записей. OUT_OF_MEMORY: отказ выделения. ERROR: отказ mutex/condition или запуска потока. VM и устройство не требуются. Создание и дальнейшие вызовы последовательно выполняет один владелец, закрытый поток не вызывает хост/гостя. Удалять очередь необходимо и без запросов.

Пример: [C90 asynchronous tutorial](../examples/embedding/graphics_atf_queue/README.ru.md).

[submit](FVM_GRAPHICS_ATF_QUEUE_SUBMIT.ru.md) · [poll](FVM_GRAPHICS_ATF_QUEUE_POLL.ru.md) · [cancel](FVM_GRAPHICS_ATF_QUEUE_CANCEL.ru.md) · [destroy](FVM_GRAPHICS_ATF_QUEUE_DESTROY.ru.md) · [Image destroy](FVM_GRAPHICS_ATF_IMAGE_DESTROY.ru.md) · [Owner publication](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_queue_create` | function | [include/flashvm/graphics_atf_queue.h:45](../include/flashvm/graphics_atf_queue.h#L45) |
| `FVM_GraphicsAtfQueue` | struct | [src/capi/graphics_async/atf_queue.c:42](../src/capi/graphics_async/atf_queue.c#L42) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
