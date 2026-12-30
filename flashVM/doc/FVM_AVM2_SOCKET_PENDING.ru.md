# fvm_avm2_socket_pending

[English](FVM_AVM2_SOCKET_PENDING.md) · [Обзор](AVM2_OUTPUT_PROGRESS.ru.md) ·
[Урок с исходниками](../examples/actionscript/swf13_output_progress/README.ru.md)

Получить число ожидающих отправки байтов инициализированного нативного
AS3 Socket без извлечения данных. Подключить
[flashvm/avm2_socket.h](../include/flashvm/avm2_socket.h) и слинковать
FlashVM. Объявление совместимо с C89.

```c
FVM_Result fvm_avm2_socket_pending(FVM_Context *context, FVM_Object *socket, size_t *out);
```

| Аргумент | Назначение |
| --- | --- |
| context | Заимствованный контекст-владелец VM. |
| socket | Заимствованный живой удерживаемый инициализированный Socket данного контекста. |
| out | Записываемый size_t для числа байтов, не битов, пакетов или миллисекунд. |

При [`FVM_OK`](../include/flashvm/flashvm.h#L44) записывается сумма байтов буфера и неотправленной очереди,
либо ноль без соединения. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) для null, объекта другого
контекста, не Socket, либо при GC или разрушении VM. [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) при
непредставимой в size_t сумме. При ошибке out сохранён.
Только в потоке владельца: без сетевого ввода-вывода, выделения памяти
и обратных вызовов, лишь короткий мьютекс очереди. Не хранить указатель
после окончания его удержания. Рабочий поток может отправить новые
байты сразу после возврата. Счётчик позволяет регулировать нагрузку;
это не подтверждение удалённым приложением. Вызов хоста не зависит от профиля.

```c
size_t bytes;
FVM_Result status = fvm_avm2_socket_pending(context, socket, &bytes);
if (status == FVM_OK && bytes == 0)
{
    /* Очередь хоста опустела, это не удалённое подтверждение. */
}
```

См. [реализацию](../src/avm2/socket.cpp), [очередь задачи](../src/standard/connection/xml_socket_job.cpp)
и [руководство Socket](AVM2_SOCKET.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../include/flashvm/avm2_socket.h#L27) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:234](../src/core/runtime.hpp#L234) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
