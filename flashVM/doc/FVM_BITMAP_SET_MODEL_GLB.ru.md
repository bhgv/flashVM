# fvm_bitmap_set_model_glb

[GLB в IDE через StyxTerminal.previewGLB](STYX_TERMINAL_PREVIEW_GLB.ru.md)

[Прямой вывод 3D в общую текстуру GLES3](MODEL_TEXTURE.ru.md)

[English](FVM_BITMAP_SET_MODEL_GLB.md) · [Указатель API](API_INDEX.ru.md) · [Геометрия сцены ModelIO](../../common/modelio/doc/modelio_gltf_decode_scene_geometry.ru.md) · [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md)

Нативный хост импортирует выбранную статическую сцену GLB 2.0 в существующий BitmapData. Не требуется строить массивы точек и граней в ActionScript. Действующая камера, сохранённый VBO, эталонный растеризатор и публикация BitmapData используют ту же геометрию. Это API доверенного хоста, а не вход ActionScript или файловый диалог.

## Синтаксис

Подключить `<flashvm/model_preview.h>` и библиотеку FlashVM. При `FVM_BUILD_MODELIO=ON` (по умолчанию) сборка также связывает независимую библиотеку C ModelIO. Без неё ABI сохраняется и возвращает [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48).

```c
FVM_Result fvm_bitmap_set_model_glb(FVM_Context *context, FVM_Object *bitmap,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t max_bytes);
```

| Аргумент | Договор |
| --- | --- |
| context | Живая VM, свободный поток владельца; не при импорте SWF, исполнении, сборке мусора или уничтожении. |
| bitmap | Живой удерживаемый BitmapData своего контекста, не dispose и не отложенный растр. |
| data, size | Доверенный полный GLB 2.0 в стабильной памяти хоста, ненулевая длина в байтах. Заимствование до возврата; без обращения к файлам или URI. |
| scene | Индекс сцены с нуля; [`FVM_MODEL_PREVIEW_DEFAULT_SCENE`](../include/flashvm/model_preview.h#L13) выбирает объявленную default. |
| rgb | Общий плоский RGB24 всех треугольников, от 0 до [`FVM_MODEL_PREVIEW_RGB_MAX`](../include/flashvm/model_preview.h#L14) включительно. |
| max_bytes | Ненулевой лимит новой временной памяти в байтах, дополнительно ограниченный ненулевым лимитом runtime. Учитывается пик декодера либо его результат вместе с массивами кандидата, что больше; без заимствованного входа, предыдущей модели и метаданных аллокатора. |

Поддерживаемый статический профиль ModelIO применяет affine-преобразование каждого достижимого узла и корректирует обход при отражении. Мост центрирует используемые позиции по центру ограничивающего параллелепипеда и равномерно масштабирует по максимальному радиусу в единичную сферу (совпадающие точки остаются нулевыми). Плоские нормали вычисляются по преобразованным треугольникам. Не более 12 288 декодированных точек и 4096 треугольников (существующие лимиты просмотра). UV, материалы PBR, текстуры, анимация и skin не вычисляются. Единый цвет задаётся намеренно. Входные массивы не удерживаются.

## Результаты и владение

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): атомарная замена геометрии, новый номер модели владельца (ноль для пустой сцены), прежние пиксели до следующего вывода. Пустая сцена очищает модель, но не пиксели.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный владелец, ресурс, параметры либо некорректная сцена.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): ModelIO выключен, неподдерживаемый статический профиль либо превышение существующего предела точек/граней.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): отказ выделения, предел парсера либо недостаточный бюджет.

Выходного буфера нет. Модель принадлежит BitmapData; клон и dispose используют действующие правила. При любом отказе сохраняются прежняя геометрия, номер и пиксели. Вызов синхронный, без кода гостя и I/O; запрещён другой поток и недоверенный вход гостя. За происхождение данных отвечает хост.

## Пример и проверка

Если хост уже удерживает BitmapData и имеет байты GLB, вызвать API и после возврата к гостю вывести тот же объект через `drawModel3D([0,0,40,64,64])`:

```c
/* context владеет удерживаемым bitmap; glb и glb_size — память доверенного хоста. */
FVM_Result status = fvm_bitmap_set_model_glb(context, bitmap, glb, glb_size,
    FVM_MODEL_PREVIEW_DEFAULT_SCENE, 0x55c6cbUL, 1024UL * 1024UL);
/* При отказе оставить прежний просмотр; при успехе вывести на следующем событии. */
```

[Интеграционный тест из исходников](../tests/model_preview_glb.cpp) строит индексированный GLB с отражённым экземпляром, проверяет точную границу бюджета фикстуры (6198 байтов на Linux x86-64; на байт меньше — отказ), испорченный вход, чужой контекст, пустую сцену и общий нативный путь CPU/EGL. Бинарные фикстуры не нужны. Выбор бинарного GLB через VFS IDE и непосредственный вывод на физическом GPU остаются отдельными задачами.

[Открытое объявление](../include/flashvm/model_preview.h) · [Реализация](../src/capi/model_preview.cpp) · [Общее хранилище модели](../src/standard/bitmap_preview_model.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MODEL_PREVIEW_DEFAULT_SCENE` | macro / define | [include/flashvm/model_preview.h:13](../include/flashvm/model_preview.h#L13) |
| `FVM_MODEL_PREVIEW_RGB_MAX` | macro / define | [include/flashvm/model_preview.h:14](../include/flashvm/model_preview.h#L14) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
