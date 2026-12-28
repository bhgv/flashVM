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

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
namespace avm2_stage_frame_test
{


/* EN: Attach a real native stream with a deterministic one-pixel green frame.
 * RU: Привязать нативный поток с детерминированным зелёным кадром в 1 пиксель. */
inline bool video_layer(FVM_Context *context)
{
    FVM_Object *connection = 0;
    FVM_Object *stream = 0;
    FVM_Value argument, result;
    fvm_value_undefined(&argument);
    argument.type = FVM_VALUE_NULL;
    if (fvm_stage_video_configure(context, 1) != FVM_OK ||
        fvm_construct(context, "NetConnection", 0, 0, &connection) != FVM_OK ||
        fvm_object_call(context, connection, "connect", 1, &argument, &result) != FVM_OK)
    {
        return false;
    }
    argument.type = FVM_VALUE_OBJECT;
    argument.object = connection;
    const FVM_StageVideoPlacement position = {0, 0, 3, 3, 0};
    if (fvm_construct(context, "NetStream", 1, &argument, &stream) != FVM_OK ||
        fvm_stage_video_attach(context, 0, stream) != FVM_OK ||
        fvm_stage_video_place(context, 0, &position) != FVM_OK)
    {
        return false;
    }
    FVM_NetStreamState *native = fvm_net::state(context, stream);
    if (!native)
    {
        return false;
    }
    native->media.width = 1;
    native->media.height = 1;
    const unsigned char green[] = {0, 255, 0, 255};
    native->media.pixels.resize(sizeof(green));
    std::memcpy(native->media.pixels.begin(), green, sizeof(green));
    fvm_stage_video_present(context, *native);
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
    if (fvm_stage_set_background(context, background) != FVM_OK ||
        fvm_stage_render_frame(context, root, &target, &invalid, ignored) != FVM_INVALID_ARGUMENT ||
        std::memcmp(actual, expected, sizeof(actual)))
    {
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
    return fvm_stage_render_frame(context, root, &target, &view, ignored) == FVM_OK &&
        !std::memcmp(actual, expected, sizeof(actual));
}
}
#endif

#endif
