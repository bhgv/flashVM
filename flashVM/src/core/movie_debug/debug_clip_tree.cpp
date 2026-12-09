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
#include "../../standard/scene_constants.h"
#include "flashvm/movieclip.h"
#include <algorithm>
#include <climits>
#include <cstdio>

namespace
{
using namespace fvm_movieclip_storage;

const size_t clip_limit = 2048U; /* Maximum copied rows for an editor snapshot. */
const size_t value_limit = 256U; /* Maximum copied UTF-8 bytes in a row label. */


/* EN: Read private dictionary identity and linkage without an ActionScript getter.
 * RU: Прочитать ID ресурса и имя линковки без вызова геттера ActionScript. */
void definition(FVM_Object *data, FVM_DebugClipRow &row)
{
    const Properties::const_iterator linkage = data->properties.find("linkage");
    if (linkage != data->properties.end() && linkage->second.type == FVM_VALUE_STRING)
    {
        row.linkage = fvm_detail::string(linkage->second.string, fvm_string_size(linkage->second));
    }
    FVM_Object *symbol = 0;
    unsigned long id = 0;
    if (private_object(data, "scene_symbol", symbol) == FVM_OK &&
        integer_field(symbol, "id", FVM_SCENE_MAX_CHARACTER_ID, id) == FVM_OK)
    {
        row.character = id;
        FVM_Object *library = 0;
        FVM_Value owner;
        row.context_movie = private_object(data, "library", library) == FVM_OK &&
            field(library, "context_movie", owner) == FVM_OK && owner.type == FVM_VALUE_NUMBER && owner.number == 1;
    }
}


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


/* EN: Copy marked source from a retained action, or a label-only row.
 * RU: Скопировать исходник сохранённого действия либо строку только с меткой. */
void script(const FVM_Context *context, const FVM_Value *code, unsigned long frame,
    const fvm_detail::string &label, fvm_detail::vector<FVM_DebugClipScript> &out)
{
    FVM_DebugClipScript row;
    row.frame = frame;
    row.unit = 0;
    row.line = 0;
    row.label = label;
    FVM_DebugSourcePosition position;
    if (code && fvm_debug_block_source(context, *code, &position) == FVM_OK)
    {
        row.unit = position.module_id;
        row.line = position.line;
        row.path = fvm_detail::string(position.source, position.source_size);
    }
    else if (code || label.empty())
    {
        return;
    }
    out.push_back(row);
}


/* EN: Read mapped frames, labels and placement event handlers without executing them.
 * RU: Прочитать размеченные кадры, метки и обработчики размещения без их выполнения. */
bool scripts(const FVM_Context *context, FVM_Object *data, fvm_detail::vector<FVM_DebugClipScript> &out)
{
    const size_t limit = 256;
    FVM_Object *events = 0;
    if (private_object(data, "clip_actions", events) == FVM_OK)
    {
        for (Slots::const_iterator i = events->indexed.begin(); i != events->indexed.end() && out.size() < limit; ++i)
        {
            if (i->second.type != FVM_VALUE_OBJECT)
            {
                continue;
            }
            FVM_Object *record = i->second.object;
            FVM_Value mask;
            const Slots::const_iterator code = record->indexed.find(0);
            if (code != record->indexed.end() && field(record, "events", mask) == FVM_OK &&
                mask.type == FVM_VALUE_NUMBER && mask.number >= 1 && mask.number <= 16777215)
            {
                char name[40];
                std::sprintf(name, "Clip event 0x%lx", (unsigned long)mask.number);
                script(context, &code->second, 0, fvm_detail::string(name), out);
            }
        }
    }
    FVM_Object *frames = 0;
    if (private_object(data, "frames", frames) != FVM_OK)
    {
        return out.size() == limit;
    }
    /* Indexed slots use hash order. Sort frame IDs before applying the output budget. */
    fvm_detail::vector<unsigned long> order;
    for (Slots::const_iterator i = frames->indexed.begin(); i != frames->indexed.end(); ++i)
    {
        if (i->second.type == FVM_VALUE_OBJECT)
        {
            order.push_back(i->first);
        }
    }
    if (order.size() > 1)
    {
        std::sort(order.begin(), order.end());
    }
    for (size_t i = 0; i < order.size(); ++i)
    {
        if (out.size() == limit || i == 1024)
        {
            return true;
        }
        FVM_Object *record = frames->indexed.find(order[i])->second.object;
        FVM_Value name;
        fvm_detail::string label;
        if (field(record, "label", name) == FVM_OK && name.type == FVM_VALUE_STRING)
        {
            label = fvm_detail::string(name.string, fvm_string_size(name));
        }
        const size_t before = out.size();
        FVM_Object *segments = 0;
        if (private_object(record, "segments", segments) == FVM_OK)
        {
            for (unsigned long at = 0; at < segments->indexed.size(); ++at)
            {
                if (out.size() == limit)
                {
                    return true;
                }
                const Slots::const_iterator code = segments->indexed.find(at);
                if (code != segments->indexed.end())
                {
                    script(context, &code->second, order[i], label, out);
                }
            }
        }
        if (before == out.size())
        {
            script(context, 0, order[i], label, out);
        }
    }
    return out.size() == limit;
}


/* EN: Read raw occupied depths, including artwork excluded from the MovieClip tree.
 * RU: Прочитать занятые глубины, включая графику, которую дерево клипов пропускает. */
void display_depths(FVM_Object *children, const fvm_detail::vector<unsigned long> &order,
    fvm_detail::vector<FVM_DebugClipDepth> &out)
{
    for (size_t i = 0; i < order.size() && out.size() < 128; ++i)
    {
        FVM_Object *child = children->indexed.find(order[i])->second.object;
        FVM_Object *data = 0;
        FVM_Value depth;
        if (fvm_movieclip_storage::state(child, data) != FVM_OK ||
            field(data, "depth", depth) != FVM_OK || depth.type != FVM_VALUE_NUMBER ||
            depth.number < FVM_MOVIECLIP_MIN_PUBLIC_DEPTH || depth.number > FVM_MOVIECLIP_MAX_PUBLIC_DEPTH)
        {
            continue;
        }
        FVM_DebugClipDepth entry;
        entry.depth = (long)depth.number;
        FVM_Value name;
        if (field(child, "_name", name) == FVM_OK && name.type == FVM_VALUE_STRING)
        {
            entry.name = fvm_detail::string(name.string, fvm_string_size(name));
        }
        out.push_back(entry);
    }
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
void FVM_DebugClipTree::capture_row(FVM_Context *context, FVM_Object *clip, unsigned long parent, unsigned int level)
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
    row.character = 0;
    row.context_movie = false;
    row.origin = origin(context, clip, data, parent);
    definition(data, row);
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
    if (include_scripts_ && (id == scope_ || (!scope_ && !parent)))
    {
        scripts_truncated_ = scripts(context, data, scripts_);
    }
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
        if (i->second.type == FVM_VALUE_OBJECT)
        {
            order.push_back(i->first);
        }
    }
    if (order.size() > 1)
    {
        std::sort(order.begin(), order.end());
    }
    if (include_scripts_ && (id == scope_ || (!scope_ && !parent)))
    {
        display_depths(children, order, depths_);
    }
    for (size_t i = 0; i < order.size() && !truncated_; ++i)
    {
        capture_row(context, children->indexed.find(order[i])->second.object, id, level + 1);
    }
}


