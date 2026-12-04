/* Copyright (c) 2026 bhgv
 * EN: Bind LocalConnection methods, validate names and snapshot messages from ActionScript.
 * RU: Связать методы LocalConnection, проверять имена и копировать сообщения из ActionScript.
 */
#include "local_connection.hpp"
#include "../../avm1/scope_keywords.hpp"
#include "../xml/xml_internal.hpp"
#include <climits>
#include <cstring>

namespace fvm_local
{


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
const char *domain_name(const char *host, bool legacy)
{
    if (legacy && !std::strchr(host, ':') && host[std::strspn(host, "0123456789.")])
    {
        const char *separator = std::strchr(host, '.');
        if (separator && std::strchr(separator + 1, '.'))
        {
            return separator + 1;
        }
    }
    return host;
}

/* EN: Check reserved APIs before allowing an application method name into the queue.
 * RU: Проверить зарезервированные методы до постановки вызова в очередь. */
bool reserved_method(const fvm_detail::string &method)
{
    const char *const names[] = {"connect", "close", "send", "domain", "allowDomain", "allowInsecureDomain",
        "onStatus", "constructor", "__proto__", "__resolve"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (fvm_avm1_folded_name_equal(method, fvm_detail::string(names[i])))
        {
            return true;
        }
    }
    return false;
}

}

