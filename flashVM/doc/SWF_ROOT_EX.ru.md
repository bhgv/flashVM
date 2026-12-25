# fvm_swf_root_ex

[English](SWF_ROOT_EX.md) · [Объявление](../include/flashvm/swf.h) · [Реализация](../src/swf/context_playback.cpp)

```c
#include <flashvm/swf.h>
#include <flashvm/movieclip.h>

FVM_Result fvm_swf_root_ex(FVM_Context *context, unsigned long flags, FVM_Object **out);
```

Получает основной корень после загрузки SWF через [`fvm_load_memory`](../include/flashvm/flashvm.h#L90).
`context` владеет фильмом. При успехе `out` принимает заимствованный MovieClip,
при ошибке переданный указатель обнуляется. Контекст удерживает корень до
успешной замены фильма или уничтожения контекста. Если корень нужен и после
замены, хост закрепляет его заранее.

Передайте ноль для обычного воспроизведения или
[`FVM_SWF_IMPORT_MUTE_ROOT_STREAMS`](../include/flashvm/movieclip.h#L214), когда хост сам обрабатывает либо заглушает
корневой поток звука. Флаг включает проверку потока загруженного фильма и
пропускает его управляющие записи на шкале. Поддерживаемые дочерние потоки
остаются активными. Звуки событий и исходные байты
остаются доступны хосту. Флаги действуют при первом создании корня.
Последующие вызовы с допустимыми флагами возвращают тот же корень с прежним
режимом импорта.

Вызывать у владельца контекста вне сборки мусора и завершения. Импорт
оставляет шкалу в начальной позиции и не выполняет скрипты. Он может
синхронно вызвать поставщика библиотек контекста для связанного ресурса.
Установите нужные службы до первого кадра. При исполнении основного корня
и плеер, и встроенный хост получают тот же логический Stage AS3.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) сообщает об отсутствующем контексте или выходе,
неподходящей фазе работы или неизвестном флаге. Без загруженного SWF
возвращается [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). Остальные ошибки приходят из импортера.

Десктопный плеер вызывает функцию после предварительной проверки и перед
закреплением корня. [Настройка плеера](../frontend/common/player_impl/playback_setup.inc) · [Вход без флагов](SWF_ROOT.ru.md) · [Проверка аудио](PLAYER_PREFLIGHT.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SWF_IMPORT_MUTE_ROOT_STREAMS` | macro / define | [include/flashvm/movieclip.h:214](../include/flashvm/movieclip.h#L214) |
| `fvm_swf_root_ex` | function | [include/flashvm/swf.h:153](../include/flashvm/swf.h#L153) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
