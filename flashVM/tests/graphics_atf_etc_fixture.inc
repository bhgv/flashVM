/* Copyright (c) 2026 bhgv
 * EN: ETC1 fallback, independent wire colors, selection and atomic failure.
 * RU: Резервный ETC1, независимые цвета, выбор и атомарный отказ.
 */


/* EN: Two block modes, all selectors and clipped mip, then reject a bad
 * late delta without changing any prior face/level. DXT must win only when
 * every encoded level has DXT. RU: Оба режима, все селекторы и обрезка mip,
 * поздняя неверная дельта без изменения прежних данных. DXT только полная цепочка. */
static int etc_rgb(void)
{
    static const unsigned char etc[16] = {
        0x4e,0xb3,0x98,0x80,0xcc,0xcc,0xaa,0xaa,
        0xe4,0x22,0x18,0x5f,0xff,0x00,0xf0,0xf0
    };
    static const unsigned char left[4][3] = {
        {86,205,171},{128,247,213},{50,169,135},{8,127,93}
    };
    static const unsigned char right[4][3] = {
        {240,53,138},{246,59,144},{236,49,134},{230,43,128}
    };
    static const unsigned char top[4][3] = {
        {240,42,33},{255,62,53},{222,24,15},{202,4,0}
    };
    static const unsigned char bottom[4][3] = {
        {245,96,71},{255,232,207},{151,2,0},{15,0,0}
    };
    static const unsigned char dxt[16] = {0xe0,7,0,0,0,0,0,0,0xe0,7,0,0,0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    FVM_GraphicsTextureEncoding encoding;
    FVM_GraphicsAtfInfo info;
    Wire w;
    unsigned char pixels[128], prior[128], mip[32], tail[8];
    unsigned int x,y;
    size_t i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,8,4,1,0,&t) == FVM_OK);
    memset(tail,0x79,sizeof(tail));
    CHECK(fvm_graphics_texture_upload(device,t,0,2,tail,sizeof(tail)) == FVM_OK);
    begin_atf(&w,3,3,2,2);
    append(&w,dxt,sizeof(dxt)); /* Partial DXT is not selected / Неполный DXT не выбран. */
    append(&w,NULL,0);
    append(&w,etc,sizeof(etc));
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,etc+8,8);
    finish_atf(&w);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK &&
        info.width == 8 && info.height == 4 && info.levels == 2 && info.rgba_bytes == 160 &&
        info.format == FVM_GRAPHICS_ATF_RAW_DXT1);
    for (i = 0; i < w.size; ++i)
    {
        CHECK(fvm_graphics_atf_probe(w.data,i,&info) == FVM_INVALID_ARGUMENT && info.encoded_bytes == w.size);
    }
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,171) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4; ++y)
    {
        for (x = 0; x < 8; ++x)
        {
            const unsigned char *color = x < 2 ? left[y] : x < 4 ? right[y] :
                y < 2 ? top[x-4] : bottom[x-4];
            CHECK(equal(pixels+(y*8U+x)*4U,color[0],color[1],color[2],255));
        }
    }
    memcpy(prior,pixels,sizeof(prior));
    CHECK(fvm_graphics_texture_read(device,t,0,1,mip,sizeof(mip)) == FVM_OK);
    for (y = 0; y < 2; ++y)
    {
        for (x = 0; x < 4; ++x)
        {
            CHECK(equal(mip+(y*4U+x)*4U,top[x][0],top[x][1],top[x][2],255));
        }
    }
    CHECK(fvm_graphics_texture_read(device,t,0,2,pixels,sizeof(tail)) == FVM_OK &&
        !memcmp(pixels,tail,sizeof(tail)));
    /* EN: Make an invalid differential block in the last mip: 0 + (-4).
     * RU: Последний mip: неверный дифференциальный цвет 0 + (-4). */
    w.data[w.size-8] = 4;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK); /* Framing only / Только разметка. */
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels,prior,sizeof(prior)));
    CHECK(fvm_graphics_texture_read(device,t,0,1,pixels,sizeof(mip)) == FVM_OK &&
        !memcmp(pixels,mip,sizeof(mip)));
    w.data[w.size-8] = 0xfb; /* 31+3 also invalid / 31+3 тоже неверно. */
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_INVALID_ARGUMENT);
    begin_atf(&w,3,3,2,2);
    append(&w,dxt,sizeof(dxt));
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,etc+8,8);
    finish_atf(&w);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels,prior,sizeof(prior)));
    /* EN: Complete DXT wins despite opaque, invalid alternative ETC bits.
     * RU: Полный DXT выбран даже при непрозрачных неверных битах ETC. */
    begin_atf(&w,3,3,2,1);
    append(&w,dxt,sizeof(dxt));
    append(&w,NULL,0);
    append(&w,etc,sizeof(etc));
    finish_atf(&w);
    w.data[w.size-8] = 4;
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4)
    {
        CHECK(equal(pixels+i,0,255,0,255));
    }
    CHECK(fvm_graphics_texture_encoding(device,t,&encoding) == FVM_OK &&
        encoding == FVM_GRAPHICS_TEXTURE_RGBA);
    begin_atf(&w,5,0,0,1);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,etc,sizeof(etc)); /* Dual ETC alpha not admitted / Двойная альфа не допущена. */
    finish_atf(&w);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Entire cube uses ETC1, including tiny mips, canonical positive-first
 * order. A logical DXT1 texture is still compatible with opaque ETC1.
 * RU: Весь куб ETC1 с малыми mip и порядком плюс первым.
 * Логическая DXT1-текстура также допускает непрозрачный ETC1. */