/* [GC:] EN/RU: See debug_clip_tree.hpp. / См. debug_clip_tree.hpp. */
void FVM_DebugClipTree::capture(FVM_Context *context, FVM_Object *root, unsigned long scope, bool include_scripts)
{
    include_scripts_ = include_scripts || scope_ != scope;
    scope_ = scope;
    if (include_scripts_)
    {
        scripts_.clear();
        depths_.clear();
        scripts_truncated_ = false;
    }
    rows_.clear();
    by_id_.clear();
    truncated_ = false;
    FVM_NativeCallGuard guard(context);
    capture_row(context, root, 0, 0);
    fvm_detail::vector<FVM_Object *> levels;
    fvm_movieclip_levels::snapshot(context, root, levels);
    for (size_t i = 0; i < levels.size() && !truncated_; ++i)
    {
        capture_row(context, levels[i], root->debug_clip_id, 1);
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
        char identity[32];
        const int fields = std::sprintf(identity, "\t%lu\t%d\t", row.character, row.context_movie);
        for (int j = 0; j < fields; ++j)
        {
            bytes.push_back(identity[j]);
        }
        append_label(bytes, row.linkage);
    }
    for (size_t i = 0; i < scripts_.size(); ++i)
    {
        const FVM_DebugClipScript &row = scripts_[i];
        char prefix[112];
        const int length = std::sprintf(prefix, "\nF\t%lu\t%lu\t%lu\t", row.frame, row.unit, row.line);
        for (int j = 0; j < length; ++j)
        {
            bytes.push_back(prefix[j]);
        }
        append_label(bytes, row.label);
        bytes.push_back('\t');
        append_label(bytes, row.path);
    }
    for (size_t i = 0; i < depths_.size(); ++i)
    {
        const FVM_DebugClipDepth &row = depths_[i];
        char prefix[40];
        const int length = std::sprintf(prefix, "\nL\t%ld\t", row.depth);
        for (int j = 0; j < length; ++j)
        {
            bytes.push_back(prefix[j]);
        }
        append_label(bytes, row.name);
    }
    if (scripts_truncated_)
    {
        bytes.push_back('\n');
        bytes.push_back('!');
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
