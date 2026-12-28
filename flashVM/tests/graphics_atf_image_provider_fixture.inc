/* Copyright (c) 2026 bhgv
 * EN: Detached ATF owner/provider boundary with injected callback failures.
 * RU: Граница владельца/провайдера ATF с внедрёнными отказами callback.
 */
#include "flashvm/graphics_atf.h"


/* EN: Full-chain image uses no read or scratch. Partial image reads the
 * current tail; read failure never uploads, write failure is atomic.
 * RU: Полная цепочка без read/scratch; неполная читает текущий хвост.
 * Отказ чтения не пишет, ошибка записи атомарна. */
static int test_atf_image_provider(void)
{
    static const unsigned char asset[] = {
        'A','T','F',0,0,21,3,1,0,1, 0,0,8,0,248,0,0,0,0,0,0, 0,0,0,0,0,0
    };
    static const unsigned char red[8] = {255,0,0,255,255,0,0,255};
    static const unsigned char small[] = {
        'A','T','F',0,0,21,3,0,0,1, 0,0,8,224,7,0,0,0,0,0,0, 0,0,0,0,0,0
    };
    static const unsigned char green[4] = {0,255,0,255};
    const FVM_GraphicsGeometryBackend geometry = {
        sizeof(FVM_GraphicsGeometryBackend), FVM_GRAPHICS_GEOMETRY_ABI, mock_vertex_read
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    FVM_GraphicsAtfImage *image = NULL, *mip = NULL;
    MockDevice mock;
    unsigned char before[12], tail[4] = {8,9,10,11};
    memset(&mock,0,sizeof(mock));
    CHECK(fvm_graphics_atf_image_decode(asset,sizeof(asset),8,&image) == FVM_OK);
    CHECK(fvm_graphics_atf_image_decode(small,sizeof(small),4,&mip) == FVM_OK);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create(&config,&MockBackend,&mock,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,1,1,1,&texture) == FVM_OK);
    mock.fail = 1;
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,0) == FVM_ERROR &&
        mock.bytes[0] == 0 && mock.read_calls == 0);
    mock.fail = 0;
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,0) == FVM_OK &&
        !memcmp(mock.bytes,red,sizeof(red)) && mock.read_calls == 0);
    CHECK(fvm_graphics_texture_dispose(device,texture) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,1,1,2,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,12) == FVM_UNSUPPORTED &&
        mock.bytes[0] == 0 && mock.read_calls == 0);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,mip,12) == FVM_UNSUPPORTED &&
        mock.read_calls == 0);
    fvm_graphics_device_destroy(device);
    device = NULL;
    CHECK(fvm_graphics_device_create_with_geometry(&config,&MockBackend,NULL,&geometry,&mock,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,1,1,2,&texture) == FVM_OK);
    CHECK(fvm_graphics_texture_upload(device,texture,0,1,tail,sizeof(tail)) == FVM_OK);
    memcpy(before,mock.bytes,sizeof(before));
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,11) == FVM_OUT_OF_MEMORY &&
        mock.read_calls == 0 && !memcmp(mock.bytes,before,sizeof(before)));
    mock.fail_read_at = 1;
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,12) == FVM_ERROR &&
        mock.read_calls == 1 && !memcmp(mock.bytes,before,sizeof(before)));
    mock.fail_read_at = 0;
    mock.fail = 1;
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,12) == FVM_ERROR &&
        mock.read_calls == 2 && !memcmp(mock.bytes,before,sizeof(before)));
    mock.fail = 0;
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,12) == FVM_OK &&
        mock.read_calls == 3 && !memcmp(mock.bytes,red,sizeof(red)) &&
        !memcmp(mock.bytes+8,tail,sizeof(tail)));
    memcpy(before,mock.bytes,sizeof(before));
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,mip,11) == FVM_OUT_OF_MEMORY &&
        mock.read_calls == 3 && !memcmp(mock.bytes,before,sizeof(before)));
    mock.fail_read_at = 4;
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,mip,12) == FVM_ERROR &&
        mock.read_calls == 4 && !memcmp(mock.bytes,before,sizeof(before)));
    mock.fail_read_at = 0;
    mock.fail = 1;
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,mip,12) == FVM_ERROR &&
        mock.read_calls == 5 && !memcmp(mock.bytes,before,sizeof(before)));
    mock.fail = 0;
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,texture,1,mip,12) == FVM_OK &&
        mock.read_calls == 6 && !memcmp(mock.bytes,red,sizeof(red)) &&
        !memcmp(mock.bytes+8,green,sizeof(green)));
    fvm_graphics_device_destroy(device);
    fvm_graphics_atf_image_destroy(image);
    fvm_graphics_atf_image_destroy(mip);
    puts("ATF immutable image provider read/write, zero scratch and rollback: PASS");
    return 1;
}
