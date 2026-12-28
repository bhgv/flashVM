/* Copyright (c) 2026 bhgv
 * EN/RU: Independent PVRTC words in legacy ATF / Независимые слова PVRTC в ATF.
 */


/* EN/RU: Author one LE word from row selectors, A/B endpoints /
 * Записать слово LE из селекторов строк и цветов A/B. p: output / выход. */
static void pv_word(unsigned char *p, unsigned char selectors, unsigned int a, unsigned int b)
{
    memset(p, selectors, 4);
    p[4] = (unsigned char)a;
    p[5] = (unsigned char)(a >> 8U);
    p[6] = (unsigned char)b;
    p[7] = (unsigned char)(b >> 8U);
}


/* EN/RU: Create a valid PVRTC-only mip, all four/eight words identical /
 * Создать mip только PVRTC, все слова одинаковы. w: wire / данные;
 * pv: raw bytes / данные; n: length / размер. */
static void pv_mip(Wire *w, const unsigned char *pv, size_t n)
{
    append(w, NULL, 0);
    append(w, pv, n);
    append(w, NULL, 0);
}


/* EN/RU: Verify selector modes, translucent endpoints, legacy opaque RGB,
 * and exact scratch boundary / Проверить режимы, прозрачные цвета, RGB,
 * точный предел scratch. */
static int pv_modes(void)
{
    static const unsigned char standard[4] = {0, 95, 159, 255};
    static const unsigned char punch[4] = {0, 127, 127, 255};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t, rgb_texture;
    FVM_GraphicsAtfInfo info;
    Wire w;
    unsigned char pv[32], pixels[256], prior[256];
    unsigned int i, tag, mode, x;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device, 8, 8, 1, 1, FVM_GRAPHICS_TEXTURE_DXT5, &t) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device, 8, 8, 1, 1, FVM_GRAPHICS_TEXTURE_DXT1, &rgb_texture) == FVM_OK);
    for (mode = 0; mode < 2; ++mode)
    {
        for (i = 0; i < 32; i += 8)
        {
            pv_word(pv+i, 0xe4, 0x8000U | mode, 0xffffU);
        }
        for (tag = 3; tag <= 5; tag += 2)
        {
            FVM_GraphicsHandle target = tag == 3 ? rgb_texture : t;
            begin_atf(&w, tag, 3, 3, 1);
            pv_mip(&w, pv, sizeof(pv));
            finish_atf(&w);
            info.struct_size = sizeof(info);
            CHECK(fvm_graphics_atf_probe(w.data, w.size, &info) == FVM_OK && info.rgba_bytes == sizeof(pixels));
            for (i = 0; i < w.size; ++i)
            {
                CHECK(fvm_graphics_atf_probe(w.data, i, &info) == FVM_INVALID_ARGUMENT);
            }
            CHECK(fvm_graphics_texture_upload_atf(device, target, w.data, w.size, sizeof(pixels)-1U) == FVM_OUT_OF_MEMORY);
            CHECK(fvm_graphics_texture_upload_atf(device, target, w.data, w.size, sizeof(pixels)) == FVM_OK);
            CHECK(fvm_graphics_texture_read(device, target, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
            for (i = 0; i < sizeof(pixels); i += 4)
            {
                unsigned int color;
                x = (i / 4U) % 4U;
                color = mode ? punch[x] : standard[x];
                CHECK(equal(pixels+i, color, color, color, mode && x == 2U && tag == 5 ? 0 : 255));
            }
        }
    }
    for (i = 0; i < 32; i += 8)
    {
        pv_word(pv+i, 0xe4, 0x3fba, 0x7a35);
    }
    begin_atf(&w, 5, 3, 3, 1);
    pv_mip(&w, pv, sizeof(pv));
    finish_atf(&w);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, sizeof(pixels)) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, t, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    CHECK(equal(pixels, 255, 189, 181, 102));
    CHECK(equal(pixels+12, 173, 49, 82, 238));
    memcpy(prior, pixels, sizeof(prior));
    /* Malformed PVRTC length and mismatched token must not publish. */
    CHECK(fvm_graphics_texture_upload_atf(device, rgb_texture, w.data, w.size, sizeof(pixels)) == FVM_INVALID_ARGUMENT);
    w.data[15] = 31;
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, sizeof(pixels)) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device, t, 0, 0, pixels, sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels, prior, sizeof(pixels)));
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN/RU: Rectangular Morton mapping, interpolation across wrapped edge,
 * padded mip, preserved tail and whole-chain precedence /
 * Прямоугольный Morton, интерполяция края, дополненный mip, хвост и приоритет. */
