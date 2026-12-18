/* Copyright (c) 2026 bhgv
 * EN: Expose the owner capability values and format Player 9's serverString.
 * RU: Выдать свойства возможностей владельца и сформировать serverString Player 9.
 */
#include "core_members.hpp"
#include "library_host.hpp"
#include "player9_services.hpp"
#include <cmath>
#include "../core/runtime.hpp"
#include "../core/string_internal.hpp"
#include "../standard/url_encoding.hpp"
#include "../swf/video.hpp"
#include <cstdio>

namespace fvm_avm2
{
namespace
{


/* EN: Report the build platform using the naming of the Player 9 API.
 * RU: Вернуть название платформы сборки в форме API Player 9. */
const char *platform()
{
#if defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
    return "Mac OS";
#elif defined(__linux__)
    return "Linux";
#else
    return "Unknown";
#endif
}


/* EN: Report known host capabilities without probing the OS from a guest read.
 * RU: Вернуть известные возможности хоста без опроса ОС из гостевого чтения. */
FVM_Result capabilities(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "_internal"))
    {
        const FVM_Result read = player9_host(context, FVM_PLAYER9_CAPABILITIES_INTERNAL, 0, 0, out);
        if (read == FVM_UNSUPPORTED || read == FVM_NOT_FOUND)
        {
            fvm_value_number(&out, 0); /* Linux Player 9.0.124 projector word. */
            return FVM_OK;
        }
        if (read != FVM_OK)
        {
            return read;
        }
        return out.type == FVM_VALUE_NUMBER && out.number >= 0 && out.number <= 4294967295.0 &&
            std::floor(out.number) == out.number ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (core_name(name, "os"))
    {
        return fvm_value_string(&out, platform());
    }
    if (core_name(name, "manufacturer"))
    {
        return fvm_value_string(&out, "FlashVM");
    }
    if (core_name(name, "playerType"))
    {
        return fvm_value_string(&out, "StandAlone");
    }
    if (core_name(name, "screenColor"))
    {
        return fvm_value_string(&out, "color");
    }
    if (core_name(name, "language"))
    {
        return fvm_value_string(&out, "en");
    }
    if (core_name(name, "version"))
    {
#if defined(_WIN32)
        return fvm_value_string(&out, "WIN 9,0,115,0");
#elif defined(__APPLE__)
        return fvm_value_string(&out, "MAC 9,0,115,0");
#else
        return fvm_value_string(&out, "LNX 9,0,115,0");
#endif
    }
    if (core_name(name, "screenResolutionX") || core_name(name, "screenResolutionY"))
    {
        fvm_value_number(&out, core_name(name, "screenResolutionX") ? context->stage_view_width : context->stage_view_height);
        return FVM_OK;
    }
    if (core_name(name, "pixelAspectRatio") || core_name(name, "screenDPI"))
    {
        fvm_value_number(&out, core_name(name, "screenDPI") ? 96 : 1);
        return FVM_OK;
    }
    if (core_name(name, "isDebugger"))
    {
        fvm_value_boolean(&out, 1);
        return FVM_OK;
    }
    if (core_name(name, "hasAudio") || core_name(name, "hasStreamingAudio"))
    {
        fvm_value_boolean(&out, context->script_sound_callback != 0);
        return FVM_OK;
    }
    if (core_name(name, "hasEmbeddedVideo") || core_name(name, "hasMP3"))
    {
        fvm_value_boolean(&out, core_name(name, "hasMP3") || fvm_video_decoder_has(FVM_VIDEO_SCREEN));
        return FVM_OK;
    }
    const char *const disabled[] = {"hasTLS", "hasScreenBroadcast", "hasIME", "hasPrinting", "hasAccessibility",
        "hasAudioEncoder", "hasScreenPlayback", "hasVideoEncoder", "avHardwareDisable", "isEmbeddedInAcrobat",
        "hasStreamingVideo", "localFileReadDisable"};
    for (size_t i = 0; i < sizeof(disabled) / sizeof(*disabled); ++i)
    {
        if (core_name(name, disabled[i]))
        {
            fvm_value_boolean(&out, 0);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Pair one public capability name with its documented short URL key.
 * RU: Сопоставить публичное свойство с его коротким ключом для URL. */
struct Field
{
    const char *key;      /* URL query name. */
    const char *member;   /* Matching Capabilities property. */
};

const Field Fields[] = { /* Player 9 fields with a distinct documented server key. */
    {"A", "hasAudio"}, {"AE", "hasAudioEncoder"}, {"ACC", "hasAccessibility"},
    {"AVD", "avHardwareDisable"}, {"EV", "hasEmbeddedVideo"}, {"IME", "hasIME"},
    {"MP3", "hasMP3"}, {"PR", "hasPrinting"}, {"SB", "hasScreenBroadcast"},
    {"SP", "hasScreenPlayback"}, {"SA", "hasStreamingAudio"}, {"SV", "hasStreamingVideo"},
    {"TLS", "hasTLS"}, {"VE", "hasVideoEncoder"}, {"DEB", "isDebugger"}, {"L", "language"},
    {"LFD", "localFileReadDisable"}, {"M", "manufacturer"}, {"OS", "os"}, {"AR", "pixelAspectRatio"},
    {"PT", "playerType"}, {"COL", "screenColor"}, {"DP", "screenDPI"}, {"V", "version"}
};


/* [GC:] EN: Add a counted query component. Convert a live Boolean to Player 9's t/f notation.
 * RU: Добавить компонент запроса заданной длины. Записать Boolean в форме t/f Player 9. */
FVM_Result query_field(FVM_Context *context, fvm_detail::vector<char> &query, const char *key, FVM_Value value)
{
    if (value.type == FVM_VALUE_BOOLEAN)
    {
        fvm_value_string(&value, value.boolean ? "t" : "f");
    }
    FVM_Value encoded;
    const FVM_Result result = fvm_builtin_escape(context, 0, 1, &value, &encoded, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!query.empty())
    {
        query.push_back('&');
    }
    for (const char *p = key; *p; ++p)
    {
        query.push_back(*p);
    }
    query.push_back('=');
    const size_t size = fvm_string_size(encoded);
    for (size_t i = 0; i < size; ++i)
    {
        query.push_back(encoded.string[i]);
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See library_host.hpp. / См. library_host.hpp. */
FVM_Result read_capabilities(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (!core_name(name, "serverString"))
    {
        return capabilities(context, name, out);
    }
    fvm_detail::vector<char> query;
    for (size_t i = 0; i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        FVM_Value key, value;
        fvm_value_string(&key, Fields[i].member);
        FVM_Result result = capabilities(context, key, value);
        if (result == FVM_OK)
        {
            result = query_field(context, query, Fields[i].key, value);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    char resolution[32];
    const int size = std::snprintf(resolution, sizeof(resolution), "%ux%u",
                                   context->stage_view_width, context->stage_view_height);
    if (size < 0 || static_cast<size_t>(size) >= sizeof(resolution))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value value;
    FVM_Result result = fvm_value_string_bytes(&value, resolution, static_cast<size_t>(size));
    if (result == FVM_OK)
    {
        result = query_field(context, query, "R", value);
    }
    return result == FVM_OK ?
        fvm_native_result(context, fvm_value_string_bytes(&out, query.begin(), query.size()), &out) : result;
}
}
