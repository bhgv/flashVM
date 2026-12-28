/* Copyright (c) 2026 bhgv
 * EN: Independent ETC2 T/H/planar and EAC wire colors, upload and selection.
 * RU: Независимые цвета ETC2 T/H/planar и EAC, загрузка и выбор.
 */


/* EN: Add a v3 level with ETC2 data only to fixture w; bytes accessible.
 * RU: Дописать уровень v3 только с ETC2 в w; bytes доступны. */
static void etc2_only(Wire *w, const unsigned char *data, size_t bytes)
{
    append_extended(w,NULL,0);
    append_extended(w,NULL,0);
    append_extended(w,NULL,0);
    append_extended(w,data,bytes);
}


/* EN: Independent endpoint/selector fixtures for T, H and planar. Each
 * row of T/H contains all four palette entries. Planar varies x and y.
 * RU: Независимые фикстуры T/H и planar. В строке T/H все четыре цвета;
 * planar меняется по x и y. */
static int etc2_modes(void)
{
    static const unsigned char blocks[24] = {
        4,240,240,2,255,0,240,240, /* T: green/red / T: зелёный/красный. */
        0,4,248,2,255,0,240,240,   /* H: blue/red / H: синий/красный. */
        0,0,4,127,0,0,31,192      /* Plane: H red, V green / Красный/зелёный. */
    };
    static const unsigned char t[4][3] = {{0,255,0},{255,3,3},{255,0,0},{252,0,0}};
    static const unsigned char h[4][3] = {{3,3,20},{0,0,14},{255,3,3},{252,0,0}};
    static const unsigned int plane[4] = {0,64,128,191};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    unsigned char pixels[64];
    unsigned int mode, x, y;
    Wire w;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,4,4,1,1,&texture) == FVM_OK);
    for (mode = 0; mode < 3; ++mode)
    {
        begin_extended(&w,3,0,3,2,2,1);
        etc2_only(&w,blocks+mode*8U,8);
        length32(w.data+8,w.size-12);
        CHECK(fvm_graphics_texture_upload_atf(device,texture,w.data,w.size,64) == FVM_OK);
        CHECK(fvm_graphics_texture_read(device,texture,0,0,pixels,64) == FVM_OK);
        for (y = 0; y < 4; ++y)
        {
            for (x = 0; x < 4; ++x)
            {
                const unsigned char *p = pixels+4U*(4U*y+x);
                if (mode == 2)
                {
                    CHECK(equal(p,plane[x],plane[y],0,255));
                }
                else
                {
                    const unsigned char *c = mode == 0 ? t[x] : h[x];
                    CHECK(equal(p,c[0],c[1],c[2],255));
                }
            }
        }
    }
    fvm_graphics_device_destroy(device);
    return 1;
}


/* EN: Pack EAC selectors from x*4+y modulo 8, most significant bit first.
 * Fill p[2..7], leaving base and multiplier unchanged.
 * RU: Упаковать селекторы EAC x*4+y modulo 8, старший бит первым;
 * заполнить p[2..7], сохраняя базу/множитель. */
static void eac_selectors(unsigned char *p)
{
    unsigned int k, b;
    memset(p+2,0,6);
    for (k = 0; k < 16; ++k)
    {
        for (b = 0; b < 3; ++b)
        {
            unsigned int pos = 3U*k+b;
            if ((k%8U) & (1U << (2U-b)))
            {
                p[2U+pos/8U] |= (unsigned char)(1U << (7U-pos%8U));
            }
        }
    }
}


/* EN: Two adjacent RGBA8 blocks EAC first, ETC2 color second. All alpha
 * selectors, zero multiplier, two small mips, no mixed platform chain,
 * exact scratch and late malformed-length rollback.
 * RU: Два соседних RGBA8 блока, EAC перед цветом. Все селекторы, нулевой
 * множитель, малые mip, без смешивания, точный scratch и поздний откат. */
static int etc2_rgba(void)
{
    static const unsigned char expected[8] = {94,88,82,70,104,110,116,128};
    unsigned char payload[32] = {100,32,0,0,0,0,0,0, 0,255,0,0,0,0,0,0,
        137,0,255,255,255,255,255,255, 255,0,0,0,0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    FVM_GraphicsAtfInfo info;
    unsigned char pixels[128], prior[128];
    Wire w;
    size_t payload_end;
    unsigned int x,y;
    eac_selectors(payload);
    begin_extended(&w,3,0,5,3,2,3);
    etc2_only(&w,payload,sizeof(payload));
    etc2_only(&w,payload,16);
    etc2_only(&w,payload+16,16);
    payload_end = w.size;
    length32(w.data+8,w.size-12);
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_OK && info.rgba_bytes == 168);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,8,4,1,3,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf(device,texture,w.data,w.size,167) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_upload_atf(device,texture,w.data,w.size,168) == FVM_OK);
    CHECK(fvm_graphics_texture_read(device,texture,0,0,pixels,128) == FVM_OK);
    for (y = 0; y < 4; ++y)
    {
        for (x = 0; x < 8; ++x)
        {
            const unsigned char *p = pixels+4U*(8U*y+x);
            if (x < 4)
            {
                CHECK(equal(p,2,255,2,expected[(x*4U+y)%8U]));
            }
            else
            {
                CHECK(equal(p,255,2,2,137));
            }
        }
    }
    memcpy(prior,pixels,128);
    CHECK(fvm_graphics_texture_read(device,texture,0,2,pixels,8) == FVM_OK &&
        equal(pixels,255,2,2,137) && equal(pixels+4,255,2,2,137));
    w.data[payload_end-17U] = 15; /* Incorrect late range / Неверная поздняя длина. */
    CHECK(fvm_graphics_texture_upload_atf(device,texture,w.data,w.size,168) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_read(device,texture,0,0,pixels,128) == FVM_OK &&
        !memcmp(pixels,prior,128));
    begin_extended(&w,3,0,5,3,2,2);
    etc2_only(&w,payload,sizeof(payload));
    append_extended(&w,payload,16); /* DXT only at second mip / DXT только второй mip. */
    append_extended(&w,NULL,0);
    append_extended(&w,NULL,0);
    append_extended(&w,NULL,0);
    length32(w.data+8,w.size-12);
    CHECK(fvm_graphics_atf_probe(w.data,w.size,&info) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_upload_atf(device,texture,w.data,w.size,168) == FVM_UNSUPPORTED);
    CHECK(fvm_graphics_texture_read(device,texture,0,0,pixels,128) == FVM_OK &&
        !memcmp(pixels,prior,128));
    fvm_graphics_device_destroy(device);
    return 1;
}
