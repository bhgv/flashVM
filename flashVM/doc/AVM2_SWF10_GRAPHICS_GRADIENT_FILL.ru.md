# flash.display.GraphicsGradientFill (SWF 10)

[English](AVM2_SWF10_GRAPHICS_GRADIENT_FILL.md) · [Урок](../examples/actionscript/swf10_graphics_gradient_fill/README.ru.md) · [GraphicsData](AVM2_SWF10_GRAPHICS_DATA.ru.md) · [C ABI пакета](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md)

Нативная фиксированная редактируемая запись градиента реализует `IGraphicsData` и `IGraphicsFill`. Создание записи и присваивание полей не рисуют. [Пакет копирует градиент](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md) в сохраняемый стиль при рисовании; входные ссылки остаются живыми в исходной записи.

## Конструктор и поля

```actionscript
new GraphicsGradientFill(type:String = "linear", colors:Array = null,
    alphas:Array = null, ratios:Array = null, matrix:Matrix = null,
    spreadMethod:String = "pad", interpolationMethod:String = "rgb",
    focalPointRatio:Number = 0);
```

| Поле | По умолчанию и поддержанный контракт |
|---|---|
| type | `linear`; также `radial`. |
| colors | Null или нативный Array RGB-чисел. При рисовании преобразовать число к uint32 и взять младшие 24 бита. |
| alphas | Null или нативный Array конечных чисел; ограничить [0,1] и округлить до байта. |
| ratios | Null или нативный Array чисел 0–255. Усечь к нулю; кодированные позиции не убывают. Равные позиции образуют резкую границу. |
| matrix | Null (единичная) или точная локальная Matrix, отображающая существующее пространство градиента SWF в локальные пиксели. Коэффициенты конечные, ограниченные, матрица обратима. |
| spreadMethod | `pad`; также `reflect`, `repeat`. |
| interpolationMethod | `rgb`; также `linearRGB`. |
| focalPointRatio | 0. Для радиального градиента поддержан строгий диапазон между -1 и 1; для линейного игнорируется. |

Все поля доступны для записи с приведением AS3 к указанным типам. Неверные строковые селекторы вызывают ArgumentError 2008 (политика FlashVM); запись поля не рисует. Для размещения градиента используйте `Matrix.createGradientBox` с шириной и высотой в локальных пикселях. Три Array и Matrix удерживаются с исходной управляемой идентичностью. Закрытое поле конструктора не перекрывает ни одно из восьми полей.

## Рисование, ошибки и время жизни

Полный градиент требует три Array одинаковой длины 1–15 с **собственными числовыми** элементами. Null, разреженные, только наследуемые и нечисловые элементы отклоняются при рисовании; пакет не вызывает геттеры ActionScript, `valueOf` и другие callback приведения. Цвета преобразуются по модулю uint32 (неконечные становятся нулём), alpha/позиции должны быть конечными. Изменение массивов, матрицы и селекторов меняет только будущие пакеты. Сохраняемый стиль содержит копии байтов точек, матрицы и флагов. Готовый стиль не удерживает исходные Array/Matrix. Интерпретатор и JIT вызывают единый C ABI; GC удерживает исходные поля через запись. Внешний пакет списывает работу за каждый элемент трёх массивов и откатывает предыдущие записи при ошибке проверки, отмене или отказе выделения памяти. На границе AS3 неверные данные рисования вызывают ArgumentError 2004.

`beginGradientFill` и пакетный декодер переиспользуют численную проверку селекторов, матрицы и точек, а также публикацию сохраняемого градиента. Обычное перо сохраняет прежние скриптовые приведения в отличие от транзакционного пакета. Обычные пути и контуры треугольников без явного UVT используют существующий растр с [обратной перспективной выборкой](FVM_PROJECTIVE_PAINT.ru.md) при Matrix3D. Градиент с явным UV/UVT пока не поддержан. Предельные focal, авторские реализации маркеров, readGraphicsData и Stage3D остаются открытыми. SWF9 исключает класс, SWF13 не допущен.

[Таблица полей](../src/avm2/graphics_data_value.cpp#L42) · [Общий декодер градиента](../src/avm2/graphics_gradient.cpp) · [Пакетная копия градиента](../src/capi/graphics_gradient_data.cpp) · [Нативный C ABI](../src/capi/graphics_data_clip.cpp) · [SWF-тест](../tests/fixtures/avm2/graphics_gradient_data/GraphicsGradientDataMovie.as) · [Проверка пикселей](../tests/avm2_graphics_gradient_data_render.cpp) · [Headless регрессия C++98](../tests/avm2_graphics_gradient_data.cpp).

Сигнатура и поля сопоставлены с [открытым справочником AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsGradientFill.html). Ограничения и транзакция без callback — политика FlashVM, не подтверждение совместимости на физическом Flash Player.
