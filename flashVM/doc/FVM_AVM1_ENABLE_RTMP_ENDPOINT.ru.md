# Разрешить одно приложение RTMP для локального SWF

[English](FVM_AVM1_ENABLE_RTMP_ENDPOINT.md) · [Воспроизведение RTMP](AVM1_NET_STREAM.ru.md)

```c
#include <flashvm/avm1_data.h>

FVM_Result fvm_avm1_enable_rtmp_endpoint(FVM_Context *context, FVM_Object *root, const char *endpoint);
```

Зарегистрируйте [постоянный транспорт](FVM_AVM1_SET_RTMP_TRANSPORT.ru.md)
или расширенный обработчик через [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L78).
Вызовите функцию в потоке владельца контекста. Передайте действующий
MovieClip `root` из `context` и адрес приложения вида `rtmp://host:port/app`.
Постоянный транспорт также принимает литерал IPv6 в квадратных скобках
и схему `rtmps`. Имя DNS ASCII или IPv4 доступны обоим транспортам.
Явный порт задаётся в пределах 1024–65535. Имена приложения и потока
содержат до 127 букв ASCII, цифр, точек, подчёркиваний или дефисов.

При [`FVM_OK`](../include/flashvm/flashvm.h#L44) функция закрепляет корень, копирует адрес и заменяет прежнее
разрешение. Неверный адрес, отсутствие аргумента и чужой корень дают
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). При нехватке памяти возможен [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).
При отказе прежнее разрешение сохраняется. Перед отправкой запроса VM
проверяет исходный корень на диске и UseNetwork. Транспортом и доступом
к указанному адресу управляет хост.

Например, плеер Linux применяет `--rtmp-endpoint rtmp://media.example:1935/live`
перед запуском корня. Фильм подключается к этому адресу и вызывает
`NetStream.play("demo")`. Отзыв и замена поставщика выполняются по
[правилам допуска loopback](FVM_AVM1_ENABLE_LOCAL_RTMP.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_enable_rtmp_endpoint` | function | [include/flashvm/avm1_data.h:96](../include/flashvm/avm1_data.h#L96) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:78](../include/flashvm/avm1_data.h#L78) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:217](../src/core/runtime.hpp#L217) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
