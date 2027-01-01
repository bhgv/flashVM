/* FlashVM: deterministic staged Perlin turbulence for ActionScript BitmapData. */
#ifndef FVM_BITMAP_PERLIN_HPP
#define FVM_BITMAP_PERLIN_HPP /* Include guard for bitmap Perlin operations. */
#include "../core/runtime.hpp"


struct FVM_BitmapState;
class FVM_ExecutionWorkScope;


/* EN: One copied gradient or octave offset with no managed references.
 * RU: Скопированный градиент или сдвиг октавы без управляемых ссылок. */
struct FVM_PerlinPair
{
    double x; /* Horizontal component / Горизонтальная составляющая. */
    double y; /* Vertical component / Вертикальная составляющая. */
};


/* EN: Value-only parameters after guest coercion or FRE type checks.
 * RU: Параметры без ссылок после приведения скриптом или проверки FRE. */
struct FVM_PerlinOptions
{
    enum { MaxOctaves = 16 }; /* Octave limit / Предел октав. */
    double base_x, base_y; /* Base wavelengths / Длины волн. */
    unsigned octaves; /* Frequency levels / Уровни частоты. */
    unsigned long seed; /* Seed bits / Биты начального состояния. */
    unsigned channels; /* Channel mask / Маска каналов. */
    bool stitch; /* Tile edges / Стыковка краёв. */
    bool fractal; /* Use signed values / Знаковые значения. */
    bool gray; /* Reuse one RGB gradient / Общий градиент RGB. */
    FVM_PerlinPair offsets[MaxOctaves]; /* One per octave / По одному на октаву. */


    /* EN: Bound frequencies and the offset array before reading entries.
     * RU: Проверить частоты и границы массива перед чтением сдвигов. */
    bool valid(double count) const;


    /* [GC:] EN: Stage the complete replacement for a rooted target.
     * RU: Подготовить полную замену пикселей удерживаемого растра. */
    FVM_Result generate(FVM_BitmapState *target, FVM_ExecutionWorkScope &work, size_t budget) const;
};



/* [GC:] Read public octave offsets before building and atomically publishing a noise buffer. */
FVM_Result fvm_bitmap_perlin_noise(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
#endif
