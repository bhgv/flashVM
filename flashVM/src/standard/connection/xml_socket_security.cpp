/* Copyright (c) 2026 bhgv
 * EN: Stage System.security.loadPolicyFile and retain explicit XMLSocket policy sources on the context owner.
 * RU: Подготовка System.security.loadPolicyFile и хранение явных источников политики XMLSocket у владельца.
 */
#include "connections.hpp"
#include "xml_socket_policy.hpp"
#include "../xml/xml_internal.hpp"
#include <cstring>


/* EN: One exact registered endpoint per requesting security origin.
 * RU: Один точный зарегистрированный адрес на источник запроса. */
struct FVM_XmlSocketPolicyRegistration
{
    FVM_XmlSocketPolicyRegistration *next; /* Owned by the same context list. */
    fvm_detail::string requester;          /* Canonical hostname of the originating movie. */
    fvm_detail::string destination;        /* Canonical matching hostname of the socket server. */
    unsigned int port;                    /* Explicit policy service's TCP port. */
    bool secure;                          /* Requesting movie uses HTTPS. */
};

namespace fvm_connections
{
namespace
{
#ifdef OS_PORTS

/* EN: Parse only a counted xmlsocket:// authority with a decimal high port.
 * RU: Разобрать только адрес xmlsocket:// с десятичным непривилегированным портом. */
bool endpoint(const FVM_Value &text, fvm_detail::string &host, unsigned int &port)
{
    const char prefix[] = "xmlsocket://";
    const size_t size = fvm_string_size(text);
    if (size <= sizeof(prefix) - 1U || size > FVM_XML_SOCKET_HOST_BYTES + sizeof(prefix) + 8U)
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(prefix) - 1U; ++i)
    {
        const char ch = text.string[i];
        const char lower = ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : ch;
        if (lower != prefix[i])
        {
            return false;
        }
    }
    const char *const begin = text.string + sizeof(prefix) - 1U;
    const char *end = text.string + size;
    if (end != begin && end[-1] == '/')
    {
        --end;
    }
    if (end == begin)
    {
        return false;
    }
    const bool bracket = *begin == '[';
    const char *colon = static_cast<const char *>(std::memchr(begin, bracket ? ']' : ':', end - begin));
    if (!colon || (bracket && (++colon == end || *colon != ':')) || colon + 1 == end)
    {
        return false;
    }
    host = hostname(begin, static_cast<size_t>(colon - begin));
    if (host.empty())
    {
        return false;
    }
    port = 0;
    for (const char *digit = colon + 1; digit != end; ++digit)
    {
        if (*digit < '0' || *digit > '9' || port > (FVM_XML_SOCKET_LAST_PORT - (*digit - '0')) / 10U)
        {
            return false;
        }
        port = port * 10U + (*digit - '0');
    }
    return port >= FVM_XML_SOCKET_FIRST_PORT;
}


/* EN: Compare a registration's authority and requester to a proposed policy probe.
 * RU: Сравнить адрес и источник регистрации с предполагаемым запросом политики. */
bool applies(const FVM_XmlSocketPolicyRegistration &entry, const Origin &source, const char *host)
{
    return entry.secure == source.secure && entry.requester == source.domain && entry.destination == host;
}
#endif


/* [GC:] EN: Register a socket policy endpoint without performing I/O or granting access.
 * RU: Зарегистрировать адрес политики сокетов без ввода-вывода и выдачи разрешения. */
FVM_Result load_policy(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *)
{
    fvm_value_undefined(out);
#ifdef OS_PORTS
    if (!argc || context->xml_socket_policy)
    {
        return FVM_OK;
    }
    FVM_Value text;
    const FVM_Result result = fvm_exec_to_string(context, argv, &text);
    if (result != FVM_OK)
    {
        return result;
    }
    Origin source = origin(context);
    unsigned int port;
    fvm_detail::string host;
    if (context->xml_socket_policy || !source.remote || source.version < FVM_SWF_VERSION_7 ||
        source.version > FVM_SWF_AVM1_PLAYBACK_MAX_VERSION || !endpoint(text, host, port))
    {
        return FVM_OK;
    }
    unsigned int count = 0, matching = 0;
    FVM_XmlSocketPolicyRegistration **link = &context->xml_socket_registrations;
    while (*link)
    {
        if (applies(**link, source, host.c_str()))
        {
            if ((*link)->port == port)
            {
                return FVM_OK;
            }
            ++matching;
        }
        ++count;
        link = &(*link)->next;
    }
    if (count < FVM_XML_SOCKET_POLICY_SLOTS && matching < FVM_XML_SOCKET_POLICY_PROBES)
    {
        FVM_XmlSocketPolicyRegistration *entry = new FVM_XmlSocketPolicyRegistration;
        entry->requester.swap(source.domain);
        entry->destination.swap(host);
        entry->port = port;
        entry->secure = source.secure;
        entry->next = 0;
        *link = entry;
    }
#else
    (void)context;
    (void)argc;
    (void)argv;
#endif
    return FVM_OK;
}
}

const Binding socket_security_bindings[] = { /* Stable portable IDs of the System.security native methods. */
    {5200, "loadPolicyFile", load_policy}, {0, 0, 0}};


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result stage_socket_security(FVM_Context *context, Properties &globals)
{
    FVM_Object *system = 0, *security = 0;
    FVM_Result result = fvm_object_create(context, &system);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &security);
    }
    if (result == FVM_OK)
    {
        FVM_Object *prototype = fvm_xml::edge(globals["Object"].object, "prototype");
        system->prototype = security->prototype = prototype;
        FVM_NativeEntry entry;
        entry.callback = load_policy;
        security->methods["loadPolicyFile"] = entry;
        security->attributes["loadPolicyFile"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_XML_SOCKET_POLICY_VERSION;
        system->properties["security"] = fvm_xml::object(security);
        system->attributes["security"] = FVM_PROPERTY_BUILTIN_FLAGS;
        globals["System"] = fvm_xml::object(system);
    }
    return result;
}


/* EN/RU: See xml_socket_policy.hpp. / См. xml_socket_policy.hpp. */
FVM_XmlSocketPolicyProbe xml_socket_policy_probes(FVM_Context *context, const Origin &source, const char *host)
{
    FVM_XmlSocketPolicyProbe out = {{0}, 0, {0}, false, 0};
#ifdef OS_PORTS
    if (source.remote && source.version >= FVM_SWF_VERSION_7 && source.version <= FVM_SWF_AVM1_PLAYBACK_MAX_VERSION)
    {
        std::memcpy(out.source, source.domain.c_str(), source.domain.size() + 1U);
        out.secure = source.secure;
        out.master_port = FVM_XML_SOCKET_POLICY_MASTER_PORT;
        for (FVM_XmlSocketPolicyRegistration *entry = context->xml_socket_registrations; entry; entry = entry->next)
        {
            if (applies(*entry, source, host))
            {
                out.ports[out.count++] = entry->port;
            }
        }
    }
#else
    (void)context;
    (void)source;
    (void)host;
#endif
    return out;
}


/* EN/RU: See xml_socket_policy.hpp. / См. xml_socket_policy.hpp. */
void close_xml_socket_policies(FVM_Context *context)
{
    while (context->xml_socket_registrations)
    {
        FVM_XmlSocketPolicyRegistration *entry = context->xml_socket_registrations;
        context->xml_socket_registrations = entry->next;
        delete entry;
    }
}
}
