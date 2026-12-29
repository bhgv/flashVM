# fvm_context_set_avm2_local_sandbox

[English](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md) · [SWF34](SWF34_SUBSET.ru.md#targets) · [AVM2](AVM2_API_PROFILE.ru.md) · [C90](../examples/embedding/avm2_api_profile/README.ru.md)

```c
#include "flashvm/avm2_api_profile.h"
FVM_Result fvm_context_set_avm2_local_sandbox(FVM_Context *context, FVM_AVM2LocalSandbox mode);
```

Подключите FlashVM. Выберите локальную политику AVM2 в потоке владельца
заимствованного свободного контекста до загрузки и запуска работ.
При успехе возвращается [`FVM_OK`](../include/flashvm/flashvm.h#L44). Нулевой, активный, загруженный или
закрываемый контекст и неизвестный режим дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
с сохранением настроек. Синхронный вызов не удерживает указателей,
не выделяет память, не вызывает хост и не выполняет ввод-вывод.
Настройка сохраняется до уничтожения контекста, включая замену фильма.

| mode | Действие для локального AVM2 |
| --- | --- |
| [`FVM_AVM2_LOCAL_AUTO`](../include/flashvm/avm2_api_profile.h#L53) | По умолчанию. Сетевой режим для корня или вызывающего SWF34+ либо явного профиля FP23+. В остальных случаях сохраняется прежняя маршрутизация. Снижение предела API не открывает файлы для SWF34+. |
| [`FVM_AVM2_LOCAL_FILE`](../include/flashvm/avm2_api_profile.h#L54) | localWithFile. Разрешено чтение смонтированных файлов. Заблокированы соединения сокетов, обращения к контейнеру и загрузка политики. |
| [`FVM_AVM2_LOCAL_NETWORK`](../include/flashvm/avm2_api_profile.h#L55) | localWithNetwork. Запрещены локальные загрузки VFS. Для сетевых мостов сохраняются правила хоста. |
| [`FVM_AVM2_LOCAL_TRUSTED`](../include/flashvm/avm2_api_profile.h#L56) | localTrusted. Разрешены оба пути с проверками провайдеров. Используйте лишь для контекста с доверенным локальным содержимым. |

Задавайте источники фильмов до исполнения. При новой политике корень
или потомок с адресом HTTP(S) получает режим remote без доступа к VFS.
Неизвестная схема и отсутствие корня трактуются консервативно.
Worker получает файловое ограничение либо только сетевой режим без
доверия и обратных вызовов родителя. Разным уровням локального доверия
нужны отдельные контексты.

Чтение смонтированных файлов через Loader.load, URLLoader.load и
URLStream.load проверяется до замены очереди. Снимки ByteArray и
выгрузка остаются доступны. До вызова провайдера проверяются Socket.connect,
создание и подключение XMLSocket, ExternalInterface.call/addCallback,
Security.loadPolicyFile, нелокальный NetConnection.connect и передачи
FileReference. В ограниченных режимах Sound.load, NetStream.play без RTMP
и sendToURL различают относительные пути и явные адреса HTTP(S).
Отказ даёт SecurityError 2148 по правилам FlashVM. Настройка не монтирует
файлы, не выдаёт междоменных разрешений и не проверяет перенаправления
за хост. Провайдер самостоятельно проверяет конечный адрес, разрешение
и происхождение ответа.

```c
FVM_Result restrict_local_movie(FVM_Context *context)
{
    return fvm_context_set_avm2_local_sandbox(context, FVM_AVM2_LOCAL_NETWORK);
}
```

[Security](https://airsdk.dev/reference/actionscript/3.0/flash/system/Security.html) · [avm2_local_sandbox.cpp](../tests/avm2_local_sandbox.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_LOCAL_AUTO` | enum constant | [include/flashvm/avm2_api_profile.h:53](../include/flashvm/avm2_api_profile.h#L53) |
| `FVM_AVM2_LOCAL_FILE` | enum constant | [include/flashvm/avm2_api_profile.h:54](../include/flashvm/avm2_api_profile.h#L54) |
| `FVM_AVM2_LOCAL_NETWORK` | enum constant | [include/flashvm/avm2_api_profile.h:55](../include/flashvm/avm2_api_profile.h#L55) |
| `FVM_AVM2_LOCAL_TRUSTED` | enum constant | [include/flashvm/avm2_api_profile.h:56](../include/flashvm/avm2_api_profile.h#L56) |
| `FVM_AVM2LocalSandbox` | enum | [include/flashvm/avm2_api_profile.h:51](../include/flashvm/avm2_api_profile.h#L51) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:64](../include/flashvm/avm2_api_profile.h#L64) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
