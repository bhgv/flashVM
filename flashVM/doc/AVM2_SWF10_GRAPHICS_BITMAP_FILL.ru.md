# flash.display.GraphicsBitmapFill (SWF 10)

[English](AVM2_SWF10_GRAPHICS_BITMAP_FILL.md) · [Урок AS3](../examples/actionscript/swf10_graphics_bitmap_fill/README.ru.md) · [GraphicsData](AVM2_SWF10_GRAPHICS_DATA.ru.md) · [C ABI пакета](FVM_GRAPHICS_CLIP_DRAW_DATA.ru.md)

```actionscript
new GraphicsBitmapFill(bitmapData:BitmapData = null,
                       matrix:Matrix = null,
                       repeat:Boolean = true,
                       smooth:Boolean = false);
```

Все четыре открытых поля типизированы и изменяемы. Конструктор и запись свойств удерживают точные управляемые идентичности BitmapData и Matrix; запись сама по себе не рисует. Объект реализует IGraphicsData и IGraphicsFill, поэтому может помещаться в оба соответствующих типизированных Vector. Новый токен класса добавлен в конец без перенумерации прежних идентификаторов записей и Vector.

При обработке записи в drawGraphicsData текущие коэффициенты аффинной матрицы и флаги repeat/smooth копируются в сохраняемый bitmap-дескриптор. BitmapData остаётся живым: запись пикселей после рисования видна. Позднее изменение исходной Matrix не перемещает уже опубликованную заливку. Null bitmap завершает текущую заливку; неконечные/слишком большие коэффициенты, сингулярная матрица, посторонний владелец и disposed bitmap отклоняют пакет без публикации.

Нативный [helper bitmap-стиля](../src/standard/bitmap_fill.cpp#L142) общий с beginBitmapFill. Пути используют обычную аффинную bitmap-заливку в 2D и [перспективную заливку](FVM_PROJECTIVE_PAINT.ru.md) при Matrix3D; mesh с явным UV/UVT использует собственные нормализованные координаты текстуры. Действуют существующие правила и пределы растра, включая [перспективу явных bitmap UV/UVT mesh](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) и обратную выборку обычных bitmap-контуров. Новых режимов выборки запись не вводит.

[Таблица полей](../src/avm2/graphics_data_value.cpp#L38) · [Нативный пакет](../src/capi/graphics_data_clip.cpp#L233) · [Ролик SWF](../tests/fixtures/avm2/graphics_bitmap_data/GraphicsBitmapDataMovie.as) · [Проверка растра](../tests/avm2_graphics_bitmap_data_render.cpp).

Сигнатура конструктора и интерфейсы сопоставлены с [открытым справочником AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/display/GraphicsBitmapFill.html). Транзакционность при ошибках и пределы матрицы — политика FlashVM; это не подтверждение совместимости на физическом Flash Player.
