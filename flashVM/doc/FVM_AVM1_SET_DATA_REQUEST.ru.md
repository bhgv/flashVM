# fvm_avm1_set_data_request

[English](FVM_AVM1_SET_DATA_REQUEST.md) · [Загрузка данных](AVM1_XML_DATA.ru.md) · [Доставка](FVM_AVM1_DATA_UPDATE.ru.md)

Назначает хосту получатель GET для `XML.load()`, `LoadVars.load()` и
`LoadVars.sendAndLoad(..., "GET")`. Подключите
`flashvm/avm1_data.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_set_data_request(FVM_Context *context,
                                    FVM_AVM1DataRequest request,
                                    void *userdata);
```

`context` обозначает живой контекст. `request` вызывается синхронно
из его потока-владельца для постановки запроса в очередь. Обработчик
получает контекст, объект назначения, URL и его длину в байтах, ненулевой
номер запроса и `userdata`. Верните [`FVM_OK`](../include/flashvm/flashvm.h#L44) после постановки в очередь.
Другие результаты отклоняют запрос. Вызов ActionScript возвращает false
при отказе и передаёт ошибку выделения памяти в VM.

Для удержания после выхода из обработчика скопируйте URL и закрепите объект
через `fvm_gc_pin()`. Вывод и ввод выполняйте вне обработчика. После
получения данных передайте закреплённый объект и номер в
`fvm_avm1_data_update()` в потоке-владельце. Снимите закрепление при
завершении или отмене запроса хостом.

Контекст заимствует `userdata` до замены или уничтожения. Передача двух
нулевых указателей отключает новые загрузки. Результат [`FVM_OK`](../include/flashvm/flashvm.h#L44) означает
успех регистрации. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает неверное состояние
контекста или ненулевой `userdata` с нулевым обработчиком. Регистрация
сама по себе не запускает загрузку и не отменяет прежние запросы.
Для приёма POST используйте [расширенный обработчик](FVM_AVM1_SET_DATA_REQUEST_EX.ru.md).

[Объявление](../include/flashvm/avm1_data.h) · [Привязка плеера](../frontend/common/player_impl/navigation_requests.inc) · [Тест применения](../tests/standard_xml_data.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:114](../include/flashvm/avm1_data.h#L114) |
| `fvm_avm1_set_data_request` | function | [include/flashvm/avm1_data.h:71](../include/flashvm/avm1_data.h#L71) |
| `FVM_AVM1DataRequest` | callback typedef | [include/flashvm/avm1_data.h:56](../include/flashvm/avm1_data.h#L56) |
| `FVM_Context` | struct | [src/core/runtime.hpp:344](../src/core/runtime.hpp#L344) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
