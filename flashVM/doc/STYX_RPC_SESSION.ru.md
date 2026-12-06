# fvm_styxrpc_session_bind

[English](STYX_RPC_SESSION.md) · [Заголовок](../include/flashvm/styxrpc_session.h) · [Исходник](../src/styxrpc/session.c) · [Закрытие](STYX_RPC_SESSION_CLOSE.ru.md)

Подключите `flashvm_styxrpc` и `flashvm/styxrpc_session.h`.

```c
FVM_Result fvm_styxrpc_session_bind(FVM_Context *context, FVM_StyxRpcSession *binding,
    struct StyxClient *client, const StyxRpcProgram *program, FVM_Value *object);
```

В потоке владельца контекста передайте обнулённую привязку в постоянной памяти
хоста и смонтированную сессию. Файловые операции и обычные вызовы допускают
нулевой `program`. Для контекстного вызова укажите ненулевой PID во встречном
дереве сессии. Необязательный родительский PID и маска скрытия
дескрипторов копируются. Хост публикует `.var`, `.fd` и `.vfs` перед
обслуживанием соединения. Эти колбэки могут использовать данные хоста в
отдельном потоке диспетчера. Объекты FlashVM остаются в потоке владельца.

При успехе `object` получает новый
объект AS. Удержите его GC-корнем или сохраните до следующего выделения
объектов. Привязка однократная и заимствует клиент. Неверный вход даёт
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47), остальные ошибки возвращают API выделения и
регистрации FlashVM. При отказе выход сохраняется.

| Вызов AS | Результат и условия |
| --- | --- |
| [`status()`](STYX_RPC_STATUS.ru.md) | Текущее состояние присоединённой сессии. |
| `stat(path)` | `[status, lengthHigh, lengthLow, mode, directory]`. Длина состоит из двух беззнаковых 32-битных частей. Для скрытых служебных путей статус равен 1. При ошибке метаданные равны нулю или false. |
| `read(path, offset, count)` | `[status, bytes]`. Плотный Array с подтверждённым префиксом до 2048 байтов. EOF даёт успешный короткий результат. |
| `write(path, offset, bytes)` | `[status, confirmedCount]`. Принимает до 2048 собственных индексных свойств со значениями 0–255. Геттеры могут выполняться до отправки. Успешный результат может означать короткую запись. |
| [`call(module, name, args)`](STYX_RPC_CALL.ru.md) | Результат именованной функции с типами из опубликованного интерфейса. |
| [`loadModule(path, ...methods)`](STYX_RPC_LOAD_MODULE.ru.md) | Проверить и загрузить методы. |
| [`intVariable(path, writable)`](STYX_RPC_INT_VARIABLE.ru.md) | Открыть прокси живой переменной. |
| [`newNode(path, permissions, callback)`](STYX_RPC_NEWNODE.ru.md) | Опубликовать файл с колбэком в парном плеере. |
| [`exec(path[, bytes])`](STYX_VFS_EXEC.ru.md) | Вызвать исполняемый узел и вернуть байты ответа. |
| [`openMessages(root, ...types)`](STYX_RPC_OPEN_MESSAGES.ru.md) | Открыть именованный порт UniBus. |

Хост задаёт PID вызывающего, родителя и политику наследования дескрипторов.

Файловые пути разрешаются от [рабочего каталога](STYX_VFS_CD.ru.md) либо
от корня подключения. Смещения — точные целые от 0 до 2⁵³−1. Статусы файловых
операций: 0 — подтверждённая передача, 1 — отказ до работающего доступа к
данным, 2 — подтверждённая ошибка, 3 — неопределённость. Подтверждённый
префикс сохраняет смысл при последующем сбое. Ошибка выделения в VM после
операции не разрешает её повтор. Вызовы и файловые операции синхронны и
используют сроки сессии. Используйте поток владельца, который может ждать.

Привязка должна жить, пока доступны её методы. Закройте её до освобождения
сессии. См. [пример вызова модуля](../tests/styxrpc/peer-caller.as) и
[проверку VFS](../tests/styxrpc/vfs.c).

Для обычных путей и удерживаемых дескрипторов см. [файловые методы vfs и os](STYX_RPC_OS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_session_bind` | function | [include/flashvm/styxrpc_session.h:30](../include/flashvm/styxrpc_session.h#L30) |
| `FVM_StyxRpcSession` | struct | [include/flashvm/styxrpc_session.h:18](../include/flashvm/styxrpc_session.h#L18) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
