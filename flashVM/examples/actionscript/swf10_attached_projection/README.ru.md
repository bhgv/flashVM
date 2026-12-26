# Урок: привязанная перспективная камера

[English](README.md) · [ProjectionTutorial.as](ProjectionTutorial.as) · [Справочник](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md)

Показывает числовую камеру SWF 10 в реальном дереве MovieClip. Окно и GPU не нужны.

## По шагам

1. У корня и Stage разные значения центра: 160 и 250 по горизонтали в тестовом кадре 320×240.
2. Создать и добавить обычный клип. Его локальная камера отсутствует (null).
3. Создать автономную камеру с углом 90° и центром (40,30), присвоить клипу. Фокус клипа 160, источника 250; ширины 320 и 500.
4. Получить две разные живые обёртки камеры. Задать фокус 80 первой и центр (10,20) второй; обе видят изменения, автономный источник сохраняет угол 90°.
5. Получить независимую матрицу числовой проекции: первый коэффициент 80. У клипа по-прежнему нет привязанной Matrix3D.
6. Присвоить null и удалить потомка. GC управляет всеми объектами.

## Сборка и запуск

Из корня репозитория; CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. ASC и объявления из закреплённой ревизии Ruffle используются только при компиляции.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
```

## Ожидаемые строки

```text
default centers 160 250
no camera true
copied true true 160 250
linked 127 10 20 90
numeric 80 true
cleared true
```

Два режима оптимизации ASC × два движка. JIT должен выполнять нативный код без интерпретаторного fallback.

## API

| API | Действие |
|---|---|
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Копирование при записи, связанные обёртки при чтении, null удаляет камеру. |
| [PerspectiveProjection()](../../../doc/AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.ru.md) | Создать отдельную камеру. |
| [fieldOfView, focalLength, projectionCenter, toMatrix3D](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#perspective) | Угол в градусах, пиксельный фокус, копия Point, отдельная Matrix3D. |
| [Matrix3D.rawData](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d) | Копия 16 коэффициентов в Vector.<Number>. |

Поток-владелец; нельзя передавать объекты другому контексту. Этот пример не демонстрирует перспективный вывод, попадания или Stage3D. Для нативного встраивания — [урок C89](../../embedding/scene3d_projection/README.ru.md).

С 0.2515 отдельный [урок копирования всего Transform](../swf10_spatial_copy/README.ru.md) показывает независимую матрицу, цвет и сохранение камеры назначения.
