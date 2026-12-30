# fvm_avm2_net_stream_set_mp4_metadata

[English](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.md) · [R36](SWF35_SUBSET.ru.md) · [Объявление C89](../include/flashvm/avm2_net_stream.h) · [Разбор](../src/standard/connection/mp4_metadata.cpp)

Хост при смене контейнера может передать полный блок `moov` исходного MP4
для того же потока, который он доставляет порциями FLV. В потоке владельца
`context`, вне сборки мусора и разрушения, передайте удерживаемый `stream`
и ненулевой `serial` принятого запроса. Дождитесь возврата из `play`,
вызовите функцию до первого байта тела ответа. Хост владеет буфером
`bytes` до возврата. Размер `size` включает заголовок 8 или 16 байт.
Выбранные поля копируются синхронно. Повторный успешный вызов заменяет
предыдущие данные. При передаче заголовка скрипт не вызывается.

### Фрагмент интеграции C89

Функция ниже продолжает обычную передачу FLV при неподдерживаемом формате
или профиле. Хост затем передаёт оставшиеся порции и завершение с тем же
номером запроса.

```c
#include "flashvm/avm2_net_stream.h"
#include "flashvm/avm1_data.h"

FVM_Result submit_first_chunk(FVM_Context *context, FVM_Object *stream,
    unsigned long serial, const void *moov, size_t length, const void *flv, size_t count)
{
    FVM_Result status = fvm_avm2_net_stream_set_mp4_metadata(context, stream, serial, moov, length);
    if (status != FVM_OK && status != FVM_UNSUPPORTED)
    {
        return status;
    }
    return fvm_avm1_data_update(context, stream, serial, FVM_AVM1_DATA_CHUNK, flv, count);
}
```

### Результаты и срок жизни

- [`FVM_OK`](../include/flashvm/flashvm.h#L44) сохраняет копию до закрытия или замены источника.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает ошибку владельца, буфера, состояния GC, размера блока, повтор заголовка или неверный UTF-8 выбранной строки.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) означает просроченный или чужой номер запроса, RTMP или позднюю передачу.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) означает профиль до FP20, отсутствие доступных полей, неоднозначный выбор дорожки, неизвестную версию матрицы или превышение лимита.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) означает нехватку памяти. Любая ошибка сохраняет предыдущий заголовок.

Предел входа составляет 1 МиБ, предел посещений блоков равен 4096 с учётом
второго прохода по выбранной дорожке. Требуется ровно одна видеодорожка с
`vide` в `mdia.hdlr`. Размеры блоков задаются явно. С эффективного FP24
до 16 строк из UUID v1 этой дорожки поступают в `info.sphericalVideoInfo`
по порядку, без NUL, проверки XML и обращений к внешним ресурсам.

Начиная с [FP20](https://community.adobe.com/questions-638/12-28-2015-release-flash-player-20-709581)
передаются доступные `movieHeaderBoxMatrix` и `trackHeaderBoxMatrix`.
Предварительный формат FlashVM для каждой матрицы — Array из девяти чисел
в порядке файла. Индексы 2, 5 и 8 имеют формат 2.30 со знаком, остальные
16.16 со знаком. Повороты с единичным масштабом и шагом 90° складываются по
модулю 360 для StageVideo AUTO и заменяют угол FLV. Перенос игнорируется.
При прочих преобразованиях остаётся угол FLV. Ручная настройка плоскости
имеет приоритет. Поля хоста заменяют одноимённые поля AMF, остальные поля
AMF сохраняются. Заголовки поступают и без тега метаданных FLV. Читать их
нужно в `client.onMetaData(info)`. Перемотка в начало повторяет вызов.
См. [тест порционной передачи](../tests/stage_video_mp4.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
