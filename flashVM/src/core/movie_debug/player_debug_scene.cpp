/* Copyright (c) 2026 bhgv
 * EN: Display an isolated MovieClip from immutable painter commands at a debugger stop.
 * RU: Показывать отдельный MovieClip из неизменяемой записи рисования при остановке.
 */
#include "player_debug_scene.hpp"
#include "flashvm/stage.h"
#include <cstdio>


/* EN: Start without a recording or selection. / RU: Начать без записи и выделения. */
FVM_PlayerDebugScene::FVM_PlayerDebugScene()
    : raster_(0), focus_(0), selected_(0), dx_(0), dy_(0), box_(), background_()
{
}


/* EN: Release the recording without VM access. / RU: Освободить запись без обращения к VM. */
FVM_PlayerDebugScene::~FVM_PlayerDebugScene()
{
    fvm_movie_raster_destroy(raster_);
}


/* EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_DebugSceneBox FVM_PlayerDebugScene::measure(const PairedMovieView &guest, unsigned long id)
{
    FVM_DebugSceneBox box = {};
    if (!raster_ || !id)
    {
        return box;
    }
    const FVM_RasterColor clear = {0, 0, 0, 0};
    FVM_RasterSurface surface = guest.surface;
    probe_.resize(surface.height * surface.stride);
    surface.pixels = probe_.begin();
    if (fvm_movie_raster_draw_clip(raster_, id, 0, 0, &surface, clear) != FVM_OK)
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
    dx_ = 0;
    dy_ = 0;
    box_ = measure(guest, selected_);
    if (!raster_)
    {
        return FVM_OK;
    }
    FVM_RasterSurface &surface = guest.surface;
    guest.pixels.resize(surface.height * surface.stride);
    surface.pixels = guest.pixels.begin();
    if (!focus_)
    {
        return fvm_movie_raster_draw(raster_, &surface);
    }
    const FVM_DebugSceneBox region = focus_ == selected_ ? box_ : measure(guest, focus_);
    if (region.width && region.height)
    {
        dx_ = (int)(surface.width - region.width) / 2 - region.x;
        dy_ = (int)(surface.height - region.height) / 2 - region.y;
    }
    const FVM_Result result = fvm_movie_raster_draw_clip(raster_, focus_, dx_, dy_, &surface, background_);
    if (result == FVM_NOT_FOUND)
    {
        for (size_t i = 0; i < guest.pixels.size(); i += 4)
        {
            guest.pixels[i] = background_.r;
            guest.pixels[i + 1] = background_.g;
            guest.pixels[i + 2] = background_.b;
            guest.pixels[i + 3] = background_.a;
        }
        return FVM_OK;
    }
    return result;
}


/* [GC:] EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
FVM_Result FVM_PlayerDebugScene::capture(PairedMovieView &guest, bool deferred)
{
    const FVM_RasterColor white = {255, 255, 255, 255};
    background_ = white;
    const FVM_Result background = fvm_stage_get_background(guest.context, &background_);
    if (background != FVM_OK && background != FVM_NOT_FOUND)
    {
        return background;
    }
    FVM_MovieRaster *next = 0;
    const FVM_Result result = fvm_movie_raster_capture_debug(guest.context, guest.root, &guest.viewport,
        guest.surface.width, guest.surface.height, background_, &next);
    if (result != FVM_OK && result != FVM_UNSUPPORTED)
    {
        return result;
    }
    fvm_movie_raster_destroy(raster_);
    raster_ = next;
    stopped(guest, false);
    if (raster_)
    {
        return deferred ? FVM_OK : draw(guest);
    }
    return guest.render();
}


/* [GC:] EN/RU: See player_debug_scene.hpp. / См. player_debug_scene.hpp. */
bool FVM_PlayerDebugScene::stopped(PairedMovieView &guest, bool include_scripts)
{
    tree_.capture(guest.context, guest.root, focus_, include_scripts);
    const bool lost_focus = focus_ && !tree_.contains(focus_);
    if (lost_focus)
    {
        focus_ = 0;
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
        id = tree_.pick(raster_, focus_, (int)stage_x(input.x), (int)stage_y(input.y));
    }
    if (id && !tree_.contains(id))
    {
        return FVM_NOT_FOUND;
    }
    selected_ = id;
    if (input.kind == FVM_DEBUG_SCENE_SELECT)
    {
        box_ = measure(guest, id);
        return FVM_OK;
    }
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
        focus_, selected_, box_.x + dx_, box_.y + dy_, box_.width, box_.height);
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