static int pv_rect(void)
{
    static const unsigned int r[16] = {127,63,0,63,127,191,255,191,127,63,0,63,127,191,255,191};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    FVM_GraphicsAtfInfo info;
    Wire w;
    unsigned char pv[64], small[32], dxt[64], etc[64], pixels[512], tail[4];
    unsigned int i, x, y;
    for (i = 0; i < 8; ++i)
    {
        pv_word(pv + 8U*i, 0, i & 2U ? 0xfc00U : 0x8000U, 0xffffU);
    }
    for (i = 0; i < 4; ++i)
    {
        pv_word(small + 8U*i, 0, 0x83e0U, 0xffffU);
    }
    for (i = 0; i < 64; i += 8)
    {
        memset(dxt + i, 0, 8);
        dxt[i] = 31;
        memset(etc + i, 0, 8);
    }
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 16, 8, 1, 0, &t) == FVM_OK);
    memset(tail, 0x86, sizeof(tail));
    CHECK(fvm_graphics_texture_upload(device, t, 0, 4, tail, sizeof(tail)) == FVM_OK);
    begin_atf(&w, 3, 4, 3, 2);
    append(&w, dxt, sizeof(dxt));
    append(&w, pv, sizeof(pv));
    append(&w, NULL, 0);
    pv_mip(&w, small, sizeof(small));
    finish_atf(&w);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, 684) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, t, 0, 0, pixels, sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 8; ++y)
    {
        for (x = 0; x < 16; ++x)
        {
            CHECK(equal(pixels + (16U*y+x)*4U, r[x], 0, 0, 255));
        }
    }
    CHECK(fvm_graphics_texture_read(device, t, 0, 1, pixels, 128) == FVM_OK);
    for (i = 0; i < 128; i += 4)
    {
        CHECK(equal(pixels+i, 0, 255, 0, 255));
    }
    CHECK(fvm_graphics_texture_read(device, t, 0, 4, pixels, sizeof(tail)) == FVM_OK && !memcmp(tail, pixels, sizeof(tail)));
    /* Complete ETC wins over complete PVRTC, preserving prior priority. */
    begin_atf(&w, 3, 4, 3, 1);
    append(&w, NULL, 0);
    append(&w, pv, sizeof(pv));
    append(&w, etc, sizeof(etc));
    finish_atf(&w);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, 684) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, t, 0, 0, pixels, sizeof(pixels)) == FVM_OK && equal(pixels, 2, 2, 2,255));
    begin_atf(&w, 3, 4, 3, 1);
    append(&w, dxt, sizeof(dxt));
    append(&w, pv, sizeof(pv));
    append(&w, etc, sizeof(etc));
    finish_atf(&w);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, 684) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device, t, 0, 0, pixels, sizeof(pixels)) == FVM_OK && equal(pixels,0,0,255,255));
    begin_atf(&w, 3, 4, 3, 2);
    pv_mip(&w, pv, sizeof(pv));
    append(&w, dxt, 16);
    append(&w, NULL, 0);
    append(&w, NULL, 0);
    finish_atf(&w);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data, w.size, &info) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, 684) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_read(device, t, 0, 0, pixels, sizeof(pixels)) == FVM_OK && equal(pixels,0,0,255,255));
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN/RU: All six faces, tiny legacy mips and canonical face swizzle /
 * Все шесть граней, малые mip и каноническая перестановка граней. */
static int pv_cube(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    Wire w;
    unsigned char pv[32], pixels[16];
    unsigned int face, mip, i, v;
    begin_atf(&w, 0x85, 1, 1, 2);
    for (face = 0; face < 6; ++face)
    {
        for (mip = 0; mip < 2; ++mip)
        {
            for (i = 0; i < 32; i += 8)
            {
                pv_word(pv+i, 0, ((face+1U) << 12U) | ((7U+mip) << 8U), 0);
            }
            pv_mip(&w, pv, sizeof(pv));
        }
    }
    finish_atf(&w);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device, 2, 2, 6, 2, FVM_GRAPHICS_TEXTURE_DXT5, &t) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device, t, w.data, w.size, 120) == FVM_OK);
    for (face = 0; face < 6; ++face)
    {
        for (mip = 0; mip < 2; ++mip)
        {
            v = mip ? 140 : 115;
            CHECK(fvm_graphics_texture_read(device, t, face, mip, pixels, mip ? 4 : 16) == FVM_OK);
            for (i = 0; i < (mip ? 4U : 16U); i += 4)
            {
                CHECK(equal(pixels+i, v, 0, 0, ((face ^ 1U)+1U)*34U));
            }
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}
