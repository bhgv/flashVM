/* Copyright (c) 2026 bhgv
 * EN: Independent legacy ATF wire fixtures, BC expansion, bounds and rollback.
 * RU: Независимые фикстуры старого ATF, разворачивание BC, границы и откат.
 */
#include "flashvm/graphics_atf.h"
#include "flashvm/graphics_sampler.h"
#include "flashvm/graphics_multisample.h"
#include <string.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "ATF:%d: %s\n", __LINE__, #x); return 0; } } while (0)


typedef struct Wire
{
    unsigned char data[2048]; /* Original generated fixture / Оригинальная фикстура. */
    size_t size; /* Occupied bytes / Заполненные байты. */
} Wire;


/* EN: Write three explicit big-endian length bytes.
 * RU: Записать три явных байта длины BE. */
static void length24(unsigned char *dst, size_t n)
{
    dst[0] = (unsigned char)(n >> 16U);
    dst[1] = (unsigned char)(n >> 8U);
    dst[2] = (unsigned char)n;
}


/* EN: Begin old header with a placeholder length.
 * RU: Начать старый заголовок с временной длиной. */
static void begin_atf(Wire *w, unsigned int tag, unsigned int x, unsigned int y, unsigned int levels)
{
    memcpy(w->data, "ATF", 3);
    memset(w->data + 3, 0, 3);
    w->data[6] = (unsigned char)tag;
    w->data[7] = (unsigned char)x;
    w->data[8] = (unsigned char)y;
    w->data[9] = (unsigned char)levels;
    w->size = 10;
}


/* EN: Append one length-prefixed raw platform range, using dummy bytes for
 * unused platform encodings. RU: Дописать диапазон платформы с длиной;
 * для неиспользуемой кодировки применять тестовые байты. */
static void append(Wire *w, const unsigned char *src, size_t bytes)
{
    length24(w->data + w->size, bytes);
    w->size += 3;
    if (bytes)
    {
        if (src)
        {
            memcpy(w->data + w->size, src, bytes);
        }
        else
        {
            memset(w->data + w->size, 0x55, bytes);
        }
        w->size += bytes;
    }
}


/* EN: Finalize header, length excludes first six bytes.
 * RU: Завершить заголовок; длина без первых шести байтов. */
static void finish_atf(Wire *w)
{
    length24(w->data + 3, w->size - 6);
}


/* EN: Check exact four channels.
 * RU: Проверить точные четыре канала. */
static int equal(const unsigned char *p, unsigned int r, unsigned int g,
    unsigned int b, unsigned int a)
{
    return p[0] == r && p[1] == g && p[2] == b && p[3] == a;
}


/* EN: An 8x4 BC1 texture with two encoded mips and a preserved mip tail.
 * Verify both color modes, multiple blocks, lengths, failure atomicity.
 * RU: BC1 8x4 с двумя mip и сохраняемым хвостом. Проверить оба режима,
 * несколько блоков, длины и атомарность ошибки. */
