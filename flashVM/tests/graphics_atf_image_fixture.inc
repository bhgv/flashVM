/* Copyright (c) 2026 bhgv
 * EN: Detached image decode and owner publication, including worker handoff.
 * RU: Независимое декодирование и публикация владельцем, передача из потока.
 */
#if defined(__unix__) || defined(__APPLE__)
#include <pthread.h>
#define ATF_IMAGE_PTHREAD 1 /* Actual POSIX worker / Реальный поток POSIX. */
#endif


/* EN: Worker-local result; immutable input owned by joining test.
 * RU: Результат потока; неизменяемый вход принадлежит ожидающему тесту. */
typedef struct ImageJob
{
    const Wire *source; /* Stable ATF input / Стабильный ATF. */
    size_t cap; /* Decoded byte cap / Лимит RGBA. */
    FVM_GraphicsAtfImage *image; /* Transferred after join / Передать после join. */
    FVM_Result result; /* Decoder status / Статус. */
} ImageJob;


/* EN: Decode the job without device or guest; caller joins before access.
 * RU: Декодировать job без устройства/гостя; доступ вызывающего после join. */
static void *decode_image_job(void *arg)
{
    ImageJob *job = (ImageJob *)arg;
    job->result = fvm_graphics_atf_image_decode(job->source->data, job->source->size,
        job->cap, &job->image);
    return NULL;
}


/* EN: Exercise concurrent independent decode of the same stable input
 * (or sequential decode on non-POSIX) then transfer after join to owner.
 * Verify faces canonical, all omitted mip tails read at publication time,
 * input disappearance, image reuse, lost/foreign tokens and exact caps.
 * RU: Параллельное декодирование общего стабильного входа (или
 * последовательное вне POSIX), передача после join. Грани каноничны,
 * хвост на момент публикации, исчезновение входа, повторное использование,
 * потерянный/чужой токен и точные лимиты. */
