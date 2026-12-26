# Урок AS3: правило заливки Graphics.drawPath

[English](README.md) · [GraphicsPathTutorial.as](GraphicsPathTutorial.as) · [Справочник API](../../../doc/AVM2_GRAPHICS_DRAWPATH.ru.md)

## По шагам

1. Задать десять команд и двадцать координат двух вложенных прямоугольников, обход по часовой стрелке.
2. Создать два Shape, правый сдвинуть на 120 пикселей.
3. Начать одноцветную заливку на обоих, передать одинаковые типизированные векторы в drawPath, меняя только winding, завершить заливку.
4. Проверить наружную точку и центр каждого. Слева отверстие, справа центр залит.

## Сборка и запуск

Из корня репозитория: CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. Импорты ASC только для компиляции. Уже скачанный ruffle-asc нужной ревизии можно использовать повторно.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_graphics_path/GraphicsPathTutorial.as
```

## Ожидаемая трасса

```text
evenOdd true false
nonZero true true
```

Runner проверяет обе настройки компилятора ASC, интерпретатор и JIT отдельно.

## API

| API | Назначение |
|---|---|
| [Graphics.drawPath](../../../doc/AVM2_GRAPHICS_DRAWPATH.ru.md) | Декодирование типизированных команд с evenOdd либо nonZero. |
| [Graphics.beginFill, endFill](../../../src/avm2/graphics.cpp) | Текущая одноцветная сохраняемая заливка. |
| [Shape.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверка точной геометрии. |
| [Vector](../swf10_typed_data/README.ru.md) | Типизированные входы. |

[Урок C89 с теми же входами](../../embedding/graphics_path/README.ru.md).
