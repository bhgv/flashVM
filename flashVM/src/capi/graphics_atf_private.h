/* Copyright (c) 2026 bhgv
 * EN: Internal immutable spans for legacy raw ATF decoding.
 * RU: Внутренние неизменяемые диапазоны старого raw ATF.
 */
#ifndef FVM_GRAPHICS_ATF_PRIVATE_H
#define FVM_GRAPHICS_ATF_PRIVATE_H
#include "flashvm/graphics_atf.h"

#define ATF_PLATFORM_COUNT 3U /* DXT, PVRTC, ETC / Три варианта. */
#define ATF_BLOCK_SIDE 4U /* BC block width and height / Размер блока BC. */
#define ATF_BC1_BYTES 8U /* Encoded BC1 block / Блок BC1. */
#define ATF_BC3_BYTES 16U /* Encoded BC3 block / Блок BC3. */
#define ATF_RGBA_BYTES 4U /* Packed RGBA / Плотный RGBA. */


/* EN: A bounded borrowed DXT range in canonical face/mip order.
 * RU: Ограниченный диапазон DXT в каноническом порядке граней/mip. */
typedef struct FvmAtfLevel
{
    const unsigned char *data; /* Raw block start / Начало блоков. */
    unsigned int width; /* Logical width / Ширина. */
    unsigned int height; /* Logical height / Высота. */
} FvmAtfLevel;


/* EN: Fixed-size validated plan, no allocations or retained input.
 * RU: Проверенный план фиксированного размера без выделений и владения. */
typedef struct FvmAtfPlan
{
    FVM_GraphicsAtfInfo info; /* Validated metadata / Метаданные. */
    FvmAtfLevel spans[FVM_GRAPHICS_TEXTURE_CUBE][FVM_GRAPHICS_ATF_MAX_LEVELS]; /* Canonical faces / Грани. */
} FvmAtfPlan;


/* EN: Parse one exact legacy prefix from data available bytes into private plan.
 * RU: Разобрать один точный старый префикс из available байтов в план. */
FVM_Result fvm_atf_plan(const void *data, size_t available, FvmAtfPlan *plan);


/* EN: Decode one validated level to exact width*height*4 bytes; no allocation.
 * RU: Декодировать проверенный уровень в width*height*4 байтов без выделений. */
void fvm_atf_decode_level(const FvmAtfLevel *level, FVM_GraphicsAtfFormat format,
    unsigned char *rgba);

#endif