static int rgb(void)
{
    static const unsigned char base[16] = {
        0x00,0xf8,0x1f,0x00, 0xe4,0xe4,0xe4,0xe4,
        0x00,0x00,0xff,0xff, 0xe4,0xe4,0xe4,0xe4
    };
    static const unsigned char green[8] = {0xe0,0x07,0,0,0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t, wrong;
    FVM_GraphicsTextureInfo layout;
    FVM_GraphicsAtfInfo info;
    FVM_GraphicsDeviceInfo usage;
    Wire w;
    unsigned char pixels[128], prior[128], tail[8];
    size_t i;
    begin_atf(&w, 3, 3, 2, 2);
    append(&w, base, sizeof(base));
    append(&w, NULL, 32);
    append(&w, NULL, 16);
    append(&w, green, sizeof(green));
    append(&w, NULL, 0);
    append(&w, NULL, 0);
    finish_atf(&w);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data, w.size, &info) == FVM_OK);
    CHECK(info.encoded_bytes == w.size && info.width == 8 && info.height == 4 &&
        info.faces == 1 && info.levels == 2 && info.rgba_bytes == 160 &&
        info.format == FVM_GRAPHICS_ATF_RAW_DXT1);
    w.data[w.size] = 0xff;
    CHECK(fvm_graphics_atf_probe(w.data, w.size + 1U, &info) == FVM_OK && info.encoded_bytes == w.size);
    for (i = 0; i < w.size; ++i)
    {
        CHECK(fvm_graphics_atf_probe(w.data, i, &info) != FVM_OK && info.encoded_bytes == w.size);
    }
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 8, 4, 1, 0, &t) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 4, 4, 1, 0, &wrong) == FVM_OK);
    layout.struct_size = sizeof(layout);
    CHECK(fvm_graphics_texture_info(device, t, &layout) == FVM_OK && layout.bytes == 172);
    memset(tail, 0x87, sizeof(tail));
    CHECK(fvm_graphics_texture_upload(device, t, 0, 2, tail, sizeof(tail)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, layout.bytes-1U) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_upload_atf(device, wrong, w.data, w.size, layout.bytes) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, layout.bytes) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (i = 0; i < 4; ++i)
    {
        const unsigned char *p = pixels + i*32U;
        CHECK(equal(p,255,0,0,255) && equal(p+4,0,0,255,255) &&
            equal(p+8,170,0,85,255) && equal(p+12,85,0,170,255) &&
            equal(p+16,0,0,0,255) && equal(p+20,255,255,255,255) &&
            equal(p+24,127,127,127,255) && equal(p+28,0,0,0,255));
    }
    memcpy(prior, pixels, sizeof(prior));
    CHECK(fvm_graphics_texture_read(device,t,0,1,pixels,32) == FVM_OK);
    for (i = 0; i < 32; i += 4)
    {
        CHECK(equal(pixels+i,0,255,0,255));
    }
    CHECK(fvm_graphics_texture_read(device,t,0,2,pixels,sizeof(tail)) == FVM_OK &&
        !memcmp(pixels,tail,sizeof(tail)));
    usage.struct_size = sizeof(usage);
    CHECK(fvm_graphics_device_info(device,&usage) == FVM_OK && usage.used_bytes == 256);
    /* Late invalid alternate length: no earlier mip may commit.
     * Поздняя неверная длина альтернативы: предыдущий mip не публикуется. */
    w.data[13] = 1;
    w.data[w.size-1U] = 1;
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,layout.bytes) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels,prior,sizeof(prior)));
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,layout.bytes) == FVM_INVALID_ARGUMENT);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Pack the literal selectors 0..7 twice into six bytes, independently
 * without 64-bit C. RU: Упаковать селекторы 0..7 дважды в шесть байтов. */
static void selectors(unsigned char *block)
{
    unsigned int i, j;
    memset(block+2,0,6);
    for (i = 0; i < 16; ++i)
    {
        for (j = 0; j < 3; ++j)
        {
            if ((i % 8U) & (1U << j))
            {
                unsigned int bit = 3U*i+j;
                block[2U+bit/8U] |= (unsigned char)(1U << (bit%8U));
            }
        }
    }
}


/* EN: BC3 alpha modes and four-color interpolation even with c0<=c1.
 * RU: Оба режима BC3 alpha и четыре цвета даже при c0<=c1. */
