# Первый программный кадр Stage3D

[English](README.md) · [Договор Stage3D](../../../doc/AVM2_STAGE3D.ru.md) · [Нативное устройство](../../../doc/GRAPHICS_DEVICE.ru.md)

[Класс документа](Stage3DMovie.as) запрашивает реальный программный
Context3D и проходит начальный жизненный цикл без GPU или окна ОС.
Сохраняется старый контекст, чтобы обнаружить ошибочное оживление при замене.


[Буферы геометрии AS3](../../../doc/AVM2_STAGE3D_BUFFERS.ru.md). Пример также проверяет точное содержимое нативных буферов, ошибочные загрузки, GC и старые токены после dispose.
[Текстуры AS3](../../../doc/AVM2_STAGE3D_TEXTURES.ru.md) добавляют проверку отдельных mip-уровней и граней cube.

## Сборка и запуск

Из корня репозитория, с CMake 3.10, Ninja, Java, Python 3 и
[закреплённым независимым ASC SDK](../../../tests/fixtures/avm2/swf10/prepare_asc.py):

```sh
ROOT="$PWD"
ASC_DIR="$ROOT/flashVM/tests/fixtures/avm2/swf10"
RUFFLE=$(PYTHONPATH="$ASC_DIR" python3 -c 'from prepare_asc import prepare; print(prepare(None))')
mkdir -p build-stage3d
cd build-stage3d
cmake -G Ninja "$ROOT/flashVM" \
  -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF \
  -DFVM_BUILD_TESTS=ON -DFVM_RUFFLE_ASC_ROOT="$RUFFLE"
cmake --build . --target flashvm_tests_avm2_stage3d
ctest -V -R '^flashvm_tests_avm2_stage3d$'
```

Сгенерированные SWF и ABC не хранятся в Git. Раннер собирает исходник во
временных каталогах в обоих режимах оптимизации ASC, проверяет фильм и
фактические снимки C API хоста.

## Разбор примера

- Получаем фиксированный вектор объектов; последовательные чтения дают
  ту же плоскость. Записываем положение, видимость и подписку на создание.
- Запрашиваем software. Конструктор возвращается с null в context3D.
  Хост проходит границу вывода; только затем приходит первое событие.
- Настраиваем 4 × 3 пикселя без depth/stencil и multisampling. Очистка красным,
  present, затем очистка зелёным без present. Хост видит все 12 красных пикселей. Компоненты за пределами диапазона ограничиваются; попытка включить MSAA отклоняется без потери прежнего буфера.
- Создаём двумерную и кубическую текстуры из Context3D, загружаем BitmapData 2 × 2 и один BGRA-пиксель из ByteArray со смещения 1. Изменяем источники — нативные байты должны сохраниться. Принимаем BGRA с подсказкой оптимизации, сразу удаляем временную цель и проверяем восемь отказов, нулевые нетронутые грани и GC временной текстуры.
- На следующем событии тот же Context3D показывает зелёный. На третьем
  удаляем с повторным созданием; info/readback хоста дают NOT_FOUND.
  На четвёртом событии уже другой контекст показывает синий; старый
  driverInfo по-прежнему Disposed, попытка present на старом контексте вызывает исключение. На пятом удаляем без повторного создания.
- [Эталон trace](Stage3DMovie.trace.txt) фиксирует переходы.
  [Раннер хоста](../../../tests/avm2_stage3d.cpp) проверяет цвета пикселей,
  номера показа, GC между обработчиками, замену фильма и допуск версий.

При встраивании вызывать [fvm_stage_prepare_render](../../../doc/FVM_STAGE_PREPARE_RENDER.ru.md)
вне исполнения гостя, затем [info](../../../doc/FVM_STAGE3D_INFO.ru.md) и
[readback](../../../doc/FVM_STAGE3D_READBACK.ru.md). Это не пример аппаратного
ускорения: MSAA и аппаратное выполнение относятся к следующим этапам роадмапа. [Композиция слоёв](../../../doc/FVM_STAGE3D_COMPOSITE.ru.md) доступна для CPU.

## Program3D

Генерация MOV из полей AGAL1 без бинарника, загрузка через связанный метод, проверка position/endian, изменение ByteArray, отказ неподдержанного tex и null, GC временного ресурса, устаревшая программа после пересоздания. Нативный C тест вычисляет оба реально загруженных плана. [API](../../../doc/AVM2_STAGE3D_PROGRAMS.ru.md). Нет drawTriangles.

## Привязка и константы

Метод constants создаёт два банка: vc0–1, fc0 и fc27. Он использует [выбор программы](../../../doc/AVM2_CONTEXT3D_SET_PROGRAM.ru.md), [Vector](../../../doc/AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.ru.md) с явным и подразумеваемым числом регистров и [Matrix](../../../doc/AVM2_CONTEXT3D_SET_CONSTANTS_MATRIX.ru.md) с обоими порядками. После изменения исходных данных хост проверяет тот же снимок байтов. Невалидные диапазоны, тип и неконечное значение отвергаются без частичной записи. Временно выбранная программа больше не имеет обычных AS3-ссылок и должна пережить GC через контекст; после смены выбора сборщик удаляет её. Новый контекст отвергает старую программу; явный dispose выбранной программы снимает привязку. Хост проверяет C API, оба выходных регистра и матричные банки, не только trace. ByteArray-константы, привязка вершин и отрисовка — следующие этапы.
## Привязка атрибутов

[setVertexBufferAt](../../../doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md) связывает три представления одного буфера и временный буфер со слотом 7, который удерживает только Context3D. Раннер проверяет настоящие атрибуты через C API после GC, отказ неверных диапазонов и форматов, удаление привязок при dispose, освобождение при null и отказ чужого старого буфера. Рисования ещё нет.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../../../include/flashvm/stage.h#L118) |
<!-- source-links:end -->