static int detached_cube(void)
{
    static const unsigned short colors[6] = {0xf800,0x07e0,0x001f,0xffff,0xffe0,0xf81f};
    static const unsigned char expected[6][3] = {
        {0,255,0},{255,0,0},{255,255,255},{0,0,255},{255,0,255},{255,255,0}
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL, *other = NULL;
    FVM_GraphicsHandle full, partial, wrong, foreign, disposed;
    FVM_GraphicsAtfInfo info;
    FVM_GraphicsAtfImage *same;
    Wire w;
    ImageJob jobs[2];
    unsigned char block[8], pixels[16], tail[4];
    unsigned int face, p;
    size_t i;
#ifdef ATF_IMAGE_PTHREAD
    pthread_t threads[2];
    int second;
#endif
    begin_atf(&w,0x83,1,1,1);
    for (face = 0; face < 6U; ++face)
    {
        memset(block,0,sizeof(block));
        block[0] = (unsigned char)colors[face];
        block[1] = (unsigned char)(colors[face] >> 8U);
        append(&w,block,sizeof(block));
        append(&w,NULL,0);
        append(&w,NULL,0);
    }
    finish_atf(&w);
    memset(jobs,0,sizeof(jobs));
    for (i = 0; i < 2; ++i)
    {
        jobs[i].source = &w;
        jobs[i].cap = 96;
    }
#ifdef ATF_IMAGE_PTHREAD
    CHECK(pthread_create(&threads[0],NULL,decode_image_job,&jobs[0]) == 0);
    second = pthread_create(&threads[1],NULL,decode_image_job,&jobs[1]);
    CHECK(pthread_join(threads[0],NULL) == 0);
    CHECK(second == 0);
    CHECK(pthread_join(threads[1],NULL) == 0);
#else
    decode_image_job(&jobs[0]);
    decode_image_job(&jobs[1]);
#endif
    CHECK(jobs[0].result == FVM_OK && jobs[1].result == FVM_OK &&
        jobs[0].image && jobs[1].image && jobs[0].image != jobs[1].image);
    same = jobs[0].image;
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_image_info(same,&info) == FVM_OK &&
        info.width == 2 && info.height == 2 && info.faces == 6 &&
        info.levels == 1 && info.rgba_bytes == 96 && info.encoded_bytes == w.size);
    CHECK(fvm_graphics_atf_image_decode(w.data,w.size,95,&same) == FVM_OUT_OF_MEMORY &&
        same == jobs[0].image);
    CHECK(fvm_graphics_atf_image_decode(w.data,w.size-1,96,&same) == FVM_INVALID_ARGUMENT &&
        same == jobs[0].image);
    info.struct_size = 0;
    CHECK(fvm_graphics_atf_image_info(same,&info) == FVM_INVALID_ARGUMENT && info.rgba_bytes == 96);
    memset(&w,0,sizeof(w)); /* Input no longer retained / Вход больше не удерживается. */
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&other) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,2,2,6,1,FVM_GRAPHICS_TEXTURE_DXT1,&full) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,2,2,6,2,&partial) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,2,2,6,1,FVM_GRAPHICS_TEXTURE_DXT5,&wrong) == FVM_OK);
    CHECK(fvm_graphics_texture_create(other,2,2,6,1,&foreign) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(device,foreign,same,0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image(device,wrong,same,0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image(device,full,NULL,0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image(device,full,same,0) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(other,foreign,jobs[1].image,0) == FVM_OK);
    for (face = 0; face < 6U; ++face)
    {
        memset(tail,70+face,sizeof(tail));
        CHECK(fvm_graphics_texture_upload(device,partial,face,1,tail,sizeof(tail)) == FVM_OK);
    }
    CHECK(fvm_graphics_texture_upload_atf_image(device,partial,same,119) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_read(device,partial,5,0,pixels,sizeof(pixels)) == FVM_OK &&
        equal(pixels,0,0,0,0));
    CHECK(fvm_graphics_texture_upload_atf_image(device,partial,same,120) == FVM_OK);
    for (face = 0; face < 6U; ++face)
    {
        CHECK(fvm_graphics_texture_read(device,full,face,0,pixels,sizeof(pixels)) == FVM_OK);
        for (p = 0; p < sizeof(pixels); p += 4U)
        {
            CHECK(equal(pixels+p,expected[face][0],expected[face][1],expected[face][2],255));
        }
        CHECK(fvm_graphics_texture_read(device,partial,face,0,pixels,sizeof(pixels)) == FVM_OK &&
            equal(pixels,expected[face][0],expected[face][1],expected[face][2],255));
        CHECK(fvm_graphics_texture_read(device,partial,face,1,tail,sizeof(tail)) == FVM_OK &&
            equal(tail,70+face,70+face,70+face,70+face));
    }
    disposed = full;
    CHECK(fvm_graphics_texture_dispose(device,full) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(device,disposed,same,0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image(device,partial,same,120) == FVM_INVALID_ARGUMENT);
    fvm_graphics_device_destroy(device);
    fvm_graphics_device_destroy(other);
    fvm_graphics_atf_image_destroy(jobs[0].image);
    fvm_graphics_atf_image_destroy(jobs[1].image);
    fvm_graphics_atf_image_destroy(NULL);
    return 1;
}


/* EN: Publish independently encoded middle and tail ranges for every cube
 * face. Check exact scratch capacity, dimension/count/encoding rejection,
 * and preserve separately written head and tail bytes.
 * RU: Публикация независимо кодированных средних и хвостовых диапазонов
 * всех граней; точный лимит, отказ размеров/числа/кодировки, неизменность
 * отдельно записанных начальных и конечных уровней. */
static int detached_range(void)
{
    static const unsigned char red[8] = {0,248,0,0,0,0,0,0};
    static const unsigned char green[8] = {224,7,0,0,0,0,0,0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle cube, wrong, short_chain, two_d;
    FVM_GraphicsAtfImage *image = NULL, *tail_image = NULL;
    Wire w;
    unsigned char head[64], mid[16], tail[4];
    unsigned int face, p;
    begin_atf(&w,0x83,1,1,1);
    for (face = 0; face < 6U; ++face)
    {
        append(&w,red,sizeof(red));
        append(&w,NULL,0);
        append(&w,NULL,0);
    }
    finish_atf(&w);
    CHECK(fvm_graphics_atf_image_decode(w.data,w.size,96,&image) == FVM_OK);
    begin_atf(&w,0x83,1,1,2);
    for (face = 0; face < 6U; ++face)
    {
        append(&w,red,sizeof(red));
        append(&w,NULL,0);
        append(&w,NULL,0);
        append(&w,green,sizeof(green));
        append(&w,NULL,0);
        append(&w,NULL,0);
    }
    finish_atf(&w);
    CHECK(fvm_graphics_atf_image_decode(w.data,w.size,120,&tail_image) == FVM_OK);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,4,4,6,3,&cube) == FVM_OK);
    CHECK(fvm_graphics_texture_create_encoded(device,4,4,6,3,FVM_GRAPHICS_TEXTURE_DXT5,&wrong) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,4,4,6,2,&short_chain) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,4,4,1,3,&two_d) == FVM_OK);
    for (face = 0; face < 6U; ++face)
    {
        memset(head,10+face,sizeof(head));
        memset(tail,80+face,sizeof(tail));
        CHECK(fvm_graphics_texture_upload(device,cube,face,0,head,sizeof(head)) == FVM_OK);
        CHECK(fvm_graphics_texture_upload(device,cube,face,2,tail,sizeof(tail)) == FVM_OK);
    }
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,0,image,504) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,2,image,504) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,~0U,image,504) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,wrong,1,image,504) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,two_d,1,image,504) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,short_chain,1,tail_image,504) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,1,image,503) == FVM_OUT_OF_MEMORY);
    CHECK(fvm_graphics_texture_read(device,cube,5,1,mid,sizeof(mid)) == FVM_OK &&
        equal(mid,0,0,0,0));
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,1,image,504) == FVM_OK);
    for (face = 0; face < 6U; ++face)
    {
        CHECK(fvm_graphics_texture_read(device,cube,face,0,head,sizeof(head)) == FVM_OK);
        for (p = 0; p < sizeof(head); ++p)
        {
            CHECK(head[p] == 10+face);
        }
        CHECK(fvm_graphics_texture_read(device,cube,face,1,mid,sizeof(mid)) == FVM_OK);
        for (p = 0; p < sizeof(mid); p += 4U)
        {
            CHECK(equal(mid+p,255,0,0,255));
        }
        CHECK(fvm_graphics_texture_read(device,cube,face,2,tail,sizeof(tail)) == FVM_OK &&
            equal(tail,80+face,80+face,80+face,80+face));
    }
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,1,tail_image,504) == FVM_OK);
    for (face = 0; face < 6U; ++face)
    {
        CHECK(fvm_graphics_texture_read(device,cube,face,2,tail,sizeof(tail)) == FVM_OK &&
            equal(tail,0,255,0,255));
        CHECK(fvm_graphics_texture_read(device,cube,face,0,head,sizeof(head)) == FVM_OK &&
            equal(head,10+face,10+face,10+face,10+face));
    }
    CHECK(fvm_graphics_device_lose(device) == FVM_OK);
    CHECK(fvm_graphics_texture_upload_atf_image_at(device,cube,1,image,504) == FVM_INVALID_ARGUMENT);
    fvm_graphics_device_destroy(device);
    fvm_graphics_atf_image_destroy(image);
    fvm_graphics_atf_image_destroy(tail_image);
    return 1;
}


