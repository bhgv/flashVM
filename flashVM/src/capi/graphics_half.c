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