namespace
{
using namespace fvm_local;


/* EN: Admit nonempty counted strings without NUL. / RU: Допускать непустые строки без NUL. */
bool name_value(const FVM_Value &value)
{
    return value.type == FVM_VALUE_STRING && fvm_string_size(value) && fvm_string_size(value) <= max_name_bytes &&
        !std::memchr(value.string, 0, fvm_string_size(value));
}


/* EN: Parse a scoped route, preserving unqualified underscore channels.
 * RU: Разобрать маршрут с областью домена, сохраняя каналы с начальным подчёркиванием. */
bool channel(const FVM_Value &input, const fvm_detail::string &domain, bool sending, Name &out)
{
    if (!name_value(input))
    {
        return false;
    }
    const char *text = input.string;
    size_t size = fvm_string_size(input);
    const char *separator = static_cast<const char *>(std::memchr(text, ':', size));
    if (separator)
    {
        /* IPv6 origins use brackets to keep the channel separator unambiguous. */
        if (*text == '[')
        {
            const char *end = static_cast<const char *>(std::memchr(text, ']', size));
            separator = end && end + 1 != text + size && end[1] == ':' ? end + 1 : separator;
        }
        if (!sending)
        {
            return false;
        }
        const size_t prefix = static_cast<size_t>(separator - text);
        out.domain = fvm_connections::hostname(text, prefix);
        text = separator + 1;
        size -= prefix + 1;
        if (out.domain.empty() || !size || std::memchr(text, ':', size))
        {
            return false;
        }
    }
    else if (*text != '_')
    {
        out.domain = domain;
    }
    out.channel = fvm_detail::string(text, size);
    return true;
}


/* [GC:] EN: Create a LocalConnection instance. / RU: Создать экземпляр LocalConnection. */
FVM_Result construct_connection(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *klass)
{
    return fvm_connections::construct(context, self, argc, argv, out, klass);
}


/* [GC:] EN: Return the current movie's source domain to the caller.
 * RU: Вернуть домен исходного фильма вызывающему. */
FVM_Result domain(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    const fvm_connections::Origin source = fvm_connections::origin(context);
    const FVM_Result result = fvm_value_string(out, domain_name(source.domain.c_str(), source.version == FVM_SWF_VERSION_6));
    return fvm_native_result(context, result, out);
}


/* [GC:] EN: Connect self to one unqualified name in its movie's domain or the underscore namespace.
 * RU: Подключить self под одним именем в домене фильма или в пространстве имён с подчёркиванием. */
FVM_Result connect(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *factories)
{
    fvm_value_boolean(out, 0);
    if (!self || !argc)
    {
        return FVM_OK;
    }
    const fvm_connections::Origin source = fvm_connections::origin(context);
    const fvm_detail::string scope(domain_name(source.domain.c_str(), source.version == FVM_SWF_VERSION_6));
    Name name;
    if (!channel(argv[0], scope, false, name))
    {
        return FVM_OK;
    }
    return bind(context, self, static_cast<FVM_Object *>(factories), name, source, out);
}


/* [GC:] EN: Unregister this receiver without clearing its queued sends.
 * RU: Снять регистрацию получателя, сохранив его исходящие сообщения. */
FVM_Result close(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    unbind(context, self);
    return FVM_OK;
}


/* [GC:] EN: Copy serialized arguments and stage a receipt for the Context that owns self.
 * RU: Скопировать аргументы и подготовить ответ в контексте-владельце self. */
FVM_Result send(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *)
{
    fvm_value_boolean(out, 0);
    if (!self || argc < 2 || !name_value(argv[1]))
    {
        return FVM_OK;
    }
    fvm_connections::Origin source = fvm_connections::origin(context);
    const fvm_detail::string scope(domain_name(source.domain.c_str(), source.version == FVM_SWF_VERSION_6));
    Name name;
    if (!channel(argv[0], scope, true, name))
    {
        return FVM_OK;
    }
    fvm_detail::string method(argv[1].string, fvm_string_size(argv[1]));
    if (reserved_method(method))
    {
        return FVM_OK;
    }
    FVM_LocalConnectionState *owner = state(context);
    if (!owner)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (owner->pending_count >= max_messages || owner->last_ticket == ULONG_MAX)
    {
        return FVM_OK;
    }
    const size_t overhead = name.domain.size() + name.channel.size() + method.size() + source.domain.size();
    fvm_sol::Bytes bytes;
    FVM_Result result = fvm_sol::write_arguments(context, argc - 2, argv + 2, max_message_bytes - overhead, bytes);
    if (result != FVM_OK)
    {
        return result == FVM_UNSUPPORTED ? FVM_OK : result;
    }

    Message *message = new Message;
    Pending *pending = new (std::nothrow) Pending;
    if (!pending)
    {
        delete message;
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_gc_pin(context, self);
    if (result != FVM_OK)
    {
        delete pending;
        delete message;
        return result;
    }
    pending->object = self;
    pending->ticket = ++owner->last_ticket;
    pending->next = owner->pending;
    owner->pending = pending;
    ++owner->pending_count;

    message->sender_id = owner->id;
    message->route_id = 0;
    message->ticket = pending->ticket;
    message->source_secure = source.secure;
    message->source_remote = source.remote;
    message->source_version = source.version;
    message->source_domain.swap(source.domain);
    message->destination.domain.swap(name.domain);
    message->destination.channel.swap(name.channel);
    message->method.swap(method);
    message->bytes.swap(bytes);
    message->reachable = available(owner, message->destination);
    if (!message->reachable && context->local_connection_ipc)
    {
        ipc_connect(*message);
    }
    message->delivered = false;
    owner->outgoing.push(message);
    fvm_value_boolean(out, 1);
    return FVM_OK;
}
}

namespace fvm_connections
{
const Binding local_connection_bindings[] = { /* Append-only LocalConnection callback IDs. */
    {5030, 0, construct_connection},
    {5031, "domain", domain},
    {5032, "connect", connect},
    {5033, "close", close},
    {5034, "send", send},
    {0, 0, 0}};


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result stage_local_connection(FVM_Context *context, Properties &globals)
{
    FVM_Object *klass = 0;
    const FVM_Result result = stage(context, globals, "LocalConnection", local_connection_bindings,
        sizeof(local_connection_bindings) / sizeof(local_connection_bindings[0]) - 1, true, &klass);
    if (result == FVM_OK)
    {
        klass->properties["$solDate"] = globals["Date"];
        klass->properties["$solXML"] = globals["XML"];
        klass->attributes["$solDate"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        klass->attributes["$solXML"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    return result;
}
}
