# flash.display.BitmapData.perlinNoise

[English](../en/flash.display.BitmapData.perlinNoise.md)

Создаёт повторяемый градиентный шум для текстур, облаков и карт смещения. Следующие октавы добавляют детали меньшего масштаба.

## Синтаксис

```actionscript
image.perlinNoise(baseX:Number, baseY:Number, numOctaves:Number, randomSeed:Number, stitch:Boolean, fractalNoise:Boolean, [channelOptions:Number = 7], [grayScale:Boolean = false], [offsets:Array]):Void
```

## Параметры

- `baseX, baseY` — Базовый период в пикселях для каждой оси. Ноль отключает соответствующую частоту.
- `numOctaves` — Число слоёв-октав. В каждом следующем удваивается частота и уменьшается вдвое амплитуда. FlashVM допускает до шестнадцати октав.
- `randomSeed` — Знаковое 32-битное зерно рисунка, независимое от Math.random.
- `stitch` — True подгоняет решётку для стыковки соседних копий по краям изображения.
- `fractalNoise` — True суммирует знаковые отсчёты октав, false суммирует их модули для турбулентности.
- `channelOptions` — Биты каналов, по умолчанию 7 для RGB. Красный 1, зелёный 2, синий 4, альфа 8.
- `grayScale` — При true используется одна плоскость текстуры для RGB. По умолчанию false.
- `offsets` — Необязательный массивоподобный объект с Point в пикселях для сдвига каждой октавы. Пропущенные смещения равны нулю.

## Результат и ошибки

Без возвращаемого значения при успехе. Рисунок детерминирован в модели градиентного шума FlashVM. Непрозрачный растр сохраняет альфа 255. Правила обработки пределов и некорректных аргументов описаны в руководстве.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Создайте одинаковую текстуру на двух независимых буферах и сравните отсчёт. В Output появится `true`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var other = image.clone();
image.perlinNoise(4, 4, 2, 23, false, true);
other.perlinNoise(4, 4, 2, 23, false, true);
trace(!(image.getPixel(2, 1) - other.getPixel(2, 1)));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.noise](flash.display.BitmapData.noise.md) · [DisplacementMapFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html) · [Руководство по реализации](../../../flashVM/doc/BITMAP_PERLIN.md) · [Реализация](../../../flashVM/src/standard/bitmap_perlin.cpp#L224) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#perlinNoise%28%29)
