/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify original BitmapData callbacks before dispatch.
 * RU: Сверить исходные обработчики BitmapData перед вызовом.
 */


/* EN: Match the stable native bitmap callback IDs used by graph restore.
 * RU: Сверять постоянные номера функций bitmap из восстановления графа. */
enum BitmapCallback
{
    CloneImage = 1510,   /* clone */
    ReadRGB = 1512,      /* getPixel */
    ReadARGB = 1513,     /* getPixel32 */
    WriteRGB = 1514,     /* setPixel */
    WriteARGB = 1515,    /* setPixel32 */
    FillImage = 1516,    /* fillRect */
    TransformImage = 1518, /* colorTransform */
    CopyChannel = 1519,  /* copyChannel */
    MergeImage = 1544,   /* merge */
    PaletteImage = 1545, /* paletteMap */
    HitImage = 1546,     /* hitTest */
    DissolveImage = 1551, /* pixelDissolve */
    PerlinImage = 1550,  /* perlinNoise */
    NoiseImage = 1549,   /* noise */
    CopyImage = 1520,    /* copyPixels */
    ScrollImage = 1517,  /* scroll */
    FloodImage = 1541,   /* floodFill */
    BoundsImage = 1542,  /* getColorBoundsRect */
    ThresholdImage = 1543, /* threshold */
    WidthGetter = 1530,  /* width */
    HeightGetter = 1531, /* height */
    AlphaGetter = 1532   /* transparent */
};


/* [GC:] EN: Require an unshadowed name on the first prototype of a rooted
 * bitmap. The caller separately compares its exact native callback.
 * RU: Для удерживаемого bitmap допускать только незатенённое имя первого
 * прототипа. Вызывающий отдельно сверяет встроенную функцию. */
const FVM_Object *bitmap_prototype(const FVM_Object &object, const char *name)
{
    const FVM_Object *base = object.prototype;
    if (!base || base->owner != object.owner || object.metatable || base->metatable ||
        object.properties.get(name) || object.watchers.get_entry(name) || object.accessors.get_entry(name) ||
        object.methods.find(name) != object.methods.end() || base->properties.get(name) ||
        base->watchers.get_entry(name))
    {
        return 0;
    }
    return base;
}
