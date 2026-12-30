# Разрешения захвата AVM2 по URL источника

[English](AVM2_CAPTURE_GRANTS.md) · [R37](SWF36_SUBSET.ru.md) · [Проверка](../src/standard/capture_origin.cpp)

Хост владеет устройством, проверяет конечный URL фильма и получает согласие
отдельно для камеры и микрофона. Задайте нативный источник через
[`fvm_movieclip_set_source`](../include/flashvm/movieclip.h#L239) до запуска фильма. Удерживайте инициализированный
корень AVM2 во время выдачи. Вызывайте этот фрагмент C89 в потоке владельца
между запусками скрипта, вне обратных вызовов, GC и разрушения контекста.

- [fvm_avm2_set_camera_source_for_movie](../include/flashvm/avm1_camera.h#L50) заменяет камеру и ограничивает Camera.names и getCamera. Отзыв очищает связанные видеоповерхности.
- [fvm_avm2_set_microphone_source_for_movie](../include/flashvm/avm1_microphone.h#L43) заменяет микрофон и ограничивает Microphone.names, getMicrophone и получение расширенного микрофона. Замена останавливает прежний монитор.

### Фрагмент интеграции

```c
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_microphone.h"

FVM_Result grant_selected(FVM_Context *context, FVM_Object *movie,
    const char *label, int audio)
{
    if (audio)
    {
        return fvm_avm2_set_microphone_source_for_movie(context, movie, label);
    }
    return fvm_avm2_set_camera_source_for_movie(context, movie, label);
}

FVM_Result revoke_selected(FVM_Context *context, int audio)
{
    if (audio)
    {
        return fvm_avm1_set_microphone_source(context, 0);
    }
    return fvm_avm1_set_camera_source(context, 0);
}
```

### Контракт

Обе функции принимают владельца `context`, удерживаемый корень `movie`
и непустое имя `name` в UTF-8 с действующим пределом для устройства.
Копируются имя и явный адрес без удержания корня. Требуется URL HTTP(S)
до 4096 байт без управляющих символов, пробелов, обратных косых черт и @.
Автоматической нормализации и подстановки базового пути библиотеки нет.
Выдача одного устройства не меняет другое.

VM сравнивает точные байты адреса текущей активации ABC. Другая схема, порт,
путь, запрос или фрагмент дают пустой список и null при получении. При
неизвестном вызывающем доступ закрыт. Фильмы с идентичным адресом разделяют
разрешение. API ограничивает перечисление и получение. Оно не изымает копии
уже переданных данных и не контролирует ссылку, переданную разрешённым
скриптом другому. Отзывайте доступ до перехода, выгрузки или смены адреса.
Взаимно недоверенные фильмы размещайте в разных контекстах. Прежние функции
регистрации с ненулевым именем открывают устройство всему контексту.

Обе функции возвращают [`FVM_OK`](../include/flashvm/flashvm.h#L44) после публикации, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
при неподходящей фазе, корне, имени или запрещённых байтах URL,
[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) при отсутствии источника или прототипа устройства,
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) для адреса вне HTTP(S) или превышения длины и
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) при нехватке памяти. Ошибка подготовки сохраняет прежнее
разрешение. Очистка и обработчики статуса прежнего устройства идут после
замены и могут вернуть ошибку при уже установленном новом источнике.
Системный диалог разрешений не открывается.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_set_source` | function | [include/flashvm/movieclip.h:239](../include/flashvm/movieclip.h#L239) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:234](../src/core/runtime.hpp#L234) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
