/* Copyright (c) 2026 bhgv
 * EN: Display an isolated MovieClip from immutable painter commands at a debugger stop.
 * RU: Показывать отдельный MovieClip из неизменяемой записи рисования при остановке.
 */
#include "player_debug_scene.hpp"
#include "../native_call_guard.hpp"
#include "flashvm/stage.h"
#include <cstdio>


/* EN: Start without a recording or selection. / RU: Начать без записи и выделения. */
FVM_PlayerDebugScene::FVM_PlayerDebugScene()
    : raster_(0), isolated_(0), focus_(0), selected_(0), stage_(), box_(), background_()
{
    stage_.xx = stage_.yy = 1;
}


/* EN: Release the recording without VM access. / RU: Освободить запись без обращения к VM. */
FVM_PlayerDebugScene::~FVM_PlayerDebugScene()
{
    fvm_movie_raster_destroy(raster_);
    fvm_movie_raster_destroy(isolated_);
}


/* EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_DebugSceneBox FVM_PlayerDebugScene::measure(const PairedMovieView &guest, unsigned long id)
{
    FVM_DebugSceneBox box = {};
    const FVM_MovieRaster *view = focus_ ? isolated_ : raster_;
    if (!view || !id)
    {
        return box;
    }
    const FVM_RasterColor clear = {0, 0, 0, 0};
    FVM_RasterSurface surface = guest.surface;
    probe_.resize(surface.height * surface.stride);
    surface.pixels = probe_.begin();
    if (fvm_movie_raster_draw_clip(view, id, 0, 0, &surface, clear) != FVM_OK)
    {
        return box;
    }
    unsigned left = surface.width, top = surface.height, right = 0, bottom = 0;
    for (unsigned y = 0; y < surface.height; ++y)
    {
        const unsigned char *pixel = surface.pixels + y * surface.stride;
        for (unsigned x = 0; x < surface.width; ++x, pixel += 4)
        {
            if (pixel[3])
            {
                if (x < left)
                {
                    left = x;
                }
                if (x >= right)
                {
                    right = x + 1;
                }
                if (y < top)
                {
                    top = y;
                }
                bottom = y + 1;
            }
        }
    }
    if (right > left && bottom > top)
    {
        box.x = (int)left;
        box.y = (int)top;
        box.width = right - left;
        box.height = bottom - top;
    }
    return box;
}


/* EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_Result FVM_PlayerDebugScene::draw(PairedMovieView &guest)
{
    box_ = measure(guest, selected_);
    FVM_MovieRaster *view = focus_ ? isolated_ : raster_;
    if (!view)
    {
        return FVM_OK;
    }
    FVM_RasterSurface &surface = guest.surface;
    guest.pixels.resize(surface.height * surface.stride);
    surface.pixels = guest.pixels.begin();
    return fvm_movie_raster_draw(view, &surface);
}


/* [GC:] EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_Result FVM_PlayerDebugScene::isolate(PairedMovieView &guest, unsigned long id)
{
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    FVM_Affine stage = identity;
    FVM_MovieRaster *next = 0;
    if (id)
    {
        FVM_NativeCallGuard guard(guest.context);
        FVM_Object *clip = tree_.resolve(guest.context, guest.root, id);
        if (!clip)
        {
            return FVM_NOT_FOUND;
        }
        const FVM_Result result = fvm_movie_raster_capture_focus(guest.context, clip, &guest.viewport,
            guest.surface.width, guest.surface.height, background_, stage, &next);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_movie_raster_destroy(isolated_);
    isolated_ = next;
    stage_ = stage;
    return FVM_OK;
}


/* [GC:] EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_Result FVM_PlayerDebugScene::capture(PairedMovieView &guest, bool deferred, bool track_motion)
{
    const FVM_RasterColor white = {255, 255, 255, 255};
    background_ = white;
    const FVM_Result background = fvm_stage_get_background(guest.context, &background_);
    if (background != FVM_OK && background != FVM_NOT_FOUND)
    {
        return background;
    }
    FVM_MovieRaster *next = 0;
    const bool track = track_motion && !focus_ && !selected_;
    const FVM_Result result = guest.capture_debug(background_, &next, track);
    if (result != FVM_OK && result != FVM_UNSUPPORTED)
    {
        return result;
    }
    fvm_movie_raster_destroy(raster_);
    raster_ = next;
    stopped(guest, false);
    if (focus_)
    {
        const FVM_Result focused = isolate(guest, focus_);
        if (focused != FVM_OK)
        {
            return focused;
        }
    }
    if (raster_ || isolated_)
    {
        return deferred ? FVM_OK : draw(guest);
    }
    const FVM_Result fallback = guest.render();
    guest.moving = false;
    return fallback;
}


/* [GC:] EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
bool FVM_PlayerDebugScene::stopped(PairedMovieView &guest, bool include_scripts)
{
    tree_.capture(guest.context, guest.root, focus_, include_scripts);
    const bool lost_focus = focus_ && !tree_.contains(focus_);
    if (lost_focus)
    {
        focus_ = 0;
        isolate(guest, 0);
        tree_.capture(guest.context, guest.root, focus_, include_scripts);
    }
    if (!tree_.contains(selected_))
    {
        selected_ = 0;
        const FVM_DebugSceneBox empty = {};
        box_ = empty;
    }
    return lost_focus;
}


/* EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_Result FVM_PlayerDebugScene::apply(PairedMovieView &guest, const FVM_DebugSceneInput &input)
{
    unsigned long id = input.id;
    if (input.kind == FVM_DEBUG_SCENE_PICK)
    {
        id = tree_.pick(focus_ ? isolated_ : raster_, focus_, input.x, input.y);
    }
    if (id && !tree_.contains(id))
    {
        return FVM_NOT_FOUND;
    }
    if (input.kind == FVM_DEBUG_SCENE_SELECT)
    {
        selected_ = id;
        box_ = measure(guest, id);
        return FVM_OK;
    }
    if (id != focus_)
    {
        const FVM_Result result = isolate(guest, id);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    selected_ = id;
    focus_ = id;
    stopped(guest);
    return draw(guest);
}


/* EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
void FVM_PlayerDebugScene::encode(fvm_detail::vector<char> &bytes) const
{
    fvm_detail::vector<char> rows;
    tree_.encode(rows);
    char header[160];
    const int size = std::sprintf(header, "%lu\t%lu\t%d\t%d\t%u\t%u\t",
        focus_, selected_, box_.x, box_.y, box_.width, box_.height);
    bytes.clear();
    for (int i = 0; i < size; ++i)
    {
        bytes.push_back(header[i]);
    }
    for (size_t i = 0; i < rows.size(); ++i)
    {
        bytes.push_back(rows[i]);
    }
}