/* EN: Exercise all codec dispatch paths in detached mode; compare against
 * independent expected RGBA (not against the direct upload implementation).
 * RU: Все декодеры в независимом режиме; сравнить с отдельным эталонным
 * RGBA, а не с реализацией синхронного upload. */
static int detached_codecs(void)
{
    static const unsigned char dxt1[8] = {0,248,0,0,0,0,0,0};
    static const unsigned char dxt5[16] = {137,0,0,0,0,0,0,0,0,248,0,0,0,0,0,0};
    static const unsigned char etc1[8] = {0,255,0,0,0,0,0,0};
    static const unsigned char pvrtc[32] = {0,0,0,0,0,252,0,252,0,0,0,0,0,252,0,252,
        0,0,0,0,0,252,0,252,0,0,0,0,0,252,0,252};
    static const unsigned char etc2[16] = {137,0,0,0,0,0,0,0,255,0,0,0,0,0,0,0};
    static const unsigned char expected[5][4] = {
        {255,0,0,255},{255,0,0,137},{2,255,2,255},{255,0,0,255},{255,2,2,137}
    };
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle texture;
    FVM_GraphicsAtfImage *image, *prior;
    Wire w;
    unsigned char pixels[4];
    unsigned int mode;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&device) == FVM_OK);
    CHECK(fvm_graphics_texture_create(device,1,1,1,1,&texture) == FVM_OK);
    for (mode = 0; mode < 5U; ++mode)
    {
        if (mode == 4U)
        {
            begin_extended(&w,3,0,5,0,0,1);
            etc2_only(&w,etc2,sizeof(etc2));
            length32(w.data+8,w.size-12);
        }
        else
        {
            begin_atf(&w,mode == 1U ? 5U : 3U,0,0,1);
            append(&w,mode == 1U ? dxt5 : dxt1,mode == 0U ? 8U : mode == 1U ? 16U : 0U);
            append(&w,pvrtc,mode == 3U ? sizeof(pvrtc) : 0U);
            append(&w,etc1,mode == 2U ? sizeof(etc1) : 0U);
            finish_atf(&w);
        }
        image = NULL;
        CHECK(fvm_graphics_atf_image_decode(w.data,w.size,4,&image) == FVM_OK);
        CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,0) == FVM_OK);
        CHECK(fvm_graphics_texture_read(device,texture,0,0,pixels,sizeof(pixels)) == FVM_OK &&
            !memcmp(pixels,expected[mode],sizeof(pixels)));
        fvm_graphics_atf_image_destroy(image);
    }
    /* Framing-valid ETC1 color failure in late mip cannot replace image.
     * Ошибка цвета ETC1 позднего mip не может заменить изображение. */
    image = NULL;
    CHECK(fvm_graphics_atf_image_decode(w.data,w.size,4,&image) == FVM_OK);
    prior = image;
    begin_atf(&w,3,1,1,2);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,etc1,8);
    append(&w,NULL,0);
    append(&w,NULL,0);
    append(&w,etc1,8);
    w.data[w.size-8] = 4;
    w.data[w.size-5] = 2;
    finish_atf(&w);
    CHECK(fvm_graphics_atf_image_decode(w.data,w.size,20,&image) == FVM_INVALID_ARGUMENT &&
        image == prior);
    CHECK(fvm_graphics_texture_upload_atf_image(device,texture,image,0) == FVM_OK);
    fvm_graphics_atf_image_destroy(image);
    fvm_graphics_device_destroy(device);
    return 1;
}