static int etc_cube(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    Wire w;
    unsigned int face, level, k;
    unsigned char wire[8], pixels[16];
    begin_atf(&w,0x83,1,1,2);
    for (face = 0; face < 6; ++face)
    {
        for (level = 0; level < 2; ++level)
        {
            memset(wire,0,sizeof(wire));
            wire[0] = (unsigned char)((face + level) * 17U);
            append(&w,NULL,0);
            append(&w,NULL,0);
            append(&w,wire,sizeof(wire));
        }
    }
    finish_atf(&w);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,2,2,6,0,FVM_GRAPHICS_TEXTURE_DXT1,&t) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,120) == FVM_OK);
    for (face = 0; face < 6; ++face)
    {
        for (level = 0; level < 2; ++level)
        {
            const unsigned int bytes = level ? 4U : 16U;
            CHECK(fvm_graphics_texture_read(device,t,face,level,pixels,bytes) == FVM_OK);
            for (k = 0; k < bytes; k += 4)
            {
                CHECK(equal(pixels+k,((face^1U)+level)*17U+2U,2,2,255));
            }
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: All eight table values and selector sign/size, exact 1x1 crop.
 * RU: Все восемь таблиц, знак и величина селектора, точная обрезка 1x1. */
static int etc_tables(void)
{
    static const unsigned char expected[8][4] = {
        {138,144,134,128},{141,153,131,119},{145,165,127,107},{149,178,123,94},
        {154,196,118,76},{160,216,112,56},{169,242,103,30},{183,255,89,0}
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    unsigned int table, selector;
    unsigned char encoded[8], pixel[4];
    Wire w;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,1,1,1,1,&t) == FVM_OK);
    for (table = 0; table < 8; ++table)
    {
        for (selector = 0; selector < 4; ++selector)
        {
            memset(encoded,0,sizeof(encoded));
            encoded[0] = encoded[1] = encoded[2] = 0x88;
            encoded[3] = (unsigned char)(table << 5U);
            encoded[5] = (unsigned char)(selector >> 1U);
            encoded[7] = (unsigned char)(selector & 1U);
            begin_atf(&w,3,0,0,1);
            append(&w,NULL,0);
            append(&w,NULL,0);
            append(&w,encoded,sizeof(encoded));
            finish_atf(&w);
            CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,4) == FVM_OK);
            CHECK(fvm_graphics_texture_read(device,t,0,0,pixel,sizeof(pixel)) == FVM_OK &&
                equal(pixel,expected[table][selector],expected[table][selector],expected[table][selector],255));
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}
