# fvm_avm1_set_external_host

[English](FVM_AVM1_SET_EXTERNAL_HOST.md) · [AVM1](AVM1_HOST_SERVICES.ru.md)

```c
FVM_Result fvm_avm1_set_external_host(FVM_Context *context, FVM_AVM1ExternalHost callback, void *userdata);
```

Устанавливает синхронный обработчик контейнера в активном контексте из потока-владельца. Обработчик и userdata заимствуются до замены или уничтожения контекста. Два нулевых указателя отключают интерфейс. Замена снимает удержание прежних регистраций. Хост разрешает исходящие вызовы и регистрируемые имена.

Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) после установки. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверное состояние контекста либо userdata без обработчика.

AS3 `flash.external.ExternalInterface` использует тот же обработчик.
В контексте без обработчика `available == false`, а `addCallback` и
`call` выдают Error #2067. У нативного подключения нет идентификатора
элемента браузера, поэтому `objectID` равно null. Значение null вместо
функции AS3 удаляет регистрацию после согласия контейнера.
[Подключение AS3](../src/avm2/library_connections.cpp) ·
[Сквозной тест](../tests/fixtures/avm2/demo/Player9HostPolicyMovie.as)

[C ABI](../include/flashvm/avm1_external.h) · [Source / Исходник](../src/standard/external_interface.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
| `FVM_AVM1ExternalHost` | callback typedef | [include/flashvm/avm1_external.h:27](../include/flashvm/avm1_external.h#L27) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
