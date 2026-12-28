/* Copyright (c) 2026 bhgv
 * EN: Native video and real AS3 HUD frame oracle for available CPU 2D backends.
 * RU: Пиксельный эталон нативного видео и AS3 HUD для CPU-бэкендов 2D.
 */
#ifndef FVM_TEST_AVM2_STAGE_FRAME_FIXTURE_HPP
#define FVM_TEST_AVM2_STAGE_FRAME_FIXTURE_HPP
#include "flashvm/stage.h"
#include "flashvm/stage_video.h"
#include "flashvm/path.h"
#include "../src/standard/connection/net_stream.hpp"
#include <cstring>
#include <cstdio>

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace avm2_stage_frame_test
{


/* EN: Report the failing stage of the integrated test.
 * RU: Указать отказавший шаг комплексного теста. */
inline bool checked(FVM_Result result, const char *operation)
{
    if (result != FVM_OK)
    {
        std::fprintf(stderr, "stage frame %s: result=%d\n", operation, result);
        return false;
    }
    return true;
}


/* EN: Attach a real native stream with a deterministic one-pixel green frame.
 * RU: Привязать нативный поток с детерминированным зелёным кадром в 1 пиксель. */
inline bool video_layer(FVM_Context *context)
{
    FVM_Object *connection = 0;
    FVM_Object *stream = 0;
    FVM_Value argument, result;
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_NULL;
    if (!checked(fvm_stage_video_configure(context, 1), "configure video") ||
        !checked(fvm_construct(context, "NetConnection", 0, 0, &connection), "construct connection") ||
        !checked(fvm_object_call(context, connection, "connect", 1, &argument, &result), "connect local"))
    {
        return false;
    }
    argument.type = FVM_VALUE_OBJECT;
    argument.object = connection;
    const FVM_StageVideoPlacement position = {0, 0, 3, 3, 0};
    if (!checked(fvm_construct(context, "NetStream", 1, &argument, &stream), "construct stream") ||
        !checked(fvm_stage_video_attach(context, 0, stream), "attach video") ||
        !checked(fvm_stage_video_place(context, 0, &position), "place video"))
    {
        return false;
    }
    FVM_NetStreamState *native = fvm_net::state(context, stream);
    if (!native)
    {
        std::fprintf(stderr, "stage frame video native state absent\n");
        return false;
    }
    native->media.width = 1;
    native->media.height = 1;
    const unsigned char green[] = {0, 255, 0, 255};
    native->media.pixels.resize(sizeof(green));
    std::memcpy(native->media.pixels.begin(), green, sizeof(green));
    fvm_stage_video_present(context, *native);
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    if (!checked(fvm_stage_video_info(context, 0, &info), "video snapshot info"))
    {
        return false;
    }
    return true;
}


/* EN: Render an actual AS3 HUD over two Stage3D fronts and native video;
 * resize the host, verify the full exact image and padding. No window/decoder.
 * RU: Нарисовать AS3 HUD над двумя Stage3D front и нативным видео; сменить
 * размер растра хоста, сверить весь кадр и padding. Без окна/декодера. */
inline bool full_frame(FVM_Context *context, FVM_Object *root, unsigned int scale, bool alpha)
{
    const FVM_RasterColor background = {5, 7, 9, 255};
    const FVM_RasterColor ignored = {91, 91, 91, 255};
    const FVM_Affine view = {static_cast<double>(scale), 0, 0, static_cast<double>(scale), 0, 0};
    FVM_Affine invalid = view;
    invalid.xx = 0;
    unsigned char actual[216], expected[216];
    FVM_RasterSurface target = {actual, 4U * scale, 3U * scale, 16U * scale + 4U};
    std::memset(actual, 97, sizeof(actual));
    std::memcpy(expected, actual, sizeof(actual));
    if (!checked(fvm_stage_set_background(context, background), "set background"))
    {
        return false;
    }
    const FVM_Result invalid_status = fvm_stage_render_frame(context, root, &target, &invalid, ignored);
    if (invalid_status != FVM_INVALID_ARGUMENT || std::memcmp(actual, expected, sizeof(actual)))
    {
        std::fprintf(stderr, "stage frame invalid preflight: result=%d\n", invalid_status);
        return false;
    }
    for (unsigned int y = 0; y < target.height; ++y)
    {
        for (unsigned int x = 0; x < target.width; ++x)
        {
            const unsigned int u = x / scale, v = y / scale;
            unsigned char *p = expected + y * target.stride + x * 4U;
            p[0] = u == 3 ? 5 : 0;
            p[1] = u == 3 ? 7 : 255;
            p[2] = u == 3 ? 9 : 0;
            p[3] = 255;
            if (v < 2 && u < 2)
            {
                p[1] = 0;
                p[2] = 255;
            }
            if (v < 2 && u > 0 && u < 3)
            {
                p[0] = alpha ? 128 : 255;
                p[1] = alpha && u == 2 ? 127 : 0;
                p[2] = alpha && u == 1 ? 127 : 0;
            }
            if (u == 1 && v == 1)
            {
                p[0] = 255;
                p[1] = 255;
                p[2] = 0;
            }
        }
    }
    if (!checked(fvm_stage_render_frame(context, root, &target, &view, ignored), "render frame"))
    {
        return false;
    }
    for (unsigned int y = 0; y < target.height; ++y)
    {
        for (size_t byte = 0; byte < target.stride; ++byte)
        {
            const size_t offset = y * target.stride + byte;
            if (actual[offset] != expected[offset])
            {
                std::fprintf(stderr, "stage frame scale=%u alpha=%d row=%u byte=%lu got=%u expected=%u\n",
                    scale, alpha ? 1 : 0, y, static_cast<unsigned long>(byte),
                    static_cast<unsigned int>(actual[offset]), static_cast<unsigned int>(expected[offset]));
                /* EN: Print all RGBA samples in the failed viewport.
                 * RU: Вывести все RGBA-пиксели отказавшего viewport. */
                for (unsigned int row = 0; row < target.height; ++row)
                {
                    for (unsigned int col = 0; col < target.width; ++col)
                    {
                        const unsigned char *p = actual + row * target.stride + col * 4U;
                        std::fprintf(stderr, " (%u,%u,%u,%u)", unsigned(p[0]), unsigned(p[1]), unsigned(p[2]), unsigned(p[3]));
                    }
                    std::fprintf(stderr, "\n");
                }
                return false;
            }
        }
    }
    return true;
}
}
#endif

#endif
