# Context3D.setBlendFactors (FP11.0 / SWF13)

[English](AVM2_CONTEXT3D_BLEND.md) · [Уравнение и общий C API](GRAPHICS_BLEND.ru.md) ·
[Туториал SWF](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```actionscript
context.setBlendFactors(sourceFactor:String, destinationFactor:String):void
```

Требуется живой настроенный эталонный Context3D. Обе точные строки приводятся
до изменения, затем сохраняются через общий C API. Десять read-only констант
Context3DBlendFactor: ZERO="zero", ONE="one",
SOURCE_COLOR="sourceColor", ONE_MINUS_SOURCE_COLOR="oneMinusSourceColor",
SOURCE_ALPHA="sourceAlpha", ONE_MINUS_SOURCE_ALPHA="oneMinusSourceAlpha",
DESTINATION_COLOR="destinationColor", ONE_MINUS_DESTINATION_COLOR="oneMinusDestinationColor",
DESTINATION_ALPHA="destinationAlpha", ONE_MINUS_DESTINATION_ALPHA="oneMinusDestinationAlpha".
Класс не инстанцируется; неверные строки и арность отклоняются без изменения
последнего принятого состояния. Настройка сбрасывает режим на replacement;
последующие маска цвета/depth/scissor/culling сохраняют явные факторы.
Интерпретатор и JIT используют один C-вход.

Пятое событие вывода реального SWF-теста рисует красным с половиной альфы
поверх синего, проверяет откат неверного пакета, неверный селектор и маску
только зелёного канала. Эталон RGBA в (0,0): 128,128,128,191.
Остальные пробы остаются синими. Эталон допускает все селекторы в обеих
позициях; ограничения профилей Adobe и точные ID ошибок ещё требуют сверки.
