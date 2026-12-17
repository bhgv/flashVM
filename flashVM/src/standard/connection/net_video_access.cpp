/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the HTTP response grant bound to the generation of the pixels actually drawn.
 * RU: Привязать допуск HTTP к поколению фактически рисуемых пикселей.
 */
#include "net_video_access.hpp"
#include "net_stream.hpp"
#include "../movieclip_storage.hpp"
#include "../../avm2/media_origin.hpp"

namespace
{
using namespace fvm_movieclip_storage;
const char Producer[] = "$videoProducer";     /* [GC:] Native stream that produced these pixels. */
const char Generation[] = "$videoGeneration"; /* Play generation at the time of publication. */


/* EN: Require known media provenance and, for another origin, the grant to the requester.
 * RU: Требовать известное происхождение медиа, а для другого домена и допуск запросившему фильму. */
bool capture_allowed(FVM_Object &bitmap, const fvm_connections::Origin &caller)
{
    const Properties::const_iterator producer = bitmap.properties.find(Producer);
    if (producer == bitmap.properties.end())
    {
        return true;
    }
    const FVM_NetStreamState *stream = producer->second.type == FVM_VALUE_OBJECT ?
        fvm_net::state(bitmap.owner, producer->second.object) : 0;
    FVM_Value age, url;
    if (!stream || field(&bitmap, Generation, age) != FVM_OK || age.type != FVM_VALUE_NUMBER ||
        age.number != static_cast<double>(stream->generation) || stream->response_location.empty())
    {
        return false;
    }
    fvm_value_string_bytes(&url, stream->response_location.c_str(), stream->response_location.size());
    const fvm_connections::Origin response = fvm_connections::origin(url, caller.version);
    return fvm_avm2::verified_location(url, response) &&
        (fvm_connections::same_origin(caller, response) ||
         (stream->granted_policy && fvm_connections::same_origin(caller, stream->request_origin)));
}


}


/* [GC:] EN/RU: See net_video_access.hpp. / См. net_video_access.hpp. */
void fvm_video_stamp(FVM_Object &bitmap, FVM_Object *source)
{
    const FVM_NetStreamState *stream = fvm_net::state(bitmap.owner, source);
    if (!stream)
    {
        bitmap.properties.erase(Producer);
        bitmap.properties.erase(Generation);
        return;
    }
    const double generation = static_cast<double>(stream->generation);
    FVM_Object *current = 0;
    FVM_Value age;
    if (private_object(&bitmap, Producer, current) == FVM_OK && current == source &&
        field(&bitmap, Generation, age) == FVM_OK && age.number == generation)
    {
        return;
    }
    Properties next = bitmap.properties;
    next[Producer] = object(source);
    next[Generation] = number(generation);
    bitmap.properties.swap(next);
}


/* [GC:] EN/RU: See net_video_access.hpp. / См. net_video_access.hpp. */
FVM_Result fvm_video_response(FVM_Object &object, const char *url, size_t size, bool granted)
{
    FVM_NetStreamState *stream = fvm_net::state(object.owner, &object);
    if (!stream || !stream->response_location.empty() ||
        (granted && (!stream->requested_policy || !stream->request_origin.remote || stream->rtmp)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (granted)
    {
        FVM_Value location;
        const FVM_Result result = fvm_value_string_bytes(&location, url, size);
        if (result != FVM_OK || !fvm_connections::origin(location, stream->version).remote)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (!stream->rtmp)
    {
        stream->response_location = fvm_detail::string(url, size);
        stream->granted_policy = granted;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See net_video_access.hpp. / См. net_video_access.hpp. */
FVM_VideoReadScope::FVM_VideoReadScope(FVM_Context *context, FVM_Object *caller)
    : context_(context), previous_(context->video_read_scope),
      caller_(fvm_connections::origin(context, caller)), denied_(false)
{
    context_->video_read_scope = this;
}


/* [GC:] EN/RU: See net_video_access.hpp. / См. net_video_access.hpp. */
FVM_VideoReadScope::~FVM_VideoReadScope()
{
    context_->video_read_scope = previous_;
}


/* [GC:] EN/RU: See net_video_access.hpp. / См. net_video_access.hpp. */
bool FVM_VideoReadScope::allows(FVM_Object &bitmap)
{
    const bool allowed = capture_allowed(bitmap, caller_);
    denied_ = denied_ || !allowed;
    return allowed;
}


/* EN/RU: See net_video_access.hpp. / См. net_video_access.hpp. */
bool FVM_VideoReadScope::denied() const
{
    return denied_;
}
