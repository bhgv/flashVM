# Нативный модуль точной геометрии CAD

[Модель фланца и генератор](../../ide/as3/models/README.ru.md) используют публичный C ABI для построения и экспорта OBJ.

[English](CAD_MODULE.md) · [Сборка ядра](../../external/occt/README.ru.md) · [C ABI с состоянием](NATIVE_MODULE_STACK.ru.md)

Необязательный модуль хранит точные фигуры OCCT BRep в нативном состоянии и экспортирует операции через тот же удерживаемый локальный Lua-подобный стек. ВМ владеет только строковыми идентификаторами с длиной и созданным текстом OBJ, а не указателями. Сетка служит для вывода/обмена, изменения выполняются над точной геометрией. Сглаженные нормали сохраняются в OBJ; простой AS3-путь просмотра OBJ пока проверяет их индексы и освещает плоские треугольники, не интерполирует нормали. GPU и системная установка CAD не нужны. STEPcode остаётся независимым.

Доверенный хост загружает абсолютный путь и регистрирует нужные экспорты. Одно открытие владеет не более чем 128 фигурами; лишние handle освобождаются cadDrop/cadClear. Отсоединение владельца или закрытие модуля освобождает всё; обычный GC ВМ не может определить по простой строке, нужна ли нативная фигура. Идентификаторы принадлежат сеансу, не являются токенами авторизации или постоянными именами топологии. Числовые входные параметры конечны и ограничены ±1e6. Не более 512 входных точек, 50 000 уникальных топологических подфигур в принятом результате, 300 000 вершин сетки, 200 000 треугольников, 16 МиБ текста OBJ. Это лимиты допуска/выхода, не жёсткая квота кучи или CPU OCCT: ядро может выделить память до проверки результата. Вызовы синхронные. Удалённый транспорт DisVM, произвольное управление ориентацией профиля, экспорт материалов/текстур, преобразование STEP в BRep, параметрическая история, постоянная нумерация топологии и редактирование CAD в IDE пока не реализованы.

## Использование

Хост регистрирует экспортируемые имена до запуска скрипта. В C-хосте:

```c
FVM_NativeModule *cad = 0;
size_t count = 0, i;
FVM_Result status = fvm_native_module_open(context, absolute_path, 0, &cad);
if (status == FVM_OK) {
    status = fvm_native_module_export_count(cad, &count);
    for (i = 0; status == FVM_OK && i < count; ++i) {
        status = fvm_native_module_register(cad, i, 0);
    }
}
```

При успехе скрипт может обратиться к зарегистрированным функциям, например
`cadFillet(cadBox(10,10,10),0.5)`. После использования следует вызвать
`cadClear()` либо `cadDrop(handle)`. Хост вызывает `fvm_native_module_close(cad)`
после завершения работы (также при ошибке регистрации, если cad был открыт).

Точные профили можно составлять из дуг окружностей, эллипсов и полиномиальных
кривых Безье; `cadJoin` соединяет рёбра/контуры без аппроксимации.
`cadFace(outer,hole1,...)` строит плоскость с отверстиями. Перенос,
вращение и равномерный масштаб создают новые фигуры, сохраняя исходные handle.

## Экспорты

| Функция | Операция |
| --- | --- |
| [cadBox](CAD_CADBOX.ru.md) | Создать тело-параллелепипед от начала координат. |
| [cadWire](CAD_CADWIRE.ru.md) | Построить ломаный контур. |
| [cadCurve](CAD_CADCURVE.ru.md) | Интерполировать гладкий B-сплайн-контур. |
| [cadFace](CAD_CADFACE.ru.md) | Построить плоскую грань с необязательными отверстиями. |
| [cadSurface](CAD_CADSURFACE.ru.md) | Аппроксимировать C2 B-сплайн-поверхность. |
| [cadExtrude](CAD_CADEXTRUDE.ru.md) | Выдавить точный контур прямолинейно. |
| [cadRevolve](CAD_CADREVOLVE.ru.md) | Вращать контур вокруг оси. |
| [cadSweep](CAD_CADSWEEP.ru.md) | Протянуть профиль вдоль кривой. |
| [cadLoft](CAD_CADLOFT.ru.md) | Построить переход от контура к контуру. |
| [cadOffset](CAD_CADOFFSET.ru.md) | Сместить грань/оболочку по нормали. |
| [cadThicken](CAD_CADTHICKEN.ru.md) | Создать тело заданной толщины по нормали к поверхности. |
| [cadFuse](CAD_CADFUSE.ru.md) | Найти булево объединение. |
| [cadCut](CAD_CADCUT.ru.md) | Вычесть вторую фигуру из первой. |
| [cadCommon](CAD_CADCOMMON.ru.md) | Найти булево пересечение. |
| [cadFillet](CAD_CADFILLET.ru.md) | Скруглить точные рёбра постоянным радиусом. |
| [cadChamfer](CAD_CADCHAMFER.ru.md) | Построить фаски на точных рёбрах. |
| [cadVolume](CAD_CADVOLUME.ru.md) | Измерить объём точного замкнутого тела. |
| [cadMesh](CAD_CADMESH.ru.md) | Получить сетку OBJ с плавными нормалями внутри каждой грани. |
| [cadDrop](CAD_CADDROP.ru.md) | Освободить одну фигуру. |
| [cadClear](CAD_CADCLEAR.ru.md) | Освободить все фигуры текущего открытия. |
| [cadFaceAt](CAD_CADFACEAT.ru.md) | Выбрать точную грань из топологии. |
| [cadPrismLimit](CAD_CADPRISMLIMIT.ru.md) | Добавить или вычесть призму до ограничивающей грани. || [cadCircle](CAD_CADCIRCLE.ru.md) | Построить точную окружность как замкнутый контур. |
| [cadEllipse](CAD_CADELLIPSE.ru.md) | Построить точный эллиптический контур. |
| [cadArc](CAD_CADARC.ru.md) | Построить точную дугу окружности. |
| [cadBezier](CAD_CADBEZIER.ru.md) | Построить точный полиномиальный контур Безье. |
| [cadJoin](CAD_CADJOIN.ru.md) | Соединить связанные точные контуры или рёбра. |
| [cadTranslate](CAD_CADTRANSLATE.ru.md) | Перенести независимую точную копию. |
| [cadRotate](CAD_CADROTATE.ru.md) | Повернуть независимую точную копию. |
| [cadScale](CAD_CADSCALE.ru.md) | Равномерно масштабировать независимую точную копию. |

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_export_count` | function | [include/flashvm/native_module.h:148](../include/flashvm/native_module.h#L148) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:165](../include/flashvm/native_module.h#L165) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:20](../src/capi/native_module.cpp#L20) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
