/* Copyright (c) 2026 bhgv
 * EN: Dual ETC1 plane order, alpha selectors, mip and cube rollback.
 * RU: Порядок двух плоскостей ETC1, селекторы альфы, mip и откат куба.
 */


/* EN: Test distinct color and red alpha planes over two blocks, a clipped
 * mip, missing/malformed representation and exact scratch budget.
 * RU: Проверить различные плоскости цвета и красной альфы в двух блоках,
 * обрезанный mip, отсутствующее/неверное представление и точный лимит. */
static int etc_alpha(void)
{
    static const unsigned char both[] = {
        0xff,0,0,0,0,0,0,0, 0,0,0xff,0,0,0,0,0,
        0x4e,0xb3,0x98,0x80,0xcc,0xcc,0xaa,0xaa,
        0xe4,0x22,0x18,0x5f,0xff,0x00,0xf0,0xf0
    };
    static const unsigned char alpha_left[] = {86,128,50,8};
    static const unsigned char alpha_right[] = {240,246,236,230};
    static const unsigned char alpha_top[] = {240,255,222,202};
    static const unsigned char alpha_bottom[] = {245,255,151,15};
    static const unsigned char small[] = {
        0,0xff,0,0,0,0,0,0, 0x88,0x33,0x55,0,0,0,0,0
    };
    static const unsigned char dxt[] = {
        99,0,0,0,0,0,0,0, 0xe0,7,0,0,0,0,0,0,
        99,0,0,0,0,0,0,0, 0xe0,7,0,0,0,0,0,0
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t, opaque;
    FVM_GraphicsAtfInfo info;
    Wire w;
    unsigned char pixels[128], prior[128], mip[32], tail[8];
    unsigned int x,y;
    size_t i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,8,4,1,0,FVM_GRAPHICS_TEXTURE_DXT5,&t) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,8,4,1,0,FVM_GRAPHICS_TEXTURE_DXT1,&opaque) == FVM_OK);
    begin_atf(&w,5,3,2,2);
    append(&w,dxt,sizeof(dxt)); /* Partial DXT / Неполный DXT. */
    append(&w,NULL,0);
    append(&w,both,sizeof(both));
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,small,sizeof(small));
    finish_atf(&w);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK &&
        info.width == 8 && info.height == 4 && info.levels == 2 &&
        info.rgba_bytes == 160 && info.format == FVM_GRAPHICS_ATF_RAW_DXT5);
    for (i = 0; i < w.size; ++i)
    {
        CHECK(fvm_graphics_atf_probe(w.data,i,&info) == FVM_INVALID_ARGUMENT && info.encoded_bytes == w.size);
    }
    CHECK(fvm_graphics_texture_upload_atf(device,opaque,w.data,w.size,172) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,171) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (y = 0; y < 4; ++y)
    {
        for (x = 0; x < 8; ++x)
        {
            unsigned int alpha = x < 2 ? alpha_left[y] : x < 4 ? alpha_right[y] :
                y < 2 ? alpha_top[x-4] : alpha_bottom[x-4];
            CHECK(equal(pixels+(y*8U+x)*4U,x < 4 ? 255 : 2,2,x < 4 ? 2 : 255,alpha));
        }
    }
    memcpy(prior,pixels,sizeof(prior));
    CHECK(fvm_graphics_texture_read(device,t,0,1,mip,sizeof(mip)) == FVM_OK);
    for (i = 0; i < sizeof(mip); i += 4)
    {
        CHECK(equal(mip+i,2,255,2,138));
    }
    CHECK(fvm_graphics_texture_read(device,t,0,2,tail,sizeof(tail)) == FVM_OK);
    /* EN: Invalid differential endpoint in a non-red alpha-plane channel
     * is still ETC1 malformed data. Reject late before publication.
     * RU: Неверный дифференциальный цвет даже не красного канала альфы —
     * ошибка ETC1. Поздний отказ до публикации. */
    w.data[w.size-7] = 4;
    w.data[w.size-5] = 2;
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK &&
        !memcmp(pixels,prior,sizeof(prior)));
    CHECK(fvm_graphics_texture_read(device,t,0,1,pixels,sizeof(mip)) == FVM_OK &&
        !memcmp(pixels,mip,sizeof(mip)));
    CHECK(fvm_graphics_texture_read(device,t,0,2,pixels,sizeof(tail)) == FVM_OK &&
        !memcmp(pixels,tail,sizeof(tail)));
    /* EN: Complete DXT wins over an invalid skipped ETC alpha plane.
     * RU: Полный DXT имеет приоритет над неверной пропускаемой альфой ETC. */
    begin_atf(&w,5,3,2,1);
    append(&w,dxt,sizeof(dxt));
    append(&w,NULL,0);
    append(&w,both,sizeof(both));
    finish_atf(&w);
    w.data[w.size-8] = 4;
    w.data[w.size-5] = 2;
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,172) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,t,0,0,pixels,sizeof(pixels)) == FVM_OK);
    for (i = 0; i < sizeof(pixels); i += 4)
    {
        CHECK(equal(pixels+i,0,255,0,99));
    }
    begin_atf(&w,5,3,2,1);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,both,sizeof(both)/2); /* Missing alpha plane / Нет плоскости альфы. */
    finish_atf(&w);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_INVALID_ARGUMENT);
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Distinct alpha for all cube faces/mips, including 1x1; verify
 * canonical face remapping and late rollback across the entire cube.
 * RU: Разная альфа всех граней/mip куба (включая 1x1), проверить
 * перенумерацию граней и поздний откат всего куба. */
static int etc_alpha_cube(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle t;
    Wire w;
    unsigned char pair[16], pixels[16];
    unsigned int face, level, k;
    begin_atf(&w,0x85,1,1,2);
    for (face = 0; face < 6; ++face)
    {
        for (level = 0; level < 2; ++level)
        {
            memset(pair,0,sizeof(pair));
            pair[0] = 0x22;
            pair[8] = (unsigned char)((face + level) * 17U);
            append(&w,NULL,0);
            append(&w,NULL,0);
            append(&w,pair,sizeof(pair));
        }
    }
    finish_atf(&w);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,2,2,6,0,FVM_GRAPHICS_TEXTURE_DXT5,&t) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,120) == FVM_OK);
    /* EN: Change the first color and break last alpha; nothing may change.
     * RU: Изменить первый цвет и испортить последнюю альфу: без публикации. */
    w.data[19] = 0xee;
    w.data[w.size-8] = 4;
    w.data[w.size-5] = 2;
    CHECK(fvm_graphics_texture_upload_atf(device,t,w.data,w.size,120) == FVM_INVALID_ARGUMENT);
    for (face = 0; face < 6; ++face)
    {
        for (level = 0; level < 2; ++level)
        {
            const unsigned int bytes = level ? 4U : 16U;
            CHECK(fvm_graphics_texture_read(device,t,face,level,pixels,bytes) == FVM_OK);
            for (k = 0; k < bytes; k += 4)
            {
                CHECK(equal(pixels+k,36,2,2,((face^1U)+level)*17U+2U));
            }
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}