static int rgba(void)
{
    static const unsigned char high[8] = {210,0,180,150,120,90,60,30};
    static const unsigned char low[8] = {10,110,30,50,70,90,0,255};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    Wire w;
    unsigned char blocks[32], pixels[128];
    unsigned int i, j;
    memset(blocks,0,sizeof(blocks));
    blocks[0] = 210;
    blocks[1] = 0;
    blocks[16] = 10;
    blocks[17] = 110;
    for (i = 0; i < 32; i += 16)
    {
        selectors(blocks+i);
        blocks[i+10] = 0xff;
        blocks[i+11] = 0xff;
        memset(blocks+i+12,0xe4,4);
    }
    begin_atf(&w,5,3,2,1);
    append(&w,blocks,sizeof(blocks));
    append(&w,NULL,0);
    append(&w,NULL,0);
    finish_atf(&w);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,8,4,1,1,&t) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,sizeof(pixels)) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (i = 0; i < 4; ++i)
    {
        for (j = 0; j < 4; ++j)
        {
            static const unsigned char c[4] = {0,255,85,170};
            unsigned int k = (i*4U+j)%8U;
            CHECK(equal(pixels+(i*8U+j)*4U,c[j],c[j],c[j],high[k]));
            CHECK(equal(pixels+(i*8U+j+4U)*4U,c[j],c[j],c[j],low[k]));
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Six distinct ATF face colors and tiny mips, canonical positive-first
 * order; preserve active multisample target selection and retained charge.
 * RU: Шесть цветов граней ATF и малые mip, порядок плюс первым;
 * сохранить многовыборочную цель и удерживаемый объём памяти. */
static int cube(void)
{
    static const unsigned int c[6] = {0xf800,0x07e0,0x001f,0xffff,0xffe0,0xf81f};
    static const unsigned char expected[6][3] = {
        {0,255,0},{255,0,0},{255,255,255},{0,0,255},{255,0,255},{255,255,0}
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    FVM_GraphicsAtfInfo info;
    Wire w;
    unsigned char block[8], pixels[16];
    unsigned int face, level, p;
    begin_atf(&w,0x83,1,1,2);
    for (face = 0; face < 6; ++face)
    {
        for (level = 0; level < 2; ++level)
        {
            memset(block,0,sizeof(block));
            block[0] = (unsigned char)c[face];
            block[1] = (unsigned char)(c[face]>>8U);
            append(&w,block,sizeof(block));
            append(&w,NULL,0);
            append(&w,NULL,0);
        }
    }
    finish_atf(&w);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK && info.faces == 6 && info.rgba_bytes == 120);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,6,0,&t) == FVM_OK);
    CHECK(fvm_graphics_device_configure_reference_multisample(device,2,2,1,0) == FVM_OK);
    CHECK(fvm_graphics_device_set_render_texture_multisample(device,t,0,4,0) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,120) == FVM_OK);
    CHECK(fvm_graphics_device_reference_samples(device) == 4);
    for (face = 0; face < 6; ++face)
    {
        for (level = 0; level < 2; ++level)
        {
            unsigned int bytes = level ? 4U : 16U;
            CHECK(fvm_graphics_texture_read(device,t,face,level,pixels,bytes) == FVM_OK);
            for (p = 0; p < bytes; p+=4)
            {
                CHECK(equal(pixels+p,expected[face][0],expected[face][1],expected[face][2],255));
            }
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Unsupported/malformed headers and missing DXT; prefix framing.
 * RU: Неподдержанные/неверные заголовки и отсутствие DXT; длина префикса. */
static int reject(void)
{
    FVM_GraphicsAtfInfo info;
    Wire w;
    info.struct_size = sizeof(info);
    info.encoded_bytes = 999;
    begin_atf(&w,3,0,0,1);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,NULL,0);
    finish_atf(&w);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[6] = 0xff;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[6] = 2;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[6] = 3;
    w.data[7] = 12;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_INVALID_ARGUMENT);
    w.data[7] = 0;
    w.data[9] = 2;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_INVALID_ARGUMENT);
    w.data[9] = 1;
    w.data[w.size++] = 0;
    finish_atf(&w);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_INVALID_ARGUMENT && info.encoded_bytes == 999);
    return 1;
}


#include "graphics_atf_etc_fixture.inc"
#include "graphics_atf_etc_alpha_fixture.inc"
#include "graphics_atf_pvrtc_fixture.inc"
#include "graphics_atf_extended_fixture.inc"
#include "graphics_atf_etc2_fixture.inc"
#include "graphics_atf_image_fixture.inc"


/* EN/RU: Independent wire checks / Независимые проверки. */
int main(void)
{
    if (!rgb() || !rgba() || !cube() || !reject() || !etc_rgb() || !etc_cube() || !etc_tables() ||
        !etc_alpha() || !etc_alpha_cube() || !pv_modes() || !pv_rect() || !pv_cube() || !extended_v2() || !extended_v3() ||
        !etc2_modes() || !etc2_rgba() || !detached_cube() || !detached_range() || !detached_codecs())
    {
        return 1;
    }
    puts("ATF legacy/v2/v3 raw DXT1/DXT5/ETC1/PVRTC1/ETC2 RGB+alpha, mip ranges, cube order, detached images, limits and rollback: PASS");
    return 0;
}
