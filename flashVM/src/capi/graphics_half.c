/* Copyright (c) 2026 bhgv
 * EN: Exact finite binary16 decoding using integer fields and ldexp.
 * RU: Точное декодирование конечного binary16 целыми полями и ldexp.
 */
#include "graphics_half_private.h"
#include <math.h>
#include <string.h>


/* EN: Read a little-endian word without alignment assumptions.
 * RU: Прочитать little-endian слово без требования выравнивания. */
static unsigned int half_word(const unsigned char *data)
{
    return (unsigned int)data[0] | ((unsigned int)data[1] << 8);
}


/* EN/RU: Contract/Договор — graphics_half_private.h. */
int fvm_graphics_half_finite(const unsigned char *data,size_t bytes)
{
    size_t i;
    if (!data || bytes % FVM_HALF_COMPONENT_BYTES)
    {
        return 0;
    }
    for (i = 0; i < bytes; i += FVM_HALF_COMPONENT_BYTES)
    {
        if ((half_word(data + i) & FVM_HALF_EXP_MASK) == FVM_HALF_EXP_MASK)
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: Contract/Договор — graphics_half_private.h. */
FVM_Result fvm_graphics_half_texel(const unsigned char *data,double *out)
{
    double result[4];
    unsigned int lane;
    if (!out || !fvm_graphics_half_finite(data,FVM_GRAPHICS_RGBA16F_BYTES))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (lane = 0; lane < 4U; ++lane)
    {
        const unsigned int word = half_word(data + lane * FVM_HALF_COMPONENT_BYTES);
        const unsigned int exponent = (word & FVM_HALF_EXP_MASK) >> FVM_HALF_EXP_SHIFT;
        const unsigned int fraction = word & FVM_HALF_FRACTION_MASK;
        double value;
        if (exponent)
        {
            value = ldexp((double)(fraction + FVM_HALF_FRACTION_SCALE),
                (int)exponent - FVM_HALF_EXP_BIAS - (int)FVM_HALF_EXP_SHIFT);
        }
        else
        {
            value = ldexp((double)fraction, 1 - FVM_HALF_EXP_BIAS - (int)FVM_HALF_EXP_SHIFT);
        }
        result[lane] = word & FVM_HALF_SIGN_MASK ? -value : value;
    }
    memcpy(out,result,sizeof(result));
    return FVM_OK;
}


/* EN: Round a nonnegative significand to nearest, ties to even.
 * RU: Округлить неотрицательную мантиссу к ближайшему, при равенстве к чётному. */
static unsigned int half_round(double value)
{
    const unsigned int lower = (unsigned int)value;
    const double fraction = value - (double)lower;
    return lower + (fraction > 0.5 || (fraction == 0.5 && (lower & 1U)) ? 1U : 0U);
}


/* EN: Encode one finite, representable-range double. Computed exact zero
 * is canonical positive zero; a negative nonzero can underflow to -0.
 * RU: Кодировать один double конечного диапазона. Точный вычисленный ноль
 * канонически положителен; отрицательное ненулевое может перейти в -0. */
static unsigned int half_encode(double value)
{
    const unsigned int sign = value < 0.0 ? FVM_HALF_SIGN_MASK : 0U;
    const double magnitude = fabs(value);
    unsigned int fraction;
    int exponent;
    if (magnitude < ldexp(1.0,1-FVM_HALF_EXP_BIAS))
    {
        return sign | half_round(ldexp(magnitude,FVM_HALF_EXP_BIAS-1+(int)FVM_HALF_EXP_SHIFT));
    }
    (void)frexp(magnitude,&exponent);
    --exponent;
    fraction = half_round(ldexp(magnitude,(int)FVM_HALF_EXP_SHIFT-exponent));
    if (fraction == 2U*FVM_HALF_FRACTION_SCALE)
    {
        fraction = FVM_HALF_FRACTION_SCALE;
        ++exponent;
    }
    return sign | ((unsigned int)(exponent+FVM_HALF_EXP_BIAS)<<FVM_HALF_EXP_SHIFT) |
        (fraction-FVM_HALF_FRACTION_SCALE);
}


/* EN/RU: Contract/Договор — graphics_half_private.h. */
FVM_Result fvm_graphics_half_write(unsigned char *dst,const double *source,unsigned int mask)
{
    unsigned char result[FVM_GRAPHICS_RGBA16F_BYTES];
    unsigned int lane,word;
    if (!dst || !source || mask > FVM_GRAPHICS_WRITE_ALL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memcpy(result,dst,sizeof(result));
    for (lane=0;lane<4U;++lane)
    {
        if (mask & (1U<<lane))
        {
            if (!(source[lane] >= -FVM_HALF_MAX_FINITE && source[lane] <= FVM_HALF_MAX_FINITE))
            {
                return FVM_INVALID_ARGUMENT;
            }
            word = half_encode(source[lane]);
            result[2U*lane]=(unsigned char)word;
            result[2U*lane+1U]=(unsigned char)(word>>8);
        }
    }
    memcpy(dst,result,sizeof(result));
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_half_private.h. */
FVM_Result fvm_graphics_half_pack_floats(unsigned char *scratch,size_t bytes)
{
    size_t i;
    if (!scratch || !bytes || bytes % (2U * FVM_GRAPHICS_RGBA16F_BYTES))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < bytes; i += 4U)
    {
        /* EN: Decode the magnitude as integers. 0x477fe000 is exactly
         * 65504. It also excludes both infinities and all NaNs. Reuse
         * ties-to-even conversion and reapply sign, including negative zero.
         * RU: Извлечь модуль целыми полями. Порог 0x477fe000 равен 65504,
         * исключает бесконечности и NaN. Округлить к ближайшему чётному
         * и восстановить знак, включая отрицательный ноль. */
        const unsigned long bits = half_word(scratch + i) |
            ((unsigned long)half_word(scratch + i + 2U) << 16);
        const unsigned long magnitude = bits & 0x7fffffffUL;
        const int exponent = (int)(magnitude >> 23);
        const unsigned long fraction = magnitude & 0x7fffffUL;
        unsigned int word;
        if (magnitude > 0x477fe000UL)
        {
            return FVM_INVALID_ARGUMENT;
        }
        word = exponent ? half_encode(ldexp((double)(fraction | 0x800000UL),exponent - 150)) : 0U;
        word |= (unsigned int)((bits >> 16) & FVM_HALF_SIGN_MASK);
        scratch[i / 2U] = (unsigned char)word;
        scratch[i / 2U + 1U] = (unsigned char)(word >> 8);
    }
    return FVM_OK;
}
