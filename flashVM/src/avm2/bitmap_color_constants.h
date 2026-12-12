/* Copyright (c) 2026 bhgv
 * EN: Define the pixel layout, fixed-point formats and work units for AVM2 colors.
 * RU: Задать формат пикселей, фиксированную точку и единицы работы для цветов AVM2.
 */
#ifndef FVM_AVM2_BITMAP_COLOR_CONSTANTS_H
#define FVM_AVM2_BITMAP_COLOR_CONSTANTS_H

#define FVM_AVM2_BITMAP_CHANNELS 4U             /* Components per straight RGBA pixel. */
#define FVM_AVM2_BITMAP_ALPHA_INDEX 3U          /* Alpha offset in a native RGBA pixel. */
#define FVM_AVM2_BITMAP_CHANNEL_MAX 255U        /* Maximum channel byte and full opacity. */
#define FVM_AVM2_BITMAP_COLOR_ONE 256           /* Unit multiplier in SWF signed 8.8. */
#define FVM_AVM2_BITMAP_COLOR_MIN (-32768)      /* Minimum signed transform coefficient. */
#define FVM_AVM2_BITMAP_COLOR_MAX 32767         /* Maximum signed transform coefficient. */
#define FVM_AVM2_BITMAP_ALPHA_FACTOR_BITS 16U   /* Fraction bits in the inverse alpha table. */
#define FVM_AVM2_BITMAP_COLOR_WORK_PIXELS 256U  /* Color transform pixels per work unit. */
#endif
