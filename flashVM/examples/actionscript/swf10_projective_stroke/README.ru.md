# AS3 SWF10: обводка normal в перспективе

[English](README.md) · [Исходник](ProjectiveStrokeTutorial.as) · [Трасса](ProjectiveStrokeTutorial.trace.txt)

1. Создать MovieClip и добавить его на сцену.
2. Задать PerspectiveProjection с положительным фокусом 100, центр (0,0).
3. Привязать Matrix3D с z=x и компенсирующим локальным базисом x/y. На экране получим начало плюс локальная координата, делённая на 1+x/100.
4. Задать lineStyle(12, цвет, 1, false, "normal", "round", "round"), нарисовать квадратичную кривую и прямую. Дальние участки становятся тоньше, а не остаются в старой affine-позиции.

Из корня репозитория, с закреплённой ревизией ASC, описанной в [fixtures SWF10](../../../tests/fixtures/avm2/README.ru.md):

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_projective_stroke/ProjectiveStrokeTutorial.as
```

Трасса `projective stroke tutorial ready` должна совпасть в интерпретаторе и JIT. Отдельный пиксельный fixture дополнительно проверяет solid и gradient, сохранённый bitmap, перекрытия alpha и отсечение горизонта.

- [Селекторы обводки](../../../doc/STROKE_CAPS.ru.md): локальные торцы и стыки.
- [Нативный API покрытия](../../../doc/FVM_PATH_STROKE_OUTLINE.ru.md): объединение, проекция, ограничения.
- [Matrix3D и PerspectiveProjection](../../../doc/AVM2_SWF10_GEOMETRY.ru.md): типы геометрии AS3.

Зелёная кривая ниже синей использует `lineStyle(12, ..., false, "none")`: её ширина постоянна в пикселях устройства после перспективной проекции. [API оси и ограничения](../../../doc/FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.ru.md).

Для проверки формы используйте `card.hitTestPoint(90,85,true)`; ожидается true для экранной зелёной линии, а в (90,88) false. Hit test строит покрытие в логических пикселях сцены через [общий C ABI](../../../doc/FVM_SCENE3D_SCREEN_STROKE_OUTLINE_DEVICE.ru.md).
