# Изменения цветового конвейера Context3D (FP11.0 / SWF13)

[English](AVM2_CONTEXT3D_PIPELINE.md) · [Нативный pipeline](GRAPHICS_DEVICE.ru.md) ·
[Туториал AS3](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
context.setBlendFactors(sourceFactor:String, destinationFactor:String):void
context.setCulling(triangleFaceToCull:String):void
context.setColorMask(red:Boolean, green:Boolean, blue:Boolean, alpha:Boolean):void
context.setScissorRectangle(rectangle:Rectangle):void
```

Все четыре метода требуют живого настроенного Context3D и точной арности.
Обёртка приводит типизированные аргументы и вызывает общий C API:

- [set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md) выбирает два из десяти точных read-only значений Context3DBlendFactor. Эталон CPU выполняет покомпонентное аддитивное смешивание; неверная строка отклоняется атомарно.
- [set_culling](FVM_GRAPHICS_DEVICE_SET_CULLING.ru.md) выбирает точные строки
  Context3DTriangleFace.NONE, FRONT, BACK, FRONT_AND_BACK
  ("none", "front", "back", "frontAndBack"). Неизвестные строки отклоняются.
  Константы read-only; класс нельзя инстанцировать.
- [set_color_mask](FVM_GRAPHICS_DEVICE_SET_COLOR_MASK.ru.md) управляет
  отдельными каналами RGBA при рисовании. False сохраняет предыдущий канал;
  clear и present — независимые существующие операции.
- [set_scissor_rect](FVM_GRAPHICS_DEVICE_SET_SCISSOR_RECT.ru.md) копирует
  прямоугольник, не удерживая его. Null отключает scissor. Конечные координаты
  округляются наружу и пересекаются с поверхностью; пустой/вне поверхности
  запрещает все пробы. Неконечные координаты отклоняются.

Остальные поля pipeline сохраняются при изменении одного; успешная смена
размера сбрасывает значения. Отказ провайдера сохраняет всё прежнее состояние.
Правило лицевого обхода и дробного scissor — эталон FlashVM, ещё не проверенный
попиксельно на Adobe. [Stencil test/actions](AVM2_CONTEXT3D_STENCIL.ru.md) доступны в эталоне; [эталонная выборка текстур](GRAPHICS_AGAL_TEXTURE.ru.md) доступна; [API глубины](AVM2_CONTEXT3D_DEPTH.ru.md) доступен отдельно.
Все методы используют общий нативный вход для интерпретатора и JIT.
