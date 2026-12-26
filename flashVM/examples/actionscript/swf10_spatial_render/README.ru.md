# Урок AS3: перспективная заливка, viewport и маска

[English](README.md) · [SpatialRenderTutorial.as](SpatialRenderTutorial.as) · [Граница поддержки](../../../doc/AVM2_SPATIAL_RENDER.ru.md)

## Сборка и запуск

Из корня репозитория после конфигурации player-images и получения ASC/playerglobal (см. [инструкции тестов](../../../tests/fixtures/avm2/swf10/run_asc_trace.py)):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render \
  flashVM/examples/actionscript/swf10_spatial_render/SpatialRenderTutorial.as
```

Runner собирает SWF10, запускает первый кадр в интерпретаторе и JIT, рисует напрямую и через независимую запись растра. Проверяются точные внутренние пиксели и одинаковые кадры с единичным и масштабированным viewport хоста.

## Шаги

1. Поставить плоский тёмный фон. Для контейнера установить z=250, независимую камеру с фокусом 250 и центр (20,20).
2. Добавить красный прямоугольник, ограничить его viewport (scrollRect) предка и отдельной пространственной маской. Видимое пересечение x=90..110, y=80..100.
3. Добавить наклонный жёлтый контур с кривой Безье и независимо заданной Matrix3D. Скрытый за глазом зелёный прямоугольник не должен рисоваться.
4. Добавить плоский синий прямоугольник; он остаётся на исходной позиции.

Контрольные координаты сцены: (95,90) красный; (85,90), (105,105), (230,50) фон; (180,115) жёлтый; (15,15) синий. Пересекающая глаз бирюзовая фигура проверяется в (260,200) и (300,230), непрозрачный пространственный фон — в (50,50).

## API

| AS3 API | Назначение |
|---|---|
| [Matrix3D](../../../doc/AVM2_SWF10_GEOMETRY.ru.md) | Пространственная матрица. |
| [PerspectiveProjection](../../../doc/AVM2_SWF10_GEOMETRY.ru.md) | Центр и фокус камеры. |
| [Transform](../../../doc/AVM2_TRANSFORM_MATRIX3D.ru.md) | Привязка матрицы и камеры. |
| [Пространственный вывод](../../../doc/AVM2_SPATIAL_RENDER.ru.md) | Заливка, маска и viewport сцены. |

Это SWF10 display list, не Stage3D. Обводки, текстуры, градиенты и текст пока не имеют корректной перспективной растеризации.
