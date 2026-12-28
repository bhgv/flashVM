/* Copyright (c) 2026 bhgv
 * EN: Independent normalized RGBA8 sampler oracles with CPU and mock reads.
 * RU: Независимые эталоны нормированной выборки RGBA8 с CPU/mock чтением.
 */


/* EN: Compare four expected components within binary32 conversion tolerance.
 * RU: Сравнить четыре ожидаемые компоненты с допуском binary32. */
static int sample_rgba(const float *out, double r, double g, double b, double a)
{
    return fabs(out[0] - r) <= 0.000001 && fabs(out[1] - g) <= 0.000001 &&
        fabs(out[2] - b) <= 0.000001 && fabs(out[3] - a) <= 0.000001;
}


/* EN: Sample actual uploaded texels, levels, wrap seams and cube orientations.
 * RU: Выборка загруженных текселей, уровней, швов repeat и ориентаций куба. */
static int test_sampler_cpu(void)
{
    const unsigned char base[] = {255,0,0,0, 0,255,0,64, 0,0,255,128, 255,255,255,255};
    const unsigned char mip[] = {255,255,0,255};
    const float sentinel[] = {-4,-3,-2,-1};
    const double directions[][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsDevice *other = NULL;
    FVM_GraphicsHandle image, cube, raw, rect;
    FVM_GraphicsSamplerState sampler;
    FVM_GraphicsDeviceInfo before, after;
    float out[FVM_GRAPHICS_SAMPLE_COMPONENTS];
    unsigned char face_pixels[16];
    unsigned int face, tex;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config, &other) == FVM_OK);
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK &&
        sampler.struct_size == sizeof(sampler) && sampler.filter == FVM_GRAPHICS_TEXTURE_NEAREST &&
        sampler.mip == FVM_GRAPHICS_MIP_NONE && sampler.address_u == FVM_GRAPHICS_TEXTURE_CLAMP);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &image) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.5, 0.5, 0, &sampler, out) == FVM_OK &&
        sample_rgba(out, 0,0,0,0));
    CHECK(fvm_graphics_texture_upload(device, image, 0, 0, base, sizeof(base)) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, image, 0, 1, mip, sizeof(mip)) == FVM_OK);
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_graphics_device_info(device, &before) == FVM_OK);
    /* EN: UV origin top-left; nearest and clamp/repeat; no premultiplication.
     * RU: Начало UV сверху слева; nearest и clamp/repeat; без premultiply. */
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.25, 0.25, 100, &sampler, out) == FVM_OK && sample_rgba(out,1,0,0,0));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.75, 0.25, 0, &sampler, out) == FVM_OK && sample_rgba(out,0,1,0,64.0/255));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.25, 0.75, 0, &sampler, out) == FVM_OK && sample_rgba(out,0,0,1,128.0/255));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, DBL_MAX, DBL_MAX, 0, &sampler, out) == FVM_OK && sample_rgba(out,1,1,1,1));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, -DBL_MAX, -DBL_MAX, 0, &sampler, out) == FVM_OK && sample_rgba(out,1,0,0,0));
    sampler.address_u = FVM_GRAPHICS_TEXTURE_REPEAT;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, -0.25, 0.25, 0, &sampler, out) == FVM_OK && sample_rgba(out,0,1,0,64.0/255));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 1, 0.25, 0, &sampler, out) == FVM_OK && sample_rgba(out,1,0,0,0));
    sampler.filter = FVM_GRAPHICS_TEXTURE_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0, 0.25, 0, &sampler, out) == FVM_OK && sample_rgba(out,0.5,0.5,0,32.0/255));
    sampler.address_u = FVM_GRAPHICS_TEXTURE_CLAMP;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0, 0.25, 0, &sampler, out) == FVM_OK && sample_rgba(out,1,0,0,0));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.5, 0.5, 0, &sampler, out) == FVM_OK && sample_rgba(out,0.5,0.5,0.5,447.0/1020));
    sampler.address_u = sampler.address_v = FVM_GRAPHICS_TEXTURE_REPEAT;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0, 0, 0, &sampler, out) == FVM_OK && sample_rgba(out,0.5,0.5,0.5,447.0/1020));
    /* EN: Independent interpolation of the mip level and texel components.
     * RU: Независимая интерполяция уровня mip и компонент текселя. */
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    sampler.mip = FVM_GRAPHICS_MIP_NEAREST;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.25,0.25,0.49,&sampler,out) == FVM_OK && sample_rgba(out,1,0,0,0));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.25,0.25,0.5,&sampler,out) == FVM_OK && sample_rgba(out,1,1,0,1));
    sampler.mip = FVM_GRAPHICS_MIP_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.25,0.25,0.25,&sampler,out) == FVM_OK && sample_rgba(out,1,0.25,0,0.25));
    sampler.filter = FVM_GRAPHICS_TEXTURE_LINEAR;
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.5,0.5,0.5,&sampler,out) == FVM_OK && sample_rgba(out,0.75,0.75,0.25,(447.0/1020+1)/2));
    CHECK(fvm_graphics_texture_sample_face(device, image, 0, 0.5,0.5,DBL_MAX,&sampler,out) == FVM_OK && sample_rgba(out,1,1,0,1));
    CHECK(fvm_graphics_device_info(device, &after) == FVM_OK && before.used_bytes == after.used_bytes);
    /* EN: A 1x2 level repeats only along its non-unit axis.
     * RU: Уровень 1x2 повторяет только вдоль неединичной оси. */
    CHECK(fvm_graphics_texture_create(device, 1, 2, FVM_GRAPHICS_TEXTURE_2D, 1, &rect) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device, rect, 0, 0, base, 8) == FVM_OK);
    sampler.address_u = sampler.address_v = FVM_GRAPHICS_TEXTURE_REPEAT;
    CHECK(fvm_graphics_texture_sample_face(device, rect, 0, -9, 0.5, 0.4, &sampler,out) == FVM_OK && sample_rgba(out,0.5,0.5,0,32.0/255));
    /* EN: Test the documented six-axis order and face-local corner orientation.
     * RU: Проверить порядок шести осей и локальную ориентацию граней. */
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device, 2, 2, FVM_GRAPHICS_TEXTURE_CUBE, 1, &cube) == FVM_OK);
    for (face = 0; face < 6; ++face)
    {
        for (tex = 0; tex < 4; ++tex)
        {
            face_pixels[tex*4] = (unsigned char)(face*16+tex+1);
            face_pixels[tex*4+1] = (unsigned char)(tex*64);
            face_pixels[tex*4+2] = 0;
            face_pixels[tex*4+3] = 255;
        }
        CHECK(fvm_graphics_texture_upload(device, cube, face, 0, face_pixels, sizeof(face_pixels)) == FVM_OK);
        CHECK(fvm_graphics_texture_sample_cube(device,cube,directions[face][0],directions[face][1],directions[face][2],0,&sampler,out) == FVM_OK &&
            sample_rgba(out,(face*16+4)/255.0,192.0/255,0,1));
    }
    CHECK(fvm_graphics_texture_sample_cube(device,cube,1,0.5,0.5,0,&sampler,out) == FVM_OK && sample_rgba(out,1.0/255,0,0,1));
    CHECK(fvm_graphics_texture_sample_cube(device,cube,1,-1,-1,0,&sampler,out) == FVM_OK && sample_rgba(out,4.0/255,192.0/255,0,1));
    CHECK(fvm_graphics_texture_sample_cube(device,cube,-0.5,1,-0.5,0,&sampler,out) == FVM_OK && sample_rgba(out,33.0/255,0,0,1));
    CHECK(fvm_graphics_texture_sample_cube(device,cube,-0.5,0.5,1,0,&sampler,out) == FVM_OK && sample_rgba(out,65.0/255,0,0,1));
    /* EN: Reject invalid states and handles without output or allocation.
     * RU: Неверные состояния и токены не меняют выход и память. */
    memcpy(out, sentinel, sizeof(out));
    CHECK(fvm_graphics_texture_sample_cube(device,cube,0,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_cube(device,image,1,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_face(other,image,0,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_sample_face(device,image,1,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_buffer_create(device, 4, &raw) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,raw,0,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    if (HUGE_VAL > DBL_MAX)
    {
        CHECK(fvm_graphics_texture_sample_face(device,image,0,HUGE_VAL,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_graphics_texture_sample_face(device,image,0,0,0,HUGE_VAL,&sampler,out) == FVM_INVALID_ARGUMENT);
    }
    sampler.address_u = FVM_GRAPHICS_TEXTURE_REPEAT;
    CHECK(fvm_graphics_texture_sample_cube(device,cube,1,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    sampler.filter = (FVM_GraphicsTextureFilter)9;
    CHECK(fvm_graphics_texture_sample_face(device,image,0,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    CHECK(fvm_graphics_texture_dispose(device,image) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,image,0,0,0,0,&sampler,out) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(out,sentinel,sizeof(out)));
    fvm_graphics_device_destroy(other);
    fvm_graphics_device_destroy(device);
    puts("GraphicsSampler texels, bilinear, repeat, mip levels, cube orientation and stale tokens: PASS");
    return 1;
}


/* EN: Geometry read callback is optional; failure of a later texel keeps output.
 * RU: Callback чтения необязателен; отказ позднего текселя сохраняет out. */
static int test_sampler_provider(void)
{
    const FVM_GraphicsGeometryBackend geometry = {
        sizeof(FVM_GraphicsGeometryBackend), FVM_GRAPHICS_GEOMETRY_ABI, mock_vertex_read
    };
    const unsigned char image_bytes[] = {255,0,0,0, 0,255,0,64, 0,0,255,128, 255,255,255,255};
    const float sentinel[] = {-4,-3,-2,-1};
    FVM_GraphicsDeviceConfig config;
    MockDevice mock;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle image;
    FVM_GraphicsSamplerState sampler;
    float out[4];
    unsigned char packed[16];
    unsigned char untouched[16];
    memset(&mock, 0, sizeof(mock));
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_sampler_init(&sampler) == FVM_OK);
    sampler.filter = FVM_GRAPHICS_TEXTURE_LINEAR;
    memcpy(out, sentinel, sizeof(out));
    memset(untouched, 33, sizeof(untouched));
    memcpy(packed, untouched, sizeof(packed));
    CHECK(fvm_graphics_device_create(&config, &MockBackend, &mock, &device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,FVM_GRAPHICS_TEXTURE_2D,1,&image) == FVM_OK);
    CHECK(fvm_graphics_texture_sample_face(device,image,0,0.5,0.5,0,&sampler,out) == FVM_UNSUPPORTED);
    CHECK(!memcmp(out,sentinel,sizeof(out)) && !mock.read_calls);
    CHECK(fvm_graphics_texture_read(device,image,0,0,packed,sizeof(packed)) == FVM_UNSUPPORTED &&
        !memcmp(packed,untouched,sizeof(packed)) && !mock.read_calls);
    fvm_graphics_device_destroy(device);
    memset(&mock,0,sizeof(mock));
    CHECK(fvm_graphics_device_create_with_geometry(&config,&MockBackend,NULL,&geometry,&mock,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,FVM_GRAPHICS_TEXTURE_2D,1,&image) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,image,0,0,image_bytes,sizeof(image_bytes)) == FVM_OK);
    mock.fail_read_at = 3;
    CHECK(fvm_graphics_texture_sample_face(device,image,0,0.5,0.5,0,&sampler,out) == FVM_ERROR &&
        mock.read_calls == 3 && !memcmp(out,sentinel,sizeof(out)));
    mock.fail_read_at = 0;
    CHECK(fvm_graphics_texture_sample_face(device,image,0,0.5,0.5,0,&sampler,out) == FVM_OK &&
        mock.read_calls == 7 && sample_rgba(out,0.5,0.5,0.5,447.0/1020));
    mock.fail_read_at = 8;
    CHECK(fvm_graphics_texture_read(device,image,0,0,packed,sizeof(packed)) == FVM_ERROR &&
        !memcmp(packed,untouched,sizeof(packed)));
    mock.fail_read_at = 0;
    CHECK(fvm_graphics_texture_read(device,image,0,0,packed,sizeof(packed)) == FVM_OK &&
        !memcmp(packed,image_bytes,sizeof(packed)));
    fvm_graphics_device_destroy(device);
    puts("GraphicsSampler optional provider and rollback on third texel: PASS");
    return 1;
}
