# Урок AS3: пространственный ввод мыши

[English](README.md) · [SpatialInputTutorial.as](SpatialInputTutorial.as) · [Справочник](../../../doc/AVM2_SPATIAL_INPUT.ru.md)

## Шаги

1. Нарисовать фон и переднюю панель в контейнере с Z=250 и камерой (20,20), фокус 250.
2. Первый щелчок (100,100) попадает в панель, локальная точка (40,40). Обработчик ограничивает viewport предка.
3. Повторный щелчок (100,100) попадает в фон. Обработчик снимает viewport и устанавливает независимую маску.
4. Щелчок (85,85) снова попадает в панель, локальная точка (10,10). Затем контейнер перемещается за глаз.
5. Повторный щелчок (85,85) попадает в фон; обработчик возвращает панель без собственных контуров и задаёт отдельный hitArea.
6. Щелчок (90,90) попадает через hitArea; (105,105) — промах.

## Сборка и запуск

Из корня репозитория: CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. Runner посылает реальные события мыши, проверяет обе настройки ASC, интерпретатор и JIT.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_input
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

## Ожидаемая трасса

```text
objects true false
panel 40 40 100 100
mouse 40 40
viewport false
back 100 100 100 100
mask true false
panel 10 10 85 85
mouse 10 10
back 85 85 85 85
area-painted false
panel 20 20 90 90
mouse 20 20
back 105 105 105 105
```

## API

| API | Назначение |
|---|---|
| [MouseEvent, getObjectsUnderPoint, hitArea](../../../doc/AVM2_SPATIAL_INPUT.ru.md) | Ввод и проверка целей. |
| [DisplayObject.z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Глубина. |
| [PerspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Камера. |
| [Mask and shape](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Маски и viewport. |

[Урок C89](../../embedding/scene3d_input/README.ru.md)
