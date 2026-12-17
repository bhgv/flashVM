# fvm_avm1_set_data_request_ex

[English](FVM_AVM1_SET_DATA_REQUEST_EX.md) · [Объекты данных](AVM1_XML_DATA.ru.md) · [Доставка событий](FVM_AVM1_DATA_UPDATE.ru.md)

Назначает очередь хоста для GET и POST от XML и LoadVars. Подключите
`flashvm/avm1_data.h` и библиотеку FlashVM.

```c
FVM_Result fvm_avm1_set_data_request_ex(FVM_Context *context,
                                        FVM_AVM1DataRequestEx request,
                                        void *userdata);
```

`context` — живой контекст-владелец. VM вызывает `request` в его потоке
при исполнении метода ActionScript. Обработчик получает контекст,
объект-получатель, заимствованную [`FVM_AVM1DataRequestInfo`](../include/flashvm/avm1_data.h#L42), ненулевой
номер запроса и `userdata`.

| Поле запроса | Значение |
| --- | --- |
| `struct_size` | Размер этой версии структуры. |
| `url`, `url_size` | Адрес и точная длина в байтах. Относительные адреса разрешаются от вызывающего фильма. |
| `method` | [`FVM_AVM1_DATA_GET`](../include/flashvm/avm1_data.h#L20) или [`FVM_AVM1_DATA_POST`](../include/flashvm/avm1_data.h#L21). |
| `body`, `body_size` | Байты POST и точный размер. У GET указатель и размер нулевые. |
| `headers`, `header_count` | Массив проверенных пар [`FVM_AVM1DataHeader`](../include/flashvm/avm1_data.h#L33) со строками с завершающим нулём. У GET указатель и число пар нулевые. В POST входит Content-Type. |
| `flags` | Необязательные возможности. Если `struct_size` включает поле и задан [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22), приложение может передавать [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17). |

Верните [`FVM_OK`](../include/flashvm/flashvm.h#L44), когда запрос принят. При отказе очереди метод
ActionScript возвращает false. Отказ выделения памяти передаётся как ошибка
VM. Чтобы удержать запрос, скопируйте URL, тело, строки заголовков и закрепите
получателя через `fvm_gc_pin()`. Выполняйте ввод-вывод за пределами
обработчика. Доставляйте прогресс и итог в потоке-владельце через
`fvm_avm1_data_update()` с тем же номером запроса. Для HTTP доставьте
[`FVM_AVM1_DATA_HTTP_STATUS`](../include/flashvm/avm1_data.h#L16) перед событием тела ответа.

Контекст заимствует `userdata` до следующей регистрации или уничтожения.
Регистрация заменяет предыдущего получателя GET. Два нулевых указателя
останавливают приём новых запросов. Временем жизни и отменой уже принятых
запросов управляет хост. Регистрация возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44), а при неверном
состоянии контекста или `userdata` без обработчика — [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47).

Настольный плеер копирует запрос при постановке в очередь, передаёт байты
в рабочий поток, доставляет события владельцу VM и снимает закрепление.
[Заголовок](../include/flashvm/avm1_data.h) · [Очередь](../frontend/common/player_impl/navigation_requests.inc) · [Доставка](../frontend/common/player_impl/resource_service.inc)

Флаг [`FVM_AVM1_DATA_MEDIA_POLICY`](../include/flashvm/avm1_data.h#L24) запрашивает проверку доступа к
пикселям порционного видео. При перенаправлении сохраняйте происхождение
запросившего фильма. Передайте подтверждённый допуск его домену с
[`FVM_AVM1_DATA_MEDIA_POLICY_URL`](../include/flashvm/avm1_data.h#L19) вместо обычного уведомления об итоговом
адресе с тем же номером запроса.
[Контракт доставки](FVM_AVM1_DATA_UPDATE.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_GET` | macro / define | [include/flashvm/avm1_data.h:20](../include/flashvm/avm1_data.h#L20) |
| `FVM_AVM1_DATA_HTTP_STATUS` | macro / define | [include/flashvm/avm1_data.h:16](../include/flashvm/avm1_data.h#L16) |
| `FVM_AVM1_DATA_MEDIA_POLICY` | macro / define | [include/flashvm/avm1_data.h:24](../include/flashvm/avm1_data.h#L24) |
| `FVM_AVM1_DATA_MEDIA_POLICY_URL` | macro / define | [include/flashvm/avm1_data.h:19](../include/flashvm/avm1_data.h#L19) |
| `FVM_AVM1_DATA_POST` | macro / define | [include/flashvm/avm1_data.h:21](../include/flashvm/avm1_data.h#L21) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../include/flashvm/avm1_data.h#L81) |
| `FVM_AVM1DataHeader` | struct | [include/flashvm/avm1_data.h:33](../include/flashvm/avm1_data.h#L33) |
| `FVM_AVM1DataRequestEx` | callback typedef | [include/flashvm/avm1_data.h:66](../include/flashvm/avm1_data.h#L66) |
| `FVM_AVM1DataRequestInfo` | struct | [include/flashvm/avm1_data.h:42](../include/flashvm/avm1_data.h#L42) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
