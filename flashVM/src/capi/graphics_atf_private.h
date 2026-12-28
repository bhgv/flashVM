/* Copyright (c) 2026 bhgv
 * EN: Internal immutable spans for raw ATF decoding.
 * RU: Внутренние неизменяемые диапазоны raw ATF.
 */
#ifndef FVM_GRAPHICS_ATF_PRIVATE_H
#define FVM_GRAPHICS_ATF_PRIVATE_H
#include "flashvm/graphics_atf.h"

#define ATF_PLATFORM_COUNT 3U /* DXT, PVRTC, ETC / Три варианта. */
#define ATF_BLOCK_SIDE 4U /* BC block width and height / Размер блока BC. */
#define ATF_BC1_BYTES 8U /* Encoded BC1 block / Блок BC1. */
#define ATF_BC3_BYTES 16U /* Encoded BC3 block / Блок BC3. */
#define ATF_PVRTC_MIN_SIDE 8U /* Legacy padded minimum / Старый минимум с дополнением. */
#define ATF_PVRTC_WORD_BYTES 8U /* Modulation and colors / Модуляция и цвета. */
#define ATF_RGBA_BYTES 4U /* Packed RGBA / Плотный RGBA. */


/* EN: Bounded borrowed DXT, PVRTC, ETC1 and ETC2 ranges in canonical face/mip order.
 * RU: Ограниченные диапазоны DXT, PVRTC, ETC1 и ETC2 в каноническом порядке граней/mip. */
typedef struct FvmAtfLevel
{
    const unsigned char *data; /* DXT range or NULL / DXT или NULL. */
    const unsigned char *pvrtc; /* PVRTC1 4bpp range or NULL / PVRTC или NULL. */
    const unsigned char *etc; /* ETC1 range or NULL / ETC1 или NULL. */
    const unsigned char *etc2; /* ETC2 range or NULL / ETC2 или NULL. */
    unsigned int width; /* Logical width / Ширина. */
    unsigned int height; /* Logical height / Высота. */
} FvmAtfLevel;


/* EN/RU: Whole-chain decoder selection / Выбор декодера всей цепочки. */
typedef enum FvmAtfCodec
{
    ATF_CODEC_DXT, /* Preferred complete BC representation / Полный BC. */
    ATF_CODEC_ETC, /* Second choice / Второй вариант. */
    ATF_CODEC_PVRTC, /* Third choice / Третий вариант. */
    ATF_CODEC_ETC2 /* Fourth choice for v3 / Четвёртый вариант v3. */
} FvmAtfCodec;


/* EN: Fixed-size validated plan, no allocations or retained input.
 * RU: Проверенный план фиксированного размера без выделений и владения. */
typedef struct FvmAtfPlan
{
    FvmAtfCodec codec; /* Complete representation / Полное представление. */
    FVM_GraphicsAtfInfo info; /* Validated metadata / Метаданные. */
    FvmAtfLevel spans[FVM_GRAPHICS_TEXTURE_CUBE][FVM_GRAPHICS_ATF_MAX_LEVELS]; /* Canonical faces / Грани. */
} FvmAtfPlan;


/* EN: Dispatch a validated canonical face/level to the chosen whole-chain
 * decoder. plan: borrowed complete plan; face/level: validated indices;
 * rgba: exact writable logical level. Return decoder status, no allocation.
 * RU: Передать проверенную грань/уровень декодеру всей цепочки.
 * plan — план; face/level — проверенные индексы; rgba — точный выход.
 * Статус декодера, без выделений. */
FVM_Result fvm_atf_decode_span(const FvmAtfPlan *plan, unsigned int face,
    unsigned int level, unsigned char *rgba);


/* EN: Parse one exact raw prefix from data available bytes into private plan.
 * RU: Разобрать один точный raw-префикс из available байтов в план. */
FVM_Result fvm_atf_plan(const void *data, size_t available, FvmAtfPlan *plan);


/* EN: Decode one validated level to exact width*height*4 bytes; no allocation.
 * RU: Декодировать проверенный уровень в width*height*4 байтов без выделений. */
void fvm_atf_decode_level(const FvmAtfLevel *level, FVM_GraphicsAtfFormat format,
    unsigned char *rgba);


/* EN: Expand one ETC1 level, RGB only for tag 3; tag 5 also has a full
 * second ETC1 plane whose red component is alpha. Exact packed RGBA8.
 * Reject differential endpoints outside five-bit RGB; no retained state.
 * RU: Развернуть уровень ETC1: RGB для тега 3, для тега 5 вторая
 * полная плоскость ETC1 с альфой в красном канале. Точный RGBA8.
 * Отклонить выход дифференциального цвета за пять бит; без владения. */
FVM_Result fvm_atf_decode_etc1(const FvmAtfLevel *level,
    FVM_GraphicsAtfFormat format, unsigned char *rgba);


/* EN: Shared ETC1 individual/differential block in validated level,
 * clipped at bx/by; p is readable 8 bytes and a optional 8-byte alpha
 * from a second ETC1 plane. Reject invalid differential endpoints.
 * RU: Общий блок ETC1 с обрезкой в уровне по bx/by; p — 8 байтов,
 * a — необязательный 8-байтовый блок альфы. Неверные дельты отклоняются. */
FVM_Result fvm_atf_decode_etc1_block(const FvmAtfLevel *level, unsigned int bx,
    unsigned int by, const unsigned char *p, const unsigned char *a, unsigned char *rgba);


/* EN: Decode validated ETC2 RGB or ETC2/EAC alpha-first RGBA8 level
 * to exactly width*height*4 writable bytes; no allocation or I/O.
 * RU: Декодировать проверенный уровень ETC2 RGB или ETC2/EAC RGBA8
 * (альфа первой) в ровно width*height*4 байтов без выделений и I/O. */
FVM_Result fvm_atf_decode_etc2(const FvmAtfLevel *level,
    FVM_GraphicsAtfFormat format, unsigned char *rgba);


/* EN: Decode validated legacy PVRTC1 4bpp level to exact logical RGBA8;
 * wrap at the padded extent (min 8x8), clip to logical dimensions.
 * level: borrowed validated span; format: raw tag (3 forces opaque);
 * rgba: caller-owned width*height*4 writable bytes. No allocation/I/O.
 * RU: Декодировать проверенный PVRTC1 4bpp в точный логический RGBA8;
 * циклические края с дополнением (минимум 8x8), обрезка до размеров.
 * level: диапазон; format: тег (3 непрозрачный); rgba: выходные байты.
 * Без выделений/I/O. */
void fvm_atf_decode_pvrtc(const FvmAtfLevel *level, FVM_GraphicsAtfFormat format,
    unsigned char *rgba);

#endif
