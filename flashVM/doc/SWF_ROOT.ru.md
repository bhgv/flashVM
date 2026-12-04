# fvm_swf_root

[English](SWF_ROOT.md) · [Объявление](../include/flashvm/swf.h#L62) · [Реализация](../src/swf/context_playback.cpp)

```c
#include <flashvm/swf.h>

FVM_Result fvm_swf_root(FVM_Context *context, FVM_Object **out);
```

После загрузки SWF заимствуйте корневой MovieClip у `context`. При первом
обращении функция строит сцену из канонических байтов и сохраняет исходный
размер, в том числе для сжатого CWS. Во время построения сценарии ещё не
исполняются, позиция на шкале сохраняется. Установите нужные гостевые службы
до получения или продвижения корня. Последующие вызовы возвращают тот же
указатель. Его использует [`fvm_advance`](../include/flashvm/flashvm.h#L97). [Загрузка](SWF_LOADING.ru.md) · [Продвижение](FVM_ADVANCE.ru.md)

Вызывайте в потоке владельца вне GC и завершения контекста. Требуется `out`.
При [`FVM_OK`](../include/flashvm/flashvm.h#L44) через `*out` передаётся заимствованный указатель. При отказе
`*out` обнуляется. Неверные аргументы или состояние дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47),
отсутствие фильма или неподдерживаемые возможности дают [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48).
Остальные коды передаёт импортёр. Контекст удерживает корень через сборки до
новой успешной загрузки или своего уничтожения. Чтобы держать прежний корень
после замены, закрепите его до загрузки и затем снимите удержание. [Удержание объектов](GARBAGE_COLLECTION.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_Context` | struct | [src/core/runtime.hpp:301](../src/core/runtime.hpp#L301) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:170](../src/core/runtime.hpp#L170) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:90](../include/flashvm/swf.h#L90) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
