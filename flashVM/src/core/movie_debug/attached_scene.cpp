/* Copyright (c) 2026 bhgv
 * EN: Adapt the same MovieClip display and hit testing to the attached playback owner.
 * RU: Использовать общий вид и выбор MovieClip у владельца подключённого плеера.
 */
#include "attached_scene.h"
#include "player_debug_scene.hpp"
#include "flashvm/swf.h"
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <zlib.h>


/* EN: Own only native copies; the playback owner controls the VM lifetime.
 * RU: Владеть только нативными копиями. Время жизни VM определяет плеер. */
struct FVM_AttachedScene
{
    FVM_PlayerDebugScene scene; /* Detached paint and copied topology. */
    PairedMovieView view;       /* Borrowed VM, owned viewport and pixels. */
    bool dirty;                /* Captured paint waits for a reader. */
    unsigned long revision;    /* Last change to the bitmap. */
    fvm_detail::vector<unsigned char> packed; /* Compressed snapshot for the last requested bitmap. */
    unsigned long packed_revision; /* Bitmap revision copied to packed. */
    unsigned long ack;         /* Last successful scene command. */
};

namespace
{
const double view_limit = 512.0; /* Longest side of a copied stage in pixels. */


/* EN: Make a bounded stage without changing the root's transforms.
 * RU: Создать ограниченный вид сцены без изменения преобразований корня. */
FVM_AttachedScene *ensure(FVM_AttachedScene **slot, FVM_Context *context, FVM_Object *root)
{
    if (*slot)
    {
        return *slot;
    }
    FVM_SWFStageBounds bounds;
    bounds.struct_size = sizeof(bounds);
    if (!root || fvm_swf_stage_bounds(context, &bounds) != FVM_OK)
    {
        return 0;
    }
    const double width = ((double)bounds.x_max - bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL;
    const double height = ((double)bounds.y_max - bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL;
    if (width <= 0 || height <= 0)
    {
        return 0;
    }
    FVM_AttachedScene *state = new (std::nothrow) FVM_AttachedScene();
    if (state)
    {
        PairedMovieView &view = state->view;
        const double longest = width > height ? width : height;
        const double scale = longest > view_limit ? view_limit / longest : 1;
        view.context = context;
        view.root = root;
        view.surface.width = (unsigned)std::ceil(width * scale);
        view.surface.height = (unsigned)std::ceil(height * scale);
        view.surface.stride = view.surface.width * 4U;
        view.viewport.xx = scale;
        view.viewport.yy = scale;
        view.viewport.x0 = (0.0 - bounds.x_min) * scale / FVM_SWF_TWIPS_PER_PIXEL;
        view.viewport.y0 = (0.0 - bounds.y_min) * scale / FVM_SWF_TWIPS_PER_PIXEL;
        *slot = state;
    }
    return state;
}


/* EN: Consume one bounded unsigned number without reading past the command.
 * RU: Разобрать ограниченное неотрицательное число в пределах команды. */
bool number(const char *&bytes, size_t &size, unsigned long &out)
{
    out = 0;
    size_t i = 0;
    while (i < size && bytes[i] >= '0' && bytes[i] <= '9')
    {
        const unsigned int digit = bytes[i] - '0';
        if (out > (UINT_MAX - digit) / 10U)
        {
            return false;
        }
        out = out * 10U + digit;
        ++i;
    }
    bytes += i;
    size -= i;
    return i != 0;
}
}


/* EN/RU: See attached_scene.h. / См. attached_scene.h. */
extern "C" void fvm_attached_scene_clear(FVM_AttachedScene **slot)
{
    delete *slot;
    *slot = 0;
}


/* EN/RU: See attached_scene.h. / См. attached_scene.h. */
extern "C" int fvm_attached_scene_capture(FVM_AttachedScene **slot, FVM_Context *context, FVM_Object *root)
{
    try
    {
        FVM_AttachedScene *state = ensure(slot, context, root);
        if (state && state->scene.capture(state->view, true) == FVM_OK)
        {
            state->dirty = true;
            return 1;
        }
    }
    catch (const std::bad_alloc &)
    {
        fvm_attached_scene_clear(slot);
    }
    return 0;
}


/* EN/RU: See attached_scene.h. / См. attached_scene.h. */
extern "C" void fvm_attached_scene_stop(FVM_AttachedScene **slot, FVM_Context *context, FVM_Object *root)
{
    try
    {
        FVM_AttachedScene *state = ensure(slot, context, root);
        if (state && state->scene.stopped(state->view))
        {
            state->dirty = true;
        }
    }
    catch (const std::bad_alloc &)
    {
        fvm_attached_scene_clear(slot);
    }
}


/* EN/RU: See attached_scene.h. / См. attached_scene.h. */
extern "C" int fvm_attached_scene_command(FVM_AttachedScene *state, const char *bytes, size_t size, int stopped)
{
    FVM_DebugSceneInput input = {};
    unsigned long kind = 0, first = 0, second = 0;
    if (!state || !number(bytes, size, kind) || kind > 2 || !size || *bytes++ != ' ')
    {
        return 0;
    }
    --size;
    if (!number(bytes, size, first))
    {
        return 0;
    }
    input.kind = static_cast<FVM_DebugSceneCommand>(kind);
    if (input.kind == FVM_DEBUG_SCENE_PICK)
    {
        if (!stopped || !size || *bytes++ != ' ')
        {
            return 0;
        }
        --size;
        if (!number(bytes, size, second) || first >= state->view.surface.width || second >= state->view.surface.height)
        {
            return 0;
        }
        input.x = (int)first;
        input.y = (int)second;
    }
    else
    {
        input.id = first;
    }
    try
    {
        if (size || state->scene.apply(state->view, input) != FVM_OK)
        {
            return 0;
        }
        if (input.kind != FVM_DEBUG_SCENE_SELECT)
        {
            state->dirty = false;
            ++state->revision;
        }
        ++state->ack;
        return 1;
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}


/* EN/RU: See attached_scene.h. / См. attached_scene.h. */
extern "C" int fvm_attached_scene_snapshot(FVM_AttachedScene *state, unsigned long epoch, unsigned long stop,
    unsigned char **out, size_t *length)
{
    try
    {
        fvm_detail::vector<char> rows;
        if (state)
        {
            if (state->dirty)
            {
                if (state->scene.draw(state->view) != FVM_OK)
                {
                    return 0;
                }
                state->dirty = false;
                ++state->revision;
            }
            state->scene.encode(rows);
        }
        const bool painted = state && state->revision && !state->view.pixels.empty();
        if (painted && state->packed_revision != state->revision)
        {
            uLongf capacity = compressBound(state->view.pixels.size());
            state->packed.resize(capacity);
            if (compress2(state->packed.begin(), &capacity, state->view.pixels.begin(),
                    state->view.pixels.size(), Z_BEST_SPEED) != Z_OK)
            {
                return 0;
            }
            state->packed.resize(capacity);
            state->packed_revision = state->revision;
        }
        const size_t pixels = painted ? state->packed.size() : 0;
        char header[170];
        const size_t size = (size_t)std::sprintf(header, "%lu %lu %lu %lu %u %u %lu %lu\n", epoch, stop,
            state ? state->ack : 0, state ? state->revision : 0,
            painted ? state->view.surface.width : 0, painted ? state->view.surface.height : 0,
            (unsigned long)rows.size(), (unsigned long)pixels);
        *length = size + rows.size() + pixels;
        *out = static_cast<unsigned char *>(std::malloc(*length));
        if (!*out)
        {
            return 0;
        }
        std::memcpy(*out, header, size);
        if (!rows.empty())
        {
            std::memcpy(*out + size, rows.begin(), rows.size());
        }
        if (pixels)
        {
            std::memcpy(*out + size + rows.size(), state->packed.begin(), pixels);
        }
        return 1;
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}
