/* Copyright (c) 2026 bhgv
 * EN: Copy a live clip hierarchy without script calls and pick it from a frozen raster.
 * RU: Снять иерархию клипов без скриптов и выбрать клип по неизменяемому растру.
 */
#include "debug_clip_tree.hpp"
#include "../runtime.hpp"
#include "../source_origin.hpp"
#include "../native_call_guard.hpp"
#include "../../standard/movieclip_storage.hpp"
#include "../../standard/movieclip_levels.hpp"
#include "flashvm/movieclip.h"
#include <climits>
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace fvm_movieclip_storage;

const size_t clip_limit = 2048U; /* Maximum copied rows for an editor snapshot. */
const size_t value_limit = 256U; /* Maximum copied UTF-8 bytes in a row label. */


/* EN: Classify a live instance independently of its current public depth.
 * RU: Определить происхождение экземпляра независимо от его текущей глубины. */
const char *origin(FVM_Context *context, FVM_Object *clip, FVM_Object *data, unsigned long parent)
{
    if (!parent)
    {
        return "Stage";
    }
    if (clip->movieclip_duplicate)
    {
        return "Duplicated";
    }
    FVM_MovieClipContentInfo content;
    content.struct_size = sizeof(content);
    if (fvm_movieclip_get_content_info(context, clip, &content) == FVM_OK && content.format == FVM_MOVIECLIP_CONTENT_SWF)
    {
        return "Loaded";
    }
    if (data->properties.find("scene_symbol") != data->properties.end())
    {
        return "Authored";
    }
    return data->properties.find("linkage") == data->properties.end() ? "Created" : "Attached";
}


/* EN: Copy the earliest mapped action of the selected frame without running it.
 * RU: Скопировать первую привязанную команду выбранного кадра без выполнения. */
void source(FVM_Context *context, FVM_Object *data, FVM_DebugClipRow &row)
{
    FVM_Object *frames = 0;
    if (!row.frame || private_object(data, "frames", frames) != FVM_OK)
    {
        return;
    }
    const Slots::const_iterator frame = frames->indexed.find(row.frame);
    if (frame == frames->indexed.end() || frame->second.type != FVM_VALUE_OBJECT)
    {
        return;
    }
    FVM_Object *segments = 0;
    if (private_object(frame->second.object, "segments", segments) != FVM_OK)
    {
        return;
    }
    for (unsigned long i = 0; i < segments->indexed.size(); ++i)
    {
        const Slots::const_iterator code = segments->indexed.find(i);
        FVM_DebugSourcePosition position;
        if (code != segments->indexed.end() && fvm_debug_block_source(context, code->second, &position) == FVM_OK)
        {
            row.source_unit = position.module_id;
            row.source_line = position.line;
            row.path = fvm_detail::string(position.source, position.source_size);
            return;
        }
    }
}


/* EN: Sort native slots in painter order. / RU: Отсортировать индекс сцены по глубине. */
int compare_depth(const void *left, const void *right)
{
    const unsigned long a = *static_cast<const unsigned long *>(left);
    const unsigned long b = *static_cast<const unsigned long *>(right);
    return a < b ? -1 : a > b ? 1 : 0;
}


/* EN: Encode row text as counted UTF-8 without allowing row delimiters.
 * RU: Записать строку UTF-8 без разделителей строк и полей. */
void append_label(fvm_detail::vector<char> &bytes, const fvm_detail::string &text)
{
    size_t length = text.size() < value_limit ? text.size() : value_limit;
    while (length < text.size() && length && ((unsigned char)text[length] & 0xc0U) == 0x80U)
    {
        --length;
    }
    for (size_t i = 0; i < length; ++i)
    {
        const unsigned char ch = (unsigned char)text[i];
        bytes.push_back(ch < 32U ? ' ' : (char)ch);
    }
}
}


/* EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
unsigned long fvm_debug_clip_id(FVM_Context *context, FVM_Object *clip)
{
    FVM_Object *data = 0;
    if (!clip || clip->owner != context || fvm_movieclip_storage::state(clip, data) != FVM_OK ||
        data->properties.find("static_art") != data->properties.end() ||
        data->properties.find("button_probe") != data->properties.end())
    {
        return 0;
    }
    if (!clip->debug_clip_id && context->debug_clip_sequence < UINT_MAX)
    {
        clip->debug_clip_id = ++context->debug_clip_sequence;
    }
    return clip->debug_clip_id;
}


/* [GC:] EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
void FVM_DebugClipTree::capture(FVM_Context *context, FVM_Object *clip, unsigned long parent, unsigned int level)
{
    if (rows_.size() == clip_limit || level > FVM_MOVIECLIP_RENDER_MAX_DEPTH)
    {
        truncated_ = true;
        return;
    }
    const unsigned long id = fvm_debug_clip_id(context, clip);
    if (!id || contains(id))
    {
        return;
    }
    FVM_Object *data = clip->resource_result.object;
    FVM_DebugClipRow row;
    row.id = id;
    row.parent = parent;
    row.frame = 0;
    row.total = 0;
    row.depth = 0;
    row.source_unit = 0;
    row.source_line = 0;
    row.origin = origin(context, clip, data, parent);
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    if (fvm_movieclip_get_playback_info(context, clip, &playback) == FVM_OK)
    {
        row.frame = playback.frame;
        row.total = playback.total_frames;
    }
    FVM_Value value;
    if (field(clip, "_name", value) == FVM_OK && value.type == FVM_VALUE_STRING)
    {
        row.name = fvm_detail::string(value.string, fvm_string_size(value));
    }
    if (field(data, "depth", value) == FVM_OK && value.type == FVM_VALUE_NUMBER &&
        value.number >= FVM_MOVIECLIP_MIN_PUBLIC_DEPTH && value.number <= FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
    {
        row.depth = (long)value.number;
    }
    source(context, data, row);
    by_id_[id] = rows_.size();
    rows_.push_back(row);
    FVM_Object *children = 0;
    if (private_object(data, "children", children) != FVM_OK)
    {
        return;
    }
    fvm_detail::vector<unsigned long> order;
    for (Slots::const_iterator i = children->indexed.begin(); i != children->indexed.end(); ++i)
    {
        if (i->second.type == FVM_VALUE_OBJECT && fvm_debug_clip_id(context, i->second.object))
        {
            order.push_back(i->first);
        }
    }
    if (order.size() > 1)
    {
        std::qsort(order.begin(), order.size(), sizeof(unsigned long), compare_depth);
    }
    for (size_t i = 0; i < order.size() && !truncated_; ++i)
    {
        capture(context, children->indexed.find(order[i])->second.object, id, level + 1);
    }
}


/* [GC:] EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
void FVM_DebugClipTree::capture(FVM_Context *context, FVM_Object *root)
{
    rows_.clear();
    by_id_.clear();
    truncated_ = false;
    FVM_NativeCallGuard guard(context);
    capture(context, root, 0, 0);
    fvm_detail::vector<FVM_Object *> levels;
    fvm_movieclip_levels::snapshot(context, root, levels);
    for (size_t i = 0; i < levels.size() && !truncated_; ++i)
    {
        capture(context, levels[i], root->debug_clip_id, 1);
    }
}


/* EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
void FVM_DebugClipTree::encode(fvm_detail::vector<char> &bytes) const
{
    bytes.clear();
    bytes.push_back(truncated_ ? '1' : '0');
    for (size_t i = 0; i < rows_.size(); ++i)
    {
        const FVM_DebugClipRow &row = rows_[i];
        char prefix[160];
        const int length = std::sprintf(prefix, "\n%lu\t%lu\t%u\t%u\t%ld\t%lu\t%lu\t%s\t",
            row.id, row.parent, row.frame, row.total, row.depth, row.source_unit, row.source_line, row.origin);
        for (int j = 0; j < length; ++j)
        {
            bytes.push_back(prefix[j]);
        }
        append_label(bytes, row.name);
        bytes.push_back('\t');
        append_label(bytes, row.path);
    }
}


/* EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
bool FVM_DebugClipTree::contains(unsigned long id) const
{
    return by_id_.find(id) != by_id_.end();
}


/* EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
unsigned long FVM_DebugClipTree::pick(const FVM_MovieRaster *raster, unsigned long focus, int x, int y) const
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    unsigned char rgba[4];
    FVM_RasterSurface point = {rgba, 1, 1, 4};
    for (size_t i = rows_.size(); i > 0; --i)
    {
        const FVM_DebugClipRow &row = rows_[i - 1];
        unsigned long ancestor = row.id;
        while (focus && ancestor && ancestor != focus)
        {
            ancestor = rows_[by_id_.find(ancestor)->second].parent;
        }
        if (row.parent && (!focus || ancestor == focus) &&
            fvm_movie_raster_draw_clip(raster, row.id, -x, -y, &point, transparent) == FVM_OK && rgba[3])
        {
            return row.id;
        }
    }
    return focus;
}
