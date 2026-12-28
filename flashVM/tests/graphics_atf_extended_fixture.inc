/* Copyright (c) 2026 bhgv
 * EN: Original v2/v3 headers, explicit prefix hints and four-slot framing.
 * RU: Оригинальные заголовки v2/v3, признаки префикса и четыре диапазона.
 */


/* EN: Write n as explicit 32-bit BE bytes in the fixture buffer dst.
 * RU: Записать n как явное 32-битное BE в буфер dst. */
static void length32(unsigned char *dst, size_t n)
{
    dst[0] = (unsigned char)(n >> 24U);
    dst[1] = (unsigned char)(n >> 16U);
    dst[2] = (unsigned char)(n >> 8U);
    dst[3] = (unsigned char)n;
}


/* EN: Start a complete versioned header in w, flags are raw byte 5;
 * x/y exponents, tag and total declared level count follow length.
 * RU: Создать версионный заголовок w, flags — байт 5; x/y, тег и число mip. */
static void begin_extended(Wire *w, unsigned int version, unsigned int flags,
    unsigned int tag, unsigned int x, unsigned int y, unsigned int levels)
{
    static const unsigned char prefix[16] = {'A','T','F',0,0,0,255,0,0,0,0,0,0,0,0,0};
    memcpy(w->data, prefix, sizeof(prefix));
    w->data[5] = (unsigned char)flags;
    w->data[7] = (unsigned char)version;
    w->data[12] = (unsigned char)tag;
    w->data[13] = (unsigned char)x;
    w->data[14] = (unsigned char)y;
    w->data[15] = (unsigned char)levels;
    w->size = sizeof(prefix);
}


/* EN: Append 32-bit BE raw range with bytes readable at src or zero fill.
 * RU: Дописать диапазон с BE длиной, bytes из src либо нули. */
static void append_extended(Wire *w, const unsigned char *src, size_t bytes)
{
    length32(w->data + w->size, bytes);
    w->size += 4U;
    if (bytes)
    {
        if (src)
        {
            memcpy(w->data + w->size, src, bytes);
        }
        else
        {
            memset(w->data + w->size, 0, bytes);
        }
        w->size += bytes;
    }
}


/* EN: Complete v2 base prefix with two explicit empty mips and preserve
 * previous destination tail. Then mutate each header and late range.
 * RU: Базовый префикс v2 с двумя пустыми mip; сохранить хвост назначения.
 * Затем изменить поля заголовка и поздние диапазоны. */
static int extended_v2(void)
{
    static const unsigned char red[8] = {0,248,0,0,0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    FVM_GraphicsAtfInfo info;
    unsigned char tail[16], pixels[64];
    Wire w;
    unsigned int i;
    size_t tailpos;
    begin_extended(&w, 2, 2, 3, 2, 2, 3);
    append_extended(&w, red, 8);
    append_extended(&w, NULL, 0);
    append_extended(&w, NULL, 0);
    tailpos = w.size;
    for (i = 0; i < 6; ++i)
    {
        append_extended(&w, NULL, 0);
    }
    length32(w.data + 8, w.size - 12);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK && info.encoded_bytes == w.size &&
        info.width == 4 && info.height == 4 && info.levels == 1 && info.rgba_bytes == 64);
    for (i = 0; i < w.size; ++i)
    {
        CHECK(fvm_graphics_atf_probe(w.data,i,&info) != FVM_OK && info.encoded_bytes == w.size);
    }
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,4,4,1,3,&t) == FVM_OK);
    memset(tail, 71, sizeof(tail));
    CHECK(fvm_graphics_texture_upload(device,t,0,1,tail,sizeof(tail)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,83) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,84) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4)
    {
        CHECK(equal(pixels+i,255,0,0,255));
    }
    CHECK(fvm_graphics_texture_read(device,t,0,1,pixels,sizeof(tail)) == FVM_OK &&
        !memcmp(pixels,tail,sizeof(tail)));
    w.data[5] = 1;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK && info.levels == 1);
    w.data[5] = 0;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[5] = 8;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_INVALID_ARGUMENT);
    w.data[5] = 2;
    w.data[7] = 4;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[7] = 2;
    w.data[4] = 1;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[4] = 0;
    w.data[12] = 131;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    w.data[12] = 3;
    w.data[8] = 255;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_INVALID_ARGUMENT);
    length32(w.data + 8, w.size - 12);
    /* A nonempty tail has correct raw block length but is excluded.
     * Непустой хвост имеет правильную длину, но исключён. */
    memmove(w.data+tailpos+12,w.data+tailpos+4,w.size-tailpos-4);
    memcpy(w.data+tailpos+4, red, 8);
    length32(w.data+tailpos,8);
    w.size += 8;
    length32(w.data+8,w.size-12);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,84) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK &&
        equal(pixels,255,0,0,255));
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: v3 four slots per level: ETC1 selected with no DXT, valid ETC2
 * size checked even when skipped; prove fourth slot and exact end validation.
 * RU: V3: четыре диапазона. ETC1 без DXT; пропуск ETC2 с верной длиной;
 * проверка четвёртого диапазона и точного конца. */
static int extended_v3(void)
{
    static const unsigned char etc[8] = {0,255,0,0,0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    FVM_GraphicsAtfInfo info;
    unsigned char pixel[4];
    Wire w;
    begin_extended(&w,3,0,3,0,0,1);
    append_extended(&w,NULL,0);
    append_extended(&w,NULL,0);
    append_extended(&w,etc,sizeof(etc));
    append_extended(&w,NULL,8);
    length32(w.data+8,w.size-12);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK && info.encoded_bytes == w.size);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,1,1,1,1,&t) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,4) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixel,4) == FVM_OK && equal(pixel,2,255,2,255));
    w.data[w.size-9] = 7;
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,4) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixel,4) == FVM_OK && equal(pixel,2,255,2,255));
    begin_extended(&w,3,0,3,0,0,1);
    append_extended(&w,NULL,0);
    append_extended(&w,NULL,0);
    append_extended(&w,NULL,0);
    append_extended(&w,NULL,8);
    length32(w.data+8,w.size-12);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,4) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixel,4) == FVM_OK && equal(pixel,2,2,2,255));
    fvm_graphics_device_destroy(device);
    return 1;
}
